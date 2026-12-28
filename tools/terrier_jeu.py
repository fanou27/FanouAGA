#!/usr/bin/env python3
# FanouAGA - terrier_jeu.py : ajoute un programme au Terrier, dans Games/Terrier/ de la clé
# USB (vu comme TERRIER: par Le Terrier, grâce à Terrier.cfg), sans refaire l'image .hdf.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#   terrier_jeu.py DOSSIER --cle /media/fanou/A1200     copie sur la clé branchée au PC
#   terrier_jeu.py DOSSIER --cable [--port /dev/ttyUSB0] envoi par le câble (fa_link lancé DU TERRIER)
#
# DOSSIER contient terrier.txt (titre=, court=, ligne=, lancer=, ordre=), le programme et ses
# fichiers (sous-dossiers compris) et, s'il veut, vignette.png (144 x 80) : elle est convertie
# en vignette.fai (128 couleurs) au passage. Le nom du dossier devient Games/Terrier/<nom>/.
import argparse, os, shutil, subprocess, sys, tempfile

ici = os.path.dirname(os.path.abspath(__file__))

def preparer(src, tmp):
    """Copie DOSSIER dans tmp/<nom>/ en convertissant vignette.png en vignette.fai."""
    nom = os.path.basename(os.path.normpath(src))
    dst = os.path.join(tmp, nom)
    shutil.copytree(src, dst)
    v = os.path.join(dst, "vignette.png")
    if os.path.exists(v):
        subprocess.run([sys.executable, "-W", "ignore", os.path.join(ici, "fa_conv.py"), v,
                        "-o", os.path.join(dst, "vignette.fai"), "--couleurs", "128",
                        "--largeur", "144", "--hauteur", "80"], check=True, stdout=subprocess.DEVNULL)
        os.remove(v)
    return nom, dst

def main():
    ap = argparse.ArgumentParser(description="Ajouter un programme au Terrier (Games/Terrier/ de la clé)")
    ap.add_argument("dossier")
    ap.add_argument("--cle", help="point de montage de la clé THEA1200 (copie directe)")
    ap.add_argument("--cable", action="store_true", help="envoi par le câble, fa_link lancé sur la THEA")
    ap.add_argument("--port", default=os.environ.get("FA_PORT", "/dev/ttyUSB0"))
    a = ap.parse_args()
    if not os.path.isfile(os.path.join(a.dossier, "terrier.txt")):
        sys.exit(f"{a.dossier} : terrier.txt manquant (titre=, lancer=...)")
    if bool(a.cle) == bool(a.cable):
        sys.exit("Choisis --cle /media/... ou --cable")
    with tempfile.TemporaryDirectory() as tmp:
        nom, dst = preparer(a.dossier, tmp)
        fichiers = []
        for r, _, fs in os.walk(dst):
            for f in sorted(fs):
                loc = os.path.join(r, f)
                fichiers.append((loc, os.path.relpath(loc, dst).replace(os.sep, "/")))
        if a.cle:
            cible = os.path.join(a.cle, "Games", "Terrier", nom)
            if not os.path.isdir(os.path.join(a.cle, "Games")):
                sys.exit(f"{a.cle}/Games introuvable : est-ce bien la clé de la THEA1200 ?")
            if os.path.exists(cible):
                # 0.17.1 : les meilleurs scores (*.sco) et parties (*.sav) écrits par le jeu
                # sur la clé passent dans la nouvelle version au lieu d'être effacés
                sys.path.insert(0, ici)
                from garder_sauvegardes import dossier as garder_dossier
                garder_dossier(cible, dst)
                shutil.rmtree(cible)
            shutil.copytree(dst, cible)
            print(f"Games/Terrier/{nom}/ : {len(fichiers)} fichiers copiés")
        else:
            cmd = [sys.executable, os.path.join(ici, "fa_send.py"), "--port", a.port]
            for loc, rel in fichiers:
                cmd += ["--fichier", f"{loc}=TERRIER:{nom}/{rel}"]
            print(f"Envoi de {len(fichiers)} fichiers vers TERRIER:{nom}/ (Games/Terrier/{nom}/ de la clé) ...")
            subprocess.run(cmd, check=True)
    if a.cable:
        print("Quitte fa_link (Tir ou clic gauche) : il apparaît dans la liste du Terrier.")
    else:
        print("Au prochain lancement du Terrier, il apparaît dans la liste.")

if __name__ == "__main__":
    main()
