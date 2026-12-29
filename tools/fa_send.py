#!/usr/bin/env python3
# =====================================================================================
#  FanouAGA - fa_send.py : envoie des fichiers à fa_link (sur la THEA1200) et lance le programme.
#  (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#  Usage :
#   python3 fa_send.py --port /dev/ttyUSB0 \
#           --fichier build/ramses=RAM:ramses/ramses \
#           --fichier data/ramses_01.fai=RAM:ramses/data/ramses_01.fai \
#           --lancer RAM:ramses ramses
#
#   --fichier LOCAL=AMIGA   (autant qu'on veut) ; un fichier déjà identique sur l'Amiga
#                           (même CRC-32) n'est pas renvoyé
#   --lancer DOSSIER COMMANDE   lance la commande dans ce dossier et attend sa fin
#   --quitter               arrête fa_link
#   --adf IMAGE.adf [--unite N]   (fa_link 1.4) écrit l'image dans la disquette du lecteur DFN:
#                           (DF1: par défaut) : seules les pistes différentes sont envoyées,
#                           puis la disquette est relue et vérifiée (CRC-32)
#   Le port vient aussi de la variable FA_PORT (défaut /dev/ttyUSB0).
#
#  Protocole : voir l'en-tête de tools/amiga/fa_link.c. Il faut pyserial :
#     sudo apt install python3-serial
# =====================================================================================
import argparse
import os
import struct
import sys
import time
import zlib

try:
    import serial
except ImportError:
    sys.exit("fa_send : il faut pyserial (sudo apt install python3-serial)")

BLOC = int(os.environ.get("FA_BLOC", "1024"))  # octets de données par trame D et P (1.5 : mesuré sur la THEA1200)
# Octets jamais envoyés bruts : tous les octets de contrôle (le port série Linux de la THEA1200
# peut changer CR/LF, avaler XON/XOFF...), $7D/$7E (cadrage), $7F et $FF.
SPECIAUX = frozenset(list(range(0x20)) + [0x7D, 0x7E, 0x7F, 0xFF])


def crc16(data):
    c = 0xFFFF
    for o in data:
        c ^= o << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else (c << 1)
            c &= 0xFFFF
    return c


def emballer(type_, donnees=b"", debut=True):
    """Trame : [$7E] corps échappé $7E. Le $7E final (fa_link 1.5) termine la lecture côté Amiga ;
    le $7E de début n'est envoyé qu'à fa_link 1.4 (et pour H, avant de connaître la version)."""
    brut = bytes([ord(type_)]) + struct.pack(">H", len(donnees)) + donnees
    brut += struct.pack(">H", crc16(brut))
    sortie = bytearray([0x7E] if debut else [])
    for o in brut:
        if o in SPECIAUX:
            sortie += bytes([0x7D, o ^ 0x20])
        else:
            sortie.append(o)
    sortie.append(0x7E)
    return bytes(sortie)


class Lien:
    def __init__(self, port, vitesse, tranche=0, pause=0.0):
        self.tranche, self.pause = tranche, pause
        self.debut = True      # fa_link >= 1.5 : plus de $7E en tête (voir emballer)
        # pas de XON/XOFF : chaque trame attend son accusé, l'Amiga n'est jamais débordé
        # serial_for_url : un vrai port (/dev/ttyUSB0) ou le port série TCP d'Amiberry
        # (socket://localhost:1234, voir make amiberry SERIE=1)
        # Le port TCP d'Amiberry n'existe parfois qu'une fois fa_link lancé : on réessaie la
        # connexion pendant FA_ESSAIS secondes (10 par défaut).
        essais = int(os.environ.get("FA_ESSAIS", "10"))
        for i in range(essais):
            try:
                self.s = serial.serial_for_url(port, baudrate=vitesse, timeout=0.2, xonxoff=False)
                break
            except serial.SerialException as e:
                if i == essais - 1:
                    sys.exit(f"fa_send : impossible d'ouvrir {port} ({e})")
                if i == 0:
                    print(f"fa_send : {port} pas encore prêt, j'attends (lance fa_link)...", flush=True)
                time.sleep(1)
        self.s.reset_input_buffer()

    def ecrire(self, octets):
        """Écrit une trame, par morceaux de `tranche` octets espacés de `pause` s si demandé
        (laisse à l'Amiga le temps de vider son registre de réception)."""
        if not self.tranche:
            self.s.write(octets)
            return
        for i in range(0, len(octets), self.tranche):
            self.s.write(octets[i:i + self.tranche])
            self.s.flush()
            time.sleep(self.pause)

    def lire_trame(self, attente):
        """Rend (type, données) ou None si rien avant `attente` secondes."""
        fin = time.time() + attente
        etat, tampon, esc = "debut", bytearray(), False
        while time.time() < fin or attente == 0:
            o = self.s.read(1)
            if not o:
                continue
            o = o[0]
            if o == 0x7E:
                etat, tampon, esc = "dedans", bytearray(), False
                continue
            if etat != "dedans":
                continue
            if o == 0x7D:
                esc = True
                continue
            if esc:
                o ^= 0x20
                esc = False
            tampon.append(o)
            if len(tampon) >= 5:
                n = struct.unpack(">H", tampon[1:3])[0]
                if len(tampon) == n + 5:
                    if crc16(bytes(tampon[:n + 3])) != struct.unpack(">H", tampon[n + 3:n + 5])[0]:
                        return ("?", b"")
                    return (chr(tampon[0]), bytes(tampon[3:3 + n]))
        return None

    def echange(self, type_, donnees=b"", attente=None, essais=None):
        """Envoie une trame et rend la réponse ; renvoie la trame si elle s'est perdue."""
        attente = attente or float(os.environ.get("FA_ATTENTE", "1.0"))
        essais = essais or int(os.environ.get("FA_ESSAIS", "10"))
        for _ in range(essais):
            self.ecrire(emballer(type_, donnees, self.debut))
            r = self.lire_trame(attente)
            if r is None or r[0] == "?" or (r[0] == "n" and r[1] == b"trame"):
                continue
            return r
        sys.exit(f"fa_send : pas de réponse de fa_link (trame {type_}). Est-il lancé sur l'Amiga ?")


def envoyer_fichier(lien, local, amiga):
    data = open(local, "rb").read()
    crc = zlib.crc32(data) & 0xFFFFFFFF
    nom = amiga.encode("latin-1")
    t, _ = lien.echange("C", struct.pack(">I", crc) + nom)
    if t == "k":
        print(f"  = {amiga} (déjà à jour)")
        return
    t, r = lien.echange("F", struct.pack(">I", len(data)) + nom)
    if t != "k":
        sys.exit(f"fa_send : {amiga} : refusé ({r.decode('latin-1', 'replace')})")
    debut = time.time()
    BLOC = lien.bloc
    for i in range(0, len(data), BLOC):
        t, r = lien.echange("D", data[i:i + BLOC])
        if t != "k":
            sys.exit(f"fa_send : {amiga} : erreur ({r.decode('latin-1', 'replace')})")
        print(f"\r  > {amiga} : {min(i + BLOC, len(data)) * 100 // max(1, len(data))} %", end="", flush=True)
    t, r = lien.echange("E")
    if t != "k":
        sys.exit(f"fa_send : {amiga} : fichier incomplet ({r.decode('latin-1', 'replace')})")
    duree = time.time() - debut
    print(f"\r  > {amiga} : {len(data)} octets en {duree:.1f} s ({len(data) / max(duree, 0.01) / 1024:.1f} Ko/s)")


PISTE, NPISTES = 11 * 512, 160


def ecrire_adf(lien, image, unite):
    data = open(image, "rb").read()
    if len(data) != PISTE * NPISTES:
        sys.exit(f"fa_send : {image} n'est pas une disquette DD de 880 Ko ({len(data)} octets)")
    fin = time.time() + 120
    while True:
        t, r = lien.echange("A", bytes([unite]))
        if t == "k":
            break
        raison = r.decode("latin-1", "replace")
        if raison == "pas de disquette" and time.time() < fin:
            print(f"\r  DF{unite}: vide : mets la disquette cible dans le lecteur (2 min au plus)...", end="", flush=True)
            time.sleep(2)
            continue
        sys.exit(f"\nfa_send : DF{unite}: refusé ({raison})")
    print(f"  DF{unite}: ouvert, lecture des pistes déjà présentes...")
    t, r = lien.echange("K", attente=90, essais=2)
    if t != "k" or len(r) != NPISTES * 4:
        sys.exit("fa_send : lecture de la disquette impossible")
    deja = struct.unpack(f">{NPISTES}I", r)
    a_faire = [p for p in range(NPISTES) if zlib.crc32(data[p * PISTE:(p + 1) * PISTE]) & 0xFFFFFFFF != deja[p]]
    print(f"  {len(a_faire)} pistes sur {NPISTES} à écrire ({len(a_faire) * PISTE // 1024} Ko)")
    debut = time.time()
    for k, p in enumerate(a_faire):
        piste = data[p * PISTE:(p + 1) * PISTE]
        for o in range(0, PISTE, lien.bloc):
            morceau = piste[o:o + lien.bloc]
            derniere = o + len(morceau) == PISTE
            t, r = lien.echange("P", struct.pack(">HH", p, o) + morceau, attente=10 if derniere else None)
            if t != "k":
                sys.exit(f"\nfa_send : piste {p} : {r.decode('latin-1', 'replace')}")
        ecoule = time.time() - debut
        reste = ecoule / (k + 1) * (len(a_faire) - k - 1)
        print(f"\r  > piste {p:3d} ({k + 1}/{len(a_faire)}), reste environ {reste:.0f} s   ", end="", flush=True)
    print(f"\n  Relecture et vérification...")
    t, r = lien.echange("Z", attente=120, essais=2)
    if t != "k" or len(r) != 4:
        sys.exit("fa_send : vérification impossible")
    if struct.unpack(">I", r)[0] != zlib.crc32(data) & 0xFFFFFFFF:
        sys.exit("fa_send : la disquette relue ne correspond pas à l'image !")
    print(f"  DF{unite}: disquette écrite et vérifiée en {time.time() - debut:.0f} s.")


def main():
    ap = argparse.ArgumentParser(description="Envoie des fichiers à fa_link et lance le programme")
    ap.add_argument("--port", default=os.environ.get("FA_PORT", "/dev/ttyUSB0"))
    ap.add_argument("--vitesse", type=int, default=int(os.environ.get("FA_VITESSE", "115200")),
                    help="bauds sur les fils (115200 : la THEA1200 impose cette vitesse à la Pico)")
    ap.add_argument("--fichier", action="append", default=[], metavar="LOCAL=AMIGA")
    ap.add_argument("--lancer", nargs=2, metavar=("DOSSIER", "COMMANDE"))
    ap.add_argument("--quitter", action="store_true")
    ap.add_argument("--adf", help="image de disquette à écrire dans un lecteur de l'Amiga (fa_link 1.4)")
    ap.add_argument("--unite", type=int, default=int(os.environ.get("FA_UNITE", "1")),
                    help="lecteur pour --adf : 0 à 3 (DF0: à DF3:), 1 par défaut (FA_UNITE)")
    ap.add_argument("--bloc", type=int, default=BLOC, help="octets de données par trame (FA_BLOC)")
    ap.add_argument("--tranche", type=int, default=int(os.environ.get("FA_TRANCHE", "0")),
                    help="écrire par morceaux de N octets (0 = d'un coup) (FA_TRANCHE)")
    ap.add_argument("--pause", type=float, default=float(os.environ.get("FA_PAUSE", "0.005")),
                    help="pause en s entre deux morceaux (FA_PAUSE)")
    a = ap.parse_args()

    lien = Lien(a.port, a.vitesse, a.tranche, a.pause)
    lien.bloc = a.bloc
    t, version = lien.echange("H")
    print(f"Connecté à {version.decode('latin-1')} sur {a.port}")
    import re
    m = re.search(rb"fa_link (\d+)\.(\d+)", version)
    if m and (int(m.group(1)), int(m.group(2))) >= (1, 5):
        lien.debut = False     # trames terminées par $7E seulement : une lecture par trame sur l'Amiga
    for f in a.fichier:
        local, amiga = f.split("=", 1)
        envoyer_fichier(lien, local, amiga)
    if a.adf:
        if b"1.4" > version.split(b" ")[1] if b" " in version else True:
            sys.exit("fa_send : --adf demande fa_link 1.4 (make cle-thea pour le mettre sur la clé)")
        ecrire_adf(lien, a.adf, a.unite)
    if a.lancer:
        dossier, commande = a.lancer
        t, r = lien.echange("R", dossier.encode("latin-1") + b"\0" + commande.encode("latin-1"))
        if t != "k":
            sys.exit(f"fa_send : lancement refusé ({r.decode('latin-1', 'replace')})")
        print(f"Lancé : {commande}  (Échap sur l'Amiga pour revenir)")
        r = lien.lire_trame(0)
        if r and r[0] == "r":
            print(f"Fin du programme, code de retour {struct.unpack('>i', r[1])[0]}")
    if a.quitter:
        lien.echange("Q")
        print("fa_link arrêté.")


if __name__ == "__main__":
    main()
