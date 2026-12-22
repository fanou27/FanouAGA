#!/usr/bin/env python3
# FanouAGA - Le Terrier : fabrique rideau.h, le coyote du rideau (écran système 16 couleurs
# montré pendant les lancements). Couleur 0 = fond, 1 = texte, 2..15 = le coyote (14 teintes).
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT. Le coyote (coyote.png) est de Fanou.
import os
from PIL import Image
ici = os.path.dirname(os.path.abspath(__file__))
c = Image.open(os.path.join(ici, "coyote.png")).convert("RGBA")
W, H = c.size
rgb = Image.new("RGB", (W, H), (0, 0, 0)); rgb.paste(c, mask=c.split()[3])
q = rgb.quantize(colors=14, method=Image.Quantize.MEDIANCUT)
pal = q.getpalette()[:14 * 3]
alpha = c.split()[3]
pix = [0 if alpha.getpixel((x, y)) < 128 else q.getpixel((x, y)) + 2 for y in range(H) for x in range(W)]
with open(os.path.join(ici, "rideau.h"), "w") as o:
    o.write("/* produit par rideau.py - ne pas modifier */\n")
    o.write(f"#define RID_L {W}\n#define RID_H {H}\n")
    o.write("static const ULONG rid_pal[16] = { 0x0A0818, 0xF0962A,\n    ")
    o.write(", ".join("0x%02X%02X%02X" % tuple(pal[i*3:i*3+3]) for i in range(14)) + " };\n")
    o.write(f"static const UBYTE rid_pix[{len(pix)}] = {{\n")
    for i in range(0, len(pix), 60): o.write("    " + ",".join(map(str, pix[i:i+60])) + ",\n")
    o.write("};\n")
print(f"rideau.h : {W}x{H}")
