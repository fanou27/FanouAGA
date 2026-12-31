#!/usr/bin/env python3
# FanouAGA - La Console de Fanou : le fond du carrousel (320 x 256), la nuit du désert.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT. by Fanou & Claude.
#   python3 examples/09_console/fond.py SORTIE.png
# Le ciel en dégradé, des étoiles, la lune, les dunes et le coyote de Fanou (06_terrier/coyote.png)
# assis en bas à gauche. Le bas reste sombre : le titre et la description s'y écrivent.
# Converti ensuite en 112 couleurs (tools/fa_conv.py --couleurs 112).
import os, random, sys, math
from PIL import Image, ImageDraw, ImageFilter

ICI = os.path.dirname(os.path.abspath(__file__))
L, H = 320, 256
random.seed(1972)

def melange(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

im = Image.new("RGB", (L, H))
d = ImageDraw.Draw(im)
# le ciel : nuit en haut, violet, puis l'orange de l'horizon vers y = 150
haut, milieu, bas = (10, 8, 30), (52, 24, 78), (196, 92, 48)
for y in range(H):
    if y < 110: c = melange(haut, milieu, y / 110)
    elif y < 152: c = melange(milieu, bas, (y - 110) / 42)
    else: c = bas
    d.line([(0, y), (L, y)], fill=c)
# les étoiles
for _ in range(120):
    x, y = random.randrange(L), random.randrange(20, 120)
    v = random.randrange(120, 255)
    d.point((x, y), fill=(v, v, min(255, v + 20)))
for _ in range(10):
    x, y = random.randrange(L), random.randrange(22, 100)
    d.point([(x, y), (x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], fill=(255, 250, 220))
# la lune, en haut à droite, avec un halo
halo = Image.new("RGB", (L, H), (0, 0, 0))
dh = ImageDraw.Draw(halo)
dh.ellipse((262, 20, 314, 72), fill=(120, 90, 130))
halo = halo.filter(ImageFilter.GaussianBlur(10))
px = im.load()
hp = halo.load()
for y in range(H):
    for x in range(L):
        r, g, b = px[x, y]; hr, hg, hb = hp[x, y]
        px[x, y] = (min(255, r + hr // 2), min(255, g + hg // 2), min(255, b + hb // 2))
d = ImageDraw.Draw(im)
d.ellipse((276, 28, 302, 54), fill=(246, 234, 196))
for cx, cy, r in ((284, 36, 3), (293, 45, 4), (287, 47, 2)):
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(222, 206, 166))
# les dunes : trois plans de plus en plus sombres
def dune(y0, amp, per, phase, couleur):
    pts = [(0, H)]
    for x in range(0, L + 1, 2):
        pts.append((x, y0 + amp * math.sin(x / per + phase) + amp / 2 * math.sin(x / (per / 2.7) + phase * 2)))
    pts.append((L, H))
    d.polygon(pts, fill=couleur)
dune(150, 6, 40, 0.3, (86, 38, 52))
dune(160, 8, 55, 1.7, (46, 22, 42))
dune(176, 6, 70, 2.9, (22, 12, 30))
d.rectangle((0, 196, L, H), fill=(14, 9, 24))
for y in range(176, 200):                       # fondu des dunes vers le bas sombre
    for x in range(L):
        t = (y - 176) / 24
        r, g, b = px[x, y]
        px[x, y] = melange((r, g, b), (14, 9, 24), t * 0.8)
# un cactus à droite
d.rectangle((300, 140, 304, 178), fill=(18, 10, 26))
d.rectangle((294, 150, 297, 162), fill=(18, 10, 26)); d.rectangle((294, 159, 300, 162), fill=(18, 10, 26))
d.rectangle((307, 146, 310, 158), fill=(18, 10, 26)); d.rectangle((304, 155, 310, 158), fill=(18, 10, 26))
# le coyote de Fanou, en bas à gauche
coy = Image.open(os.path.join(ICI, "..", "06_terrier", "coyote.png")).convert("RGBA")
im.paste(coy, (4, 208), coy)
# une signature discrète
d.text((228, 244), "by Fanou & Claude", fill=(70, 56, 96))
im.save(sys.argv[1] if len(sys.argv) > 1 else "fond.png")
