#!/usr/bin/env python3
# FanouAGA - fa_netserve.py : la tour propose des fichiers à fa_net (l'Amiga les récupère
# par le réseau). C'est fa_send.py sans câble : l'Amiga se connecte à la tour.
# (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT.
#
#   fa_netserve.py --fichier build/ftype=TERRIER:FTypeAGA/ftype
#   fa_netserve.py --dossier build/terrier/FTypeAGA=TERRIER:FTypeAGA     (sous-dossiers compris)
#   fa_netserve.py --terrier build/terrier/FTypeAGA                       (prépare la vignette, -> TERRIER:<nom>)
#   options : --port 6800  --toujours (sert chaque connexion au lieu de s'arrêter après la première)
#
# Sur l'Amiga : fa_net <adresse de la tour>  (ou serveur= dans fa_net.cfg).
# Les fichiers déjà là (même taille, même CRC-32) ne sont pas renvoyés ; rien n'est effacé :
# les meilleurs scores (*.sco) et parties (*.sav) restent. Ils ne sont jamais envoyés non plus.
import argparse, os, socket, sys, tempfile, zlib

ici = os.path.dirname(os.path.abspath(__file__))
GARDER = (".sco", ".sav")


def adresses():
    """Les adresses IPv4 de la tour sur le réseau local (pour le message à l'utilisateur)."""
    res = set()
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("192.0.2.1", 9))                          # rien n'est envoyé
        res.add(s.getsockname()[0]); s.close()
    except OSError:
        pass
    return sorted(res) or ["(adresse de la tour)"]


def lister(fichiers, dossiers):
    sortie = []
    for spec in fichiers:
        loc, ami = spec.split("=", 1)
        sortie.append((loc, ami))
    for spec in dossiers:
        loc, ami = spec.split("=", 1)
        ami = ami.rstrip("/")
        for r, ds, fs in os.walk(loc):
            ds.sort()
            for f in sorted(fs):
                if f.lower().endswith(GARDER) or f.endswith(".py"):
                    continue
                p = os.path.join(r, f)
                rel = os.path.relpath(p, loc).replace(os.sep, "/")
                sortie.append((p, f"{ami}/{rel}" if not ami.endswith(":") else f"{ami}{rel}"))
    return sortie


def crc32(chemin):
    c = 0
    with open(chemin, "rb") as f:
        for bloc in iter(lambda: f.read(65536), b""):
            c = zlib.crc32(bloc, c)
    return c & 0xffffffff


def servir_client(conn, liste):
    f = conn.makefile("rb")
    bonjour = f.readline().decode("latin-1", "replace").strip()
    if not bonjour.startswith("FANET1"):
        print(f"  connexion inconnue ({bonjour!r}), ignorée"); return
    print(f"  {bonjour}")
    conn.sendall(f"N {len(liste)}\n".encode())
    envoyes = passes = 0
    for loc, ami in liste:
        taille = os.path.getsize(loc)
        conn.sendall(f"F {taille} {crc32(loc):08x} {ami}\n".encode("latin-1"))
        rep = f.readline().decode("latin-1", "replace").strip()
        if rep == "G":
            with open(loc, "rb") as src:
                for bloc in iter(lambda: src.read(65536), b""):
                    conn.sendall(bloc)
            envoyes += 1
            print(f"  -> {ami} ({taille} octets)")
        elif rep == "S":
            passes += 1
        else:
            print("  l'Amiga a raccroché"); return
    conn.sendall(b"E\n")
    print(f"  fini : {envoyes} envoyé(s), {passes} déjà à jour sur l'Amiga")


def main():
    ap = argparse.ArgumentParser(description="Propose des fichiers à fa_net (Amiga) par le réseau")
    ap.add_argument("--fichier", action="append", default=[], metavar="LOCAL=AMIGA")
    ap.add_argument("--dossier", action="append", default=[], metavar="LOCAL=AMIGA")
    ap.add_argument("--terrier", action="append", default=[], metavar="DOSSIER",
                    help="dossier de jeu du Terrier (terrier.txt) : vers TERRIER:<nom>/, vignette convertie")
    ap.add_argument("--port", type=int, default=int(os.environ.get("FA_NET_PORT", "6800")))
    ap.add_argument("--toujours", action="store_true", help="ne pas s'arrêter après le premier Amiga")
    a = ap.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        dossiers = list(a.dossier)
        for d in a.terrier:
            sys.path.insert(0, ici)
            from terrier_jeu import preparer                 # vignette.png -> vignette.fai
            nom, dst = preparer(d, tmp)
            dossiers.append(f"{dst}=TERRIER:{nom}")
        liste = lister(a.fichier, dossiers)
        if not liste:
            sys.exit("Rien à envoyer (--fichier, --dossier ou --terrier)")
        total = sum(os.path.getsize(p) for p, _ in liste)
        srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(("0.0.0.0", a.port))
        srv.listen(1)
        print(f"{len(liste)} fichier(s), {total // 1024} Ko prêts. Sur l'Amiga, lance :")
        for ip in adresses():
            print(f"    fa_net {ip}" + ("" if a.port == 6800 else f" {a.port}"))
        print("(Ctrl+C pour arrêter)")
        try:
            while True:
                conn, (ip, _) = srv.accept()
                print(f"Amiga {ip} connecté")
                with conn:
                    servir_client(conn, liste)
                if not a.toujours:
                    break
        except KeyboardInterrupt:
            print("\narrêté")
        srv.close()


if __name__ == "__main__":
    main()
