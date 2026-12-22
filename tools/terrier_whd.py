#!/usr/bin/env python3
# FanouAGA - terrier_whd.py : prépare un jeu WHDLoad (.lha) pour Le Terrier.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#   terrier_whd.py JEU.lha [--dossier ~/amiga/mesjeux] [--titre "Mon jeu"] [--vignette image.png]
#
# Extrait l'archive (il faut la commande lha : sudo apt install lhasa), trouve le .slave,
# écrit terrier.txt à côté (lancer=WHDLoad X.slave PRELOAD QUITKEY=89, F10 pour revenir)
# et affiche la commande pour l'ajouter au Terrier. QUITKEY est en décimal : « $59 » serait
# pris par le Shell Amiga pour une variable et WHDLoad ne démarrerait pas.
import argparse, os, re, shutil, subprocess, sys, tempfile

def main():
    ap = argparse.ArgumentParser(description="Préparer un jeu WHDLoad pour Le Terrier")
    ap.add_argument("lha")
    ap.add_argument("--dossier", default=os.path.expanduser("~/amiga/mesjeux"))
    ap.add_argument("--titre")
    ap.add_argument("--vignette", help="une image (capture du jeu), mise en 144 x 80")
    a = ap.parse_args()
    if not shutil.which("lha"):
        sys.exit("Il faut la commande lha : sudo apt install lhasa")
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(["lha", "xqw=" + tmp, os.path.abspath(a.lha)], check=True)
        slaves = [os.path.join(r, f) for r, _, fs in os.walk(tmp) for f in fs if f.lower().endswith(".slave")]
        if not slaves:
            sys.exit("Pas de .slave dans l'archive : ce n'est pas un jeu WHDLoad (voir le carrousel).")
        if len(slaves) > 1:
            print("Plusieurs .slave, je prends :", os.path.basename(slaves[0]))
        jeu = os.path.dirname(slaves[0])
        nom = os.path.basename(jeu) if jeu != tmp else re.sub(r"\W+", "", os.path.splitext(os.path.basename(a.lha))[0])
        os.makedirs(a.dossier, exist_ok=True)
        cible = os.path.join(a.dossier, nom)
        if os.path.exists(cible):
            shutil.rmtree(cible)
        shutil.copytree(jeu, cible)
    slave = os.path.basename(slaves[0])
    titre = a.titre or re.sub(r"[_]+", " ", nom)
    with open(os.path.join(cible, "terrier.txt"), "w") as f:
        f.write(f"titre={titre}\ncourt={titre[:16]}\nligne=Jeu WHDLoad.\nligne=F10 : retour\nligne=au Terrier.\n"
                f"lancer=WHDLoad {slave} PRELOAD QUITKEY=89\nordre=50\n")
    if a.vignette:
        from PIL import Image
        im = Image.open(a.vignette).convert("RGB")
        k = max(144 / im.width, 80 / im.height)
        im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
        x, y = (im.width - 144) // 2, (im.height - 80) // 2
        im.crop((x, y, x + 144, y + 80)).save(os.path.join(cible, "vignette.png"))
    print(f"{cible}/ prêt ({slave}). Pour l'ajouter :")
    print(f"  make terrier-ajouter JEU={cible} CLE=/media/fanou/A1200")
    print(f"  make terrier-envoyer JEU={cible}        (par le câble, fa_link lancé du Terrier)")

if __name__ == "__main__":
    main()
