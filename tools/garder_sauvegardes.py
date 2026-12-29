#!/usr/bin/env python3
# FanouAGA - garder_sauvegardes.py : ne pas perdre les fichiers que les jeux écrivent eux-mêmes
# (meilleurs scores *.sco, parties *.sav) quand on remplace un jeu ou tout le disque.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#   garder_sauvegardes.py extraire IMAGE.hdf DOSSIER    copie les *.sco / *.sav de l'image dans DOSSIER
#   garder_sauvegardes.py remettre IMAGE.hdf DOSSIER    les remet dans l'image (là où le dossier existe)
#   garder_sauvegardes.py dossier ANCIEN NOUVEAU        (clé USB) recopie ceux d'ANCIEN dans NOUVEAU
#
# Pour une image disque : partition DH0 (image RDB de NanoMig), ou volume simple (part=0) sinon.
import os, shutil, subprocess, sys

MOTIFS = (".sco", ".sav")


def garder(nom):
    return nom.lower().endswith(MOTIFS)


def xdf(img, *args, part=True):
    base = ["xdftool", img] + (["open", "part=DH0", "+"] if part else [])
    return subprocess.run(base + list(args), capture_output=True, text=True)


def ouvrir(img):
    """Liste récursive de l'image : (part ?, [(chemin, est_dossier)])."""
    for part in (True, False):
        r = xdf(img, "list", part=part)
        if r.returncode == 0 and r.stdout.strip():
            break
    else:
        return None, []
    pile, sortie = [], []
    for ligne in r.stdout.splitlines()[1:]:              # la 1re ligne : le volume
        if not ligne.strip():
            continue
        niveau = (len(ligne) - len(ligne.lstrip(" "))) // 2 - 1
        mots = ligne.split()
        nom, dossier = mots[0], len(mots) > 1 and mots[1] == "DIR"
        pile = pile[:niveau] + [nom]
        sortie.append(("/".join(pile), dossier))
    return part, sortie


def extraire(img, dest):
    part, liste = ouvrir(img)
    n = 0
    for chemin, dossier in liste:
        if not dossier and garder(chemin):
            loc = os.path.join(dest, *chemin.split("/"))
            os.makedirs(os.path.dirname(loc), exist_ok=True)
            if xdf(img, "read", chemin, loc, part=part).returncode == 0:
                n += 1
                print(f"  gardé : {chemin}")
    return n


def remettre(img, src):
    part, liste = ouvrir(img)
    dossiers = {c for c, d in liste if d}
    n = 0
    for r, _, fs in os.walk(src):
        for f in fs:
            rel = os.path.relpath(os.path.join(r, f), src).replace(os.sep, "/")
            parent = rel.rsplit("/", 1)[0] if "/" in rel else ""
            if parent and parent not in dossiers:
                continue                                  # le jeu n'est plus sur le disque
            xdf(img, "delete", rel, part=part)            # s'il existe déjà (fichier neuf du jeu)
            if xdf(img, "write", os.path.join(r, f), rel, part=part).returncode == 0:
                n += 1
                print(f"  remis : {rel}")
    return n


def dossier(ancien, nouveau):
    n = 0
    for r, _, fs in os.walk(ancien):
        for f in fs:
            if garder(f):
                rel = os.path.relpath(os.path.join(r, f), ancien)
                cible = os.path.join(nouveau, rel)
                os.makedirs(os.path.dirname(cible), exist_ok=True)
                shutil.copy2(os.path.join(r, f), cible)
                n += 1
                print(f"  gardé : {rel}")
    return n


if __name__ == "__main__":
    if len(sys.argv) != 4 or sys.argv[1] not in ("extraire", "remettre", "dossier"):
        sys.exit(__doc__ or "usage : extraire|remettre|dossier ...")
    f = {"extraire": extraire, "remettre": remettre, "dossier": dossier}[sys.argv[1]]
    print(f"{f(sys.argv[2], sys.argv[3])} sauvegarde(s)")
