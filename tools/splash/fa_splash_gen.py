#!/usr/bin/env python3
# FanouAGA - fabrique src/fa_splash_img.h : le coyote et les textes de l'écran de démarrage
# « Jeu développé avec AmigaStudio By Fanou » (fa_splash, 0.21.0).
# (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT.
# coyote.txt : '.' transparent, k contour, o pelage, y ventre, e oeil. Textes : DejaVu Sans, 1 bit.
import os, sys
from PIL import Image, ImageDraw, ImageFont
ici = os.path.dirname(os.path.abspath(__file__))
sortie = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ici, "..", "..", "src", "fa_splash_img.h")
L = [l.rstrip("\n") for l in open(os.path.join(ici, "coyote.txt")) if l.strip()]
W = max(map(len, L)); H = len(L)
code = {".": 0, "k": 1, "o": 2, "y": 3, "e": 4}
pix = [code[c] for l in L for c in l.ljust(W, ".")]
D = "/usr/share/fonts/truetype/dejavu/"
def rendu(texte, police, taille):
    f = ImageFont.truetype(D + police, taille)
    x0, y0, x1, y1 = ImageDraw.Draw(Image.new("L", (1, 1))).textbbox((0, 0), texte, font=f)
    im = Image.new("L", (x1 - x0, y1 - y0)); ImageDraw.Draw(im).text((-x0, -y0), texte, font=f, fill=255)
    return im.width, im.height, [1 if im.getpixel((x, y)) > 110 else 0 for y in range(im.height) for x in range(im.width)]
textes = [("L1", "Jeu développé avec", "DejaVuSans.ttf", 13),
          ("L2", "AmigaStudio", "DejaVuSans-Bold.ttf", 26),
          ("L3", "By Fanou", "DejaVuSans-Bold.ttf", 15)]
def tab(nom, v):
    s = f"static const UBYTE {nom}[{len(v)}] = {{\n"
    for i in range(0, len(v), 40): s += "    " + ",".join(map(str, v[i:i + 40])) + ",\n"
    return s + "};\n"
with open(sortie, "w") as o:
    o.write("/* produit par tools/splash/fa_splash_gen.py - ne pas modifier */\n")
    o.write(f"#define SPL_COY_L {W}\n#define SPL_COY_H {H}\n")
    o.write(tab("spl_coyote", pix))
    for nom, t, pol, taille in textes:
        w, h, bits = rendu(t, pol, taille)
        o.write(f"#define SPL_{nom}_L {w}\n#define SPL_{nom}_H {h}\n")
        o.write(tab("spl_" + nom.lower(), bits))
print("fa_splash_img.h écrit")
