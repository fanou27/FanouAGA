#!/usr/bin/env python3
# =====================================================================================
#  FanouAGA - fa_police.py : police TrueType -> police bitmap FAFT pour fa_text.
#  (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#  Usage :  python3 fa_police.py -o police.faf [--ttf chemin.ttf] [--taille 9] [--gras]
#  Caractères 32 à 255 (latin-1 : les accents du français), largeur proportionnelle
#  (16 pixels au plus), sans lissage (un pixel est allumé ou éteint).
# =====================================================================================
import argparse
import os
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

CANDIDATES = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSans{g}.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans{g}.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-{G}.ttf",
]


def trouver(gras):
    for c in CANDIDATES:
        p = c.format(g="-Bold" if gras else "", G="Bold" if gras else "Regular")
        if os.path.isfile(p):
            return p
    sys.exit("fa_police : police introuvable, donnez --ttf (sudo apt install fonts-dejavu-core)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-o", "--sortie", required=True)
    ap.add_argument("--ttf")
    ap.add_argument("--taille", type=int, default=9, help="taille en pixels (défaut 9)")
    ap.add_argument("--gras", action="store_true")
    ap.add_argument("--seuil", type=int, help="0.7.0 : dessin lissé puis seuil (0-255), plus lisible "
                    "aux petites tailles que le dessin net (par exemple 110 pour 8 pixels)")
    a = ap.parse_args()
    police = ImageFont.truetype(a.ttf or trouver(a.gras), a.taille)
    asc, desc = police.getmetrics()
    haut = asc + desc
    premier, nombre = 32, 224
    largeurs, lignes = [], []
    for code in range(premier, premier + nombre):
        ch = bytes([code]).decode("latin-1")
        if code < 0xA0 and code >= 0x7F:
            ch = " "
        l = max(1, min(16, round(police.getlength(ch))))
        if a.seuil:
            img = Image.new("L", (24, haut), 0)
            ImageDraw.Draw(img).text((0, 0), ch, font=police, fill=255)
            img = img.point(lambda v: 1 if v >= a.seuil else 0, "1")
            if ch in ":;":                       # à cette taille, « : » devient une barre :
                import numpy as np               # on le refait avec le point, et sa copie 3 lignes plus haut
                base = Image.new("L", (24, haut), 0)
                ImageDraw.Draw(base).text((0, 0), "." if ch == ":" else ",", font=police, fill=255)
                b = np.array(base) >= a.seuil
                ImageDraw.Draw(base2 := Image.new("L", (24, haut), 0)).text((0, 0), ".", font=police, fill=255)
                p_ = np.array(base2) >= a.seuil
                haut_point = np.zeros_like(p_)
                haut_point[:-4] = p_[4:]
                img = Image.fromarray(np.logical_or(b, haut_point))
        else:
            img = Image.new("1", (24, haut), 0)
            d = ImageDraw.Draw(img)
            d.fontmode = "1"
            d.text((0, 0), ch, font=police, fill=1)
        px = img.load()
        for y in range(haut):
            m = 0
            for x in range(min(l, 16)):
                if px[x, y]:
                    m |= 0x8000 >> x
            lignes.append(m)
        largeurs.append(l)
    donnees = b"FAFT" + struct.pack(">5H", 1, premier, nombre, haut, asc)
    donnees += bytes(largeurs) + (b"\0" if nombre % 2 else b"")
    donnees += b"".join(struct.pack(">H", m) for m in lignes)
    with open(a.sortie, "wb") as f:
        f.write(donnees)
    print(f"{a.sortie} : {nombre} caractères, {haut} lignes de haut, {len(donnees)} octets")


if __name__ == "__main__":
    main()
