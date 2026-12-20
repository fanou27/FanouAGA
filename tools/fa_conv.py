#!/usr/bin/env python3
# =====================================================================================
#  FanouAGA - fa_conv.py : convertit une image PC (PNG, JPEG...) au format FAIM de l'Amiga.
#  (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#  Usage :  python3 fa_conv.py image.png -o image.fai [--couleurs 256] [--tramage]
#                                            [--largeur 320 --hauteur 215]
#
#  - réduit l'image à N couleurs (256 au plus) par la méthode « median cut », sauf
#    si elle est déjà en couleurs indexées avec assez peu de couleurs ;
#  - écrit la palette en 24 bits et les plans de bits ENTRELACÉS (ligne par ligne,
#    plan par plan), prêts à copier dans un écran fa_screen ;
#  - le nombre de plans est le plus petit qui contient les N couleurs.
#
#  Format FAIM (gros-boutiste) : 'FAIM', version 1, largeur, hauteur, plans, couleurs
#  (5 mots de 16 bits), palette (3 octets par couleur), zéros jusqu'à un multiple de 8
#  octets, puis les plans : rowbytes = largeur arrondie à 16 pixels, / 8.
#
#  Il faut Pillow :  sudo apt install python3-pil
# =====================================================================================
import argparse
import struct
import sys

try:
    from PIL import Image
except ImportError:
    sys.exit("fa_conv : il faut Pillow (sudo apt install python3-pil)")


def reduire(img, couleurs, tramage):
    """Rend une image en mode P avec au plus `couleurs` couleurs."""
    if img.mode == "P":
        utilisees = len(img.getcolors(256) or [])
        if 0 < utilisees <= couleurs:
            return img
    rgb = img.convert("RGB")
    return rgb.quantize(colors=couleurs, method=Image.Quantize.MEDIANCUT,
                        dither=Image.Dither.FLOYDSTEINBERG if tramage else Image.Dither.NONE)


def plans_entrelaces(img, plans):
    """Octets des plans de bits entrelacés d'une image en mode P."""
    larg, haut = img.size
    rowbytes = (larg + 15) // 16 * 2
    pixels = img.load()
    sortie = bytearray(rowbytes * plans * haut)
    for y in range(haut):
        base = y * rowbytes * plans
        for x in range(larg):
            c = pixels[x, y]
            if not c:
                continue
            octet, bit = x >> 3, 0x80 >> (x & 7)
            for p in range(plans):
                if c & (1 << p):
                    sortie[base + p * rowbytes + octet] |= bit
    return bytes(sortie)


def ecrire_faim(img, chemin):
    """Écrit une image en mode P au format FAIM ; rend (plans, couleurs, octets)."""
    pal = img.getpalette() or []
    utilisees = max(img.getdata()) + 1 if img.width and img.height else 1
    ncoul = max(2, utilisees)
    plans = max(1, (ncoul - 1).bit_length())
    ncoul = min(256, max(ncoul, 1))
    entete = b"FAIM" + struct.pack(">5H", 1, img.width, img.height, plans, ncoul)
    palette = bytearray()
    for i in range(ncoul):
        palette += bytes(pal[i * 3:i * 3 + 3] or b"\0\0\0")
    donnees = entete + palette
    donnees += b"\0" * ((-len(donnees)) % 8)
    donnees += plans_entrelaces(img, plans)
    with open(chemin, "wb") as f:
        f.write(donnees)
    return plans, ncoul, len(donnees)


def convertir(source, chemin, couleurs=256, tramage=False, largeur=None, hauteur=None):
    img = Image.open(source) if isinstance(source, str) else source
    if largeur and hauteur and img.size != (largeur, hauteur):
        img = img.resize((largeur, hauteur), Image.Resampling.LANCZOS)
    img = reduire(img, couleurs, tramage)
    return ecrire_faim(img, chemin)


def main():
    ap = argparse.ArgumentParser(description="PNG -> image FAIM (plans entrelacés) pour FanouAGA")
    ap.add_argument("image")
    ap.add_argument("-o", "--sortie", required=True)
    ap.add_argument("--couleurs", type=int, default=256, help="2 à 256 (défaut 256)")
    ap.add_argument("--tramage", action="store_true", help="tramage Floyd-Steinberg")
    ap.add_argument("--largeur", type=int)
    ap.add_argument("--hauteur", type=int)
    a = ap.parse_args()
    if not 2 <= a.couleurs <= 256:
        sys.exit("fa_conv : --couleurs doit aller de 2 à 256")
    plans, ncoul, octets = convertir(a.image, a.sortie, a.couleurs, a.tramage, a.largeur, a.hauteur)
    print(f"{a.sortie} : {plans} plans, {ncoul} couleurs, {octets} octets")


if __name__ == "__main__":
    main()
