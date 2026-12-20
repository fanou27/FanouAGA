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

BLOC = int(os.environ.get("FA_BLOC", "128"))   # octets de données par trame D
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


def emballer(type_, donnees=b""):
    brut = bytes([ord(type_)]) + struct.pack(">H", len(donnees)) + donnees
    brut += struct.pack(">H", crc16(brut))
    sortie = bytearray([0x7E])
    for o in brut:
        if o in SPECIAUX:
            sortie += bytes([0x7D, o ^ 0x20])
        else:
            sortie.append(o)
    return bytes(sortie)


class Lien:
    def __init__(self, port, vitesse, tranche=0, pause=0.0):
        self.tranche, self.pause = tranche, pause
        # pas de XON/XOFF : chaque trame attend son accusé, l'Amiga n'est jamais débordé
        self.s = serial.Serial(port, vitesse, timeout=0.2, xonxoff=False)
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
            self.ecrire(emballer(type_, donnees))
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


def main():
    ap = argparse.ArgumentParser(description="Envoie des fichiers à fa_link et lance le programme")
    ap.add_argument("--port", default=os.environ.get("FA_PORT", "/dev/ttyUSB0"))
    ap.add_argument("--vitesse", type=int, default=int(os.environ.get("FA_VITESSE", "115200")),
                    help="bauds sur les fils (115200 : la THEA1200 impose cette vitesse à la Pico)")
    ap.add_argument("--fichier", action="append", default=[], metavar="LOCAL=AMIGA")
    ap.add_argument("--lancer", nargs=2, metavar=("DOSSIER", "COMMANDE"))
    ap.add_argument("--quitter", action="store_true")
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
    for f in a.fichier:
        local, amiga = f.split("=", 1)
        envoyer_fichier(lien, local, amiga)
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
