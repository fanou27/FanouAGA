#!/usr/bin/env python3
# FanouAGA - fabrique src/fa_splash_scene.h : l'écran de démarrage des jeux (fa_splash, 0.22.0)
# dans le décor du Terrier (nuit du désert, lune, le coyote de Fanou), avec « Jeu développé avec
# AmigaStudio By Fanou » et le badge de Fanou. 320 x 256, 64 couleurs, 6 plans compressés en ByteRun1.
# (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT. Le coyote et le logo sont de Fanou.
import cairocffi as cairo, random, os, sys
from PIL import Image, ImageDraw, ImageFont
ici = os.path.dirname(os.path.abspath(__file__))
sortie = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ici, "..", "..", "src", "fa_splash_scene.h")
apercu = sys.argv[2] if len(sys.argv) > 2 else None
S = 4
surf = cairo.ImageSurface(cairo.FORMAT_RGB24, 320 * S, 256 * S); c = cairo.Context(surf); c.scale(S, S)
g = cairo.LinearGradient(0, 0, 0, 215)
for t, col in [(0, (0.03, 0.04, 0.14)), (0.45, (0.13, 0.08, 0.30)), (0.75, (0.48, 0.17, 0.34)), (0.92, (0.90, 0.42, 0.20)), (1, (0.98, 0.68, 0.34))]:
    g.add_color_stop_rgb(t, *col)
c.set_source(g); c.rectangle(0, 0, 320, 256); c.fill()
random.seed(3)
for i in range(90):
    x, y = random.uniform(0, 320), random.uniform(4, 150)
    c.set_source_rgba(1, 1, 0.95, random.uniform(0.45, 1)); c.arc(x, y, random.choice([0.4, 0.5, 0.7]), 0, 7); c.fill()
mx, my, mr = 96, 82, 30
for k in range(12, 0, -1):
    c.set_source_rgba(1, 0.95, 0.8, 0.03); c.arc(mx, my, mr + k * 3, 0, 7); c.fill()
rg = cairo.RadialGradient(mx - 8, my - 8, 4, mx, my, mr); rg.add_color_stop_rgb(0, 1, 0.98, 0.9); rg.add_color_stop_rgb(1, 0.93, 0.85, 0.66)
c.set_source(rg); c.arc(mx, my, mr, 0, 7); c.fill()
for (dx, dy, rr) in [(-9, -6, 5.5), (8, 9, 4), (11, -11, 2.8), (-3, 13, 3.2)]:
    c.set_source_rgba(0.80, 0.71, 0.54, 0.45); c.arc(mx + dx, my + dy, rr, 0, 7); c.fill()
def poly(pts, col):
    c.set_source_rgb(*col); c.move_to(*pts[0]); [c.line_to(*p) for p in pts[1:]]; c.close_path(); c.fill()
poly([(0, 215), (0, 192), (24, 190), (32, 182), (70, 182), (78, 192), (130, 194), (150, 199), (185, 197), (190, 186), (240, 184), (250, 195), (320, 197), (320, 215)], (0.30, 0.12, 0.22))
poly([(0, 256), (0, 210), (60, 206), (120, 212), (200, 208), (260, 213), (320, 210), (320, 256)], (0.13, 0.06, 0.12))
c.set_source_rgb(0.09, 0.04, 0.09); c.set_line_cap(cairo.LINE_CAP_ROUND)
for (x, y, h) in [(140, 212, 22), (292, 211, 17)]:
    c.set_line_width(4.5); c.move_to(x, y); c.line_to(x, y - h); c.stroke(); c.set_line_width(3.2)
    c.move_to(x, y - h * 0.45); c.curve_to(x - 8, y - h * 0.45, x - 8, y - h * 0.55, x - 8, y - h * 0.78); c.stroke()
    c.move_to(x, y - h * 0.6); c.curve_to(x + 7, y - h * 0.6, x + 7, y - h * 0.7, x + 7, y - h * 0.88); c.stroke()
c.set_source_rgb(0.08, 0.035, 0.08)
c.move_to(0, 256); c.line_to(0, 226); c.curve_to(20, 218, 40, 214, 62, 213); c.curve_to(86, 212, 106, 214, 120, 220)
c.curve_to(132, 226, 140, 238, 146, 256); c.close_path(); c.fill()
tmp = sortie + ".4x.png"; surf.write_to_png(tmp)
im = Image.open(tmp).resize((320, 256), Image.LANCZOS).convert("RGBA"); os.remove(tmp)
coy = Image.open(os.path.join(ici, "coyote.png")).convert("RGBA"); coy = coy.resize((coy.width * 2, coy.height * 2), Image.NEAREST)
im.alpha_composite(coy, (16, 214 - coy.height + 2))
logo = Image.open(os.path.join(ici, "logo-fanou.png")).convert("RGBA").resize((64, 64), Image.LANCZOS)
im.alpha_composite(logo, (240 - 32, 22))
d = ImageDraw.Draw(im); F = "/usr/share/fonts/truetype/dejavu/"
def centre(y, t, pol, taille, col, ombre=True):
    f = ImageFont.truetype(F + pol, taille); l = d.textlength(t, font=f); x = 240 - l / 2
    if ombre:
        for dx, dy in [(1, 1), (2, 2)]: d.text((x + dx, y + dy), t, font=f, fill=(20, 8, 24))
    d.text((x, y), t, font=f, fill=col)
centre(96, "Jeu développé avec", "DejaVuSans.ttf", 11, (235, 220, 195))
centre(113, "AmigaStudio", "DejaVuSans-Bold.ttf", 20, (240, 150, 40))
centre(142, "By Fanou", "DejaVuSans-Bold.ttf", 13, (250, 230, 200))
rgb = im.convert("RGB")
q = rgb.quantize(colors=64, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
if apercu: q.convert("RGB").save(apercu)
pal = (q.getpalette() + [0] * 192)[:192]; px = q.load()
def byterun1(r):
    o = []; i = 0; n = len(r)
    while i < n:
        j = i
        while j + 1 < n and r[j + 1] == r[i] and j - i < 127: j += 1
        if j > i:
            o += [257 - (j - i + 1), r[i]]; i = j + 1; continue
        j = i
        while j + 1 < n and j - i < 127 and not (j + 2 < n and r[j + 1] == r[j + 2]): j += 1
        o += [j - i] + r[i:j + 1]; i = j + 1
    return o
data = []
for y in range(256):
    for p in range(6):
        row = []
        for xb in range(40):
            b = 0
            for k in range(8): b = (b << 1) | ((px[xb * 8 + k, y] >> p) & 1)
            row.append(b)
        data += byterun1(row)
with open(sortie, "w") as o:
    o.write("/* produit par tools/splash/fa_splash_scene.py - ne pas modifier */\n")
    o.write("#define SPL_SC_L 320\n#define SPL_SC_H 256\n#define SPL_SC_P 6\n")
    o.write("static const ULONG spl_sc_pal[64] = {\n    " + ",".join("0x%02x%02x%02x" % tuple(pal[i * 3:i * 3 + 3]) for i in range(64)) + " };\n")
    o.write(f"static const UBYTE spl_sc[{len(data)}] = {{\n")
    for i in range(0, len(data), 32): o.write("    " + ",".join(map(str, data[i:i + 32])) + ",\n")
    o.write("};\n")
print(f"fa_splash_scene.h écrit : {len(data)} octets compressés (au lieu de {256*6*40})")
