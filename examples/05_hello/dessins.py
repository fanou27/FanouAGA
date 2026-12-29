#!/usr/bin/env python3
# FanouAGA - exemple 05 : fabrique hello_dessins.h (le coyote et le titre en pixels).
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
# coyote.txt : '.' transparent, k contour, o pelage, y ventre, e oeil.
# Le titre est rendu avec DejaVu Sans Bold puis seuillé : 1 bit par pixel.
import os
from PIL import Image, ImageDraw, ImageFont
ici = os.path.dirname(os.path.abspath(__file__))
L = [l.rstrip("\n") for l in open(os.path.join(ici, "coyote.txt")) if l.strip()]
W = max(map(len, L)); H = len(L)
code = {".": 0, "k": 1, "o": 2, "y": 3, "e": 4}
pix = [code[c] for l in L for c in l.ljust(W, ".")]
TITRE = "Fanou Say Hello Amiga"
f = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 22)
d0 = ImageDraw.Draw(Image.new("L", (1, 1)))
x0, y0, x1, y1 = d0.textbbox((0, 0), TITRE, font=f)
tw, th = x1 - x0, y1 - y0
im = Image.new("L", (tw, th)); ImageDraw.Draw(im).text((-x0, -y0), TITRE, font=f, fill=255)
txt = [1 if im.getpixel((x, y)) > 110 else 0 for y in range(th) for x in range(tw)]
def tab(nom, v):
    s = f"static const UBYTE {nom}[{len(v)}] = {{\n"
    for i in range(0, len(v), 40): s += "    " + ",".join(map(str, v[i:i + 40])) + ",\n"
    return s + "};\n"
with open(os.path.join(ici, "hello_dessins.h"), "w") as o:
    o.write("/* produit par dessins.py - ne pas modifier */\n")
    o.write(f"#define COYOTE_L {W}\n#define COYOTE_H {H}\n#define TITRE_L {tw}\n#define TITRE_H {th}\n")
    o.write(tab("coyote", pix)); o.write(tab("titre", txt))
print(f"coyote {W}x{H}, titre {tw}x{th}")
