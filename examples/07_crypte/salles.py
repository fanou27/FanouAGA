#!/usr/bin/env python3
"""FanouAGA - La Crypte : dessine les 6 salles (320 x 176, vue subjective) en PNG.
(c) 2026 ALONSO Stéphane [Fanou] - licence MIT. Images originales, calculées.

    python3 examples/07_crypte/salles.py DOSSIER_SORTIE

Une petite scène 3D : la caméra regarde vers le nord (+z), le couloir fait 2 de large et
2 de haut (x et y de -1 à +1), le mur du fond est à z = PROF. Les pierres, les dalles et
les poutres sont des quadrilatères 3D projetés, assombris avec la distance et éclairés par
les torches. Les sorties sont des ouvertures : au fond (nord), à droite (est), à gauche
(ouest). Le rendu se fait 4 fois plus grand puis il est réduit (anticrénelage).
"""
import math, os, random, sys
import cairocffi as cairo
from PIL import Image

L, H, S = 320, 176, 4
CX, CY, F = 160.0, 84.0, 150.0

def proj(p):
    x, y, z = p
    return (CX + F * x / z, CY - F * y / z)

class Scene:
    def __init__(self, prof, lumieres, teinte=(1.0, 0.82, 0.55), seed=1):
        self.surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, L * S, H * S)
        self.c = cairo.Context(self.surf); self.c.scale(S, S)
        self.prof, self.lum, self.teinte = prof, lumieres, teinte
        self.r = random.Random(seed)

    # éclairage : ambiance faible + torches (x, y, z, force), atténué par la distance
    def eclat(self, p):
        x, y, z = p
        e = 0.07 + 0.28 / (1 + 0.6 * (z - 1) ** 2)
        for (lx, ly, lz, f) in self.lum:
            d2 = (x - lx) ** 2 + (y - ly) ** 2 + (z - lz) ** 2
            e += 0.75 * f / (0.25 + 1.6 * d2)
        return min(e, 1.25)

    def couleur(self, base, p, var=0.0):
        e = self.eclat(p) * (1 + var)
        t = self.teinte
        return tuple(max(0.0, min(1.0, base[i] * e * (0.55 + 0.45 * t[i]))) for i in range(3))

    def quad(self, pts, col, contour=None, lw=0.6):
        c = self.c
        q = [proj(p) for p in pts]
        c.move_to(*q[0]); [c.line_to(*v) for v in q[1:]]; c.close_path()
        c.set_source_rgb(*col)
        if contour:
            c.fill_preserve(); c.set_source_rgb(*contour); c.set_line_width(lw); c.stroke()
        else:
            c.fill()

    # --- murs, sol, plafond --------------------------------------------------------------
    def mur_lateral(self, cote, trous=(), base=(0.44, 0.42, 0.38), mousse=0.22):
        """cote = -1 (gauche) ou +1 (droite). trous : (z0, z1, haut) des ouvertures."""
        x = cote * 1.0
        zs = [1.0]
        z = 1.0
        while z < self.prof:
            z = min(self.prof, z + self.r.uniform(0.28, 0.42)); zs.append(z)
        rangs = 7
        for j in range(rangs):
            y0, y1 = -1 + 2 * j / rangs, -1 + 2 * (j + 1) / rangs
            dec = self.r.uniform(0, 0.15) * (j % 2)
            for i in range(len(zs) - 1):
                z0, z1 = zs[i] + dec, min(self.prof, zs[i + 1] + dec)
                if z1 <= z0: continue
                zm, ym = (z0 + z1) / 2, (y0 + y1) / 2
                if any(a <= zm <= b and ym < h for (a, b, h) in trous): continue
                v = self.r.uniform(-0.18, 0.18)
                b = base
                if self.r.random() < mousse * (1.6 if j < 2 else 0.6):
                    m = self.r.uniform(0.25, 0.6)          # mousse plus ou moins prise
                    b = (base[0] * (1 - 0.45 * m), base[1] * (1 - 0.1 * m), base[2] * (1 - 0.6 * m))
                col = self.couleur(b, (x, ym, zm), v)
                joint = self.couleur((0.12, 0.11, 0.10), (x, ym, zm))
                self.quad([(x, y0, z0), (x, y1, z0), (x, y1, z1), (x, y0, z1)], col, joint, 0.45)
        for (a, b, h) in trous:                 # ouverture : noir profond et un arc
            self.ouverture_laterale(x, a, b, h)

    def ouverture_laterale(self, x, z0, z1, h):
        self.quad([(x, -1, z0), (x, h, z0), (x, h, z1), (x, -1, z1)], (0.02, 0.015, 0.02))
        zm = (z0 + z1) / 2
        arc = [(x, h + 0.18 * math.sin(math.pi * t), z0 + (z1 - z0) * t) for t in [i / 12 for i in range(13)]]
        q = [proj(p) for p in arc]
        c = self.c
        c.move_to(*q[0]); [c.line_to(*v) for v in q[1:]]
        c.set_source_rgb(*self.couleur((0.55, 0.52, 0.48), (x, h, zm))); c.set_line_width(2.2); c.stroke()

    def mur_fond(self, ouverture=None, base=(0.46, 0.45, 0.42)):
        z = self.prof
        rangs, cols = 7, 6
        for j in range(rangs):
            y0, y1 = -1 + 2 * j / rangs, -1 + 2 * (j + 1) / rangs
            dec = 0.5 if j % 2 else 0
            for i in range(-1, cols + 1):
                x0 = -1 + 2 * (i + dec) / cols; x1 = x0 + 2 / cols
                x0, x1 = max(-1, x0), min(1, x1)
                if x1 <= x0: continue
                xm, ym = (x0 + x1) / 2, (y0 + y1) / 2
                if ouverture and abs(xm) < ouverture[0] and ym < ouverture[1]: continue
                v = self.r.uniform(-0.16, 0.16)
                col = self.couleur(base, (xm, ym, z), v)
                self.quad([(x0, y0, z), (x0, y1, z), (x1, y1, z), (x1, y0, z)], col,
                          self.couleur((0.12, 0.11, 0.10), (xm, ym, z)), 0.45)

    def sol(self, base=(0.42, 0.42, 0.40)):
        z = 1.0
        while z < self.prof:
            z1 = min(self.prof, z + self.r.uniform(0.3, 0.45))
            n = self.r.choice([3, 4])
            xs = sorted([-1, 1] + [self.r.uniform(-0.8, 0.8) for _ in range(n - 1)])
            for i in range(len(xs) - 1):
                xm, zm = (xs[i] + xs[i + 1]) / 2, (z + z1) / 2
                v = self.r.uniform(-0.2, 0.15)
                b = base if self.r.random() > 0.25 else (base[0] * 0.8, base[1] * 0.95, base[2] * 0.6)
                self.quad([(xs[i], -1, z), (xs[i + 1], -1, z), (xs[i + 1], -1, z1), (xs[i], -1, z1)],
                          self.couleur(b, (xm, -1, zm), v), self.couleur((0.1, 0.1, 0.09), (xm, -1, zm)), 0.5)
            z = z1

    def plafond(self, base=(0.30, 0.29, 0.28), poutres=True):
        z = 1.0
        while z < self.prof:
            z1 = min(self.prof, z + 0.5)
            self.quad([(-1, 1, z), (1, 1, z), (1, 1, z1), (-1, 1, z1)],
                      self.couleur(base, (0, 1, (z + z1) / 2), self.r.uniform(-0.1, 0.1)),
                      self.couleur((0.1, 0.1, 0.09), (0, 1, z)), 0.4)
            z = z1
        if poutres:
            for zb in [1.4 + 0.9 * k for k in range(int(self.prof))]:
                if zb >= self.prof - 0.1: break
                b = (0.40, 0.25, 0.14)
                self.quad([(-1, 0.94, zb), (1, 0.94, zb), (1, 0.94, zb + 0.12), (-1, 0.94, zb + 0.12)],
                          self.couleur(b, (0, 0.95, zb)))
                self.quad([(-1, 0.94, zb), (1, 0.94, zb), (1, 1, zb), (-1, 1, zb)],
                          self.couleur((b[0] * 1.2, b[1] * 1.2, b[2] * 1.2), (0, 0.97, zb)))

    # --- décors --------------------------------------------------------------------------
    def arche_fond(self, large=0.42, haut=0.45, porte=None):
        """Ouverture au fond ; porte = None (noir), 'bois' ou 'fermee' (bois + serrure)."""
        z = self.prof
        c = self.c
        def chemin():
            c.move_to(*proj((-large, -1, z))); c.line_to(*proj((-large, haut, z)))
            for i in range(1, 17):
                a = math.pi - math.pi * i / 16
                c.line_to(*proj((large * math.cos(a), haut + large * 0.8 * math.sin(a), z)))
            c.line_to(*proj((large, -1, z))); c.close_path()
        chemin()
        if porte is None:
            g = cairo.LinearGradient(0, proj((0, haut, z))[1], 0, proj((0, -1, z))[1])
            g.add_color_stop_rgb(0, 0.01, 0.01, 0.02); g.add_color_stop_rgb(1, 0.06, 0.05, 0.05)
            c.set_source(g); c.fill()
        else:
            c.set_source_rgb(*self.couleur((0.42, 0.26, 0.13), (0, 0, z))); c.fill()
            for k in range(-3, 4):          # planches
                xk = large * k / 3.5
                c.move_to(*proj((xk, -1, z))); c.line_to(*proj((xk, haut + 0.25, z)))
                c.set_source_rgb(*self.couleur((0.22, 0.13, 0.07), (0, 0, z))); c.set_line_width(0.6); c.stroke()
            for yb in (-0.55, 0.05, haut - 0.05):   # ferrures
                c.move_to(*proj((-large, yb, z))); c.line_to(*proj((large, yb, z)))
                c.set_source_rgb(*self.couleur((0.18, 0.18, 0.2), (0, yb, z))); c.set_line_width(1.6); c.stroke()
            if porte == "fermee":
                px, py = proj((large * 0.6, -0.2, z))
                c.rectangle(px - 2.5, py - 3, 5, 6); c.set_source_rgb(*self.couleur((0.55, 0.45, 0.2), (0, 0, z))); c.fill()
                c.arc(px, py - 0.5, 0.9, 0, 7); c.set_source_rgb(0.05, 0.03, 0.02); c.fill()
        chemin()
        c.set_source_rgb(*self.couleur((0.62, 0.6, 0.55), (0, haut, z))); c.set_line_width(1.8); c.stroke()

    def torche(self, cote, z, y=0.15):
        x = cote * 0.98
        sx, sy = proj((x, y, z)); k = F / z / 40
        c = self.c
        c.move_to(sx, sy); c.line_to(sx - cote * 5 * k, sy - 6 * k)
        c.set_source_rgb(0.15, 0.1, 0.07); c.set_line_width(2.2 * k); c.stroke()
        fx, fy = sx - cote * 5 * k, sy - 6 * k
        for r, a in [(26, 0.05), (16, 0.09), (9, 0.16)]:
            g = cairo.RadialGradient(fx, fy - 3 * k, 0, fx, fy - 3 * k, r * k)
            g.add_color_stop_rgba(0, 1, 0.75, 0.3, a * 3); g.add_color_stop_rgba(1, 1, 0.5, 0.1, 0)
            c.set_source(g); c.arc(fx, fy - 3 * k, r * k, 0, 7); c.fill()
        c.move_to(fx - 2.2 * k, fy); c.curve_to(fx - 2.5 * k, fy - 5 * k, fx, fy - 7 * k, fx + 0.3 * k, fy - 10 * k)
        c.curve_to(fx + 1.5 * k, fy - 6 * k, fx + 2.6 * k, fy - 4 * k, fx + 2.2 * k, fy); c.close_path()
        c.set_source_rgb(1, 0.62, 0.18); c.fill()
        c.move_to(fx - 1 * k, fy); c.curve_to(fx - 1 * k, fy - 3 * k, fx, fy - 4 * k, fx + 0.2 * k, fy - 6 * k)
        c.curve_to(fx + 1 * k, fy - 3 * k, fx + 1.2 * k, fy - 2 * k, fx + 1 * k, fy); c.close_path()
        c.set_source_rgb(1, 0.92, 0.55); c.fill()

    def crane(self, sx, sy, k, lum=0.8):
        c = self.c
        c.arc(sx, sy, 2.6 * k, 0, 7); c.set_source_rgb(0.86 * lum, 0.8 * lum, 0.66 * lum); c.fill()
        c.rectangle(sx - 1.6 * k, sy + 1.4 * k, 3.2 * k, 2 * k); c.fill()
        c.set_source_rgb(0.05, 0.04, 0.04)
        for dx in (-1, 1):
            c.arc(sx + dx * 1.05 * k, sy + 0.2 * k, 0.75 * k, 0, 7); c.fill()
        c.move_to(sx, sy + 1 * k); c.line_to(sx - 0.4 * k, sy + 1.8 * k); c.line_to(sx + 0.4 * k, sy + 1.8 * k); c.close_path(); c.fill()

    def niches_cranes(self, cote, zs):
        for z in zs:
            x = cote * 1.0
            self.quad([(x, -0.1, z - 0.18), (x, 0.35, z - 0.18), (x, 0.35, z + 0.18), (x, -0.1, z + 0.18)], (0.03, 0.025, 0.03))
            sx, sy = proj((x * 0.99, 0.08, z)); k = F / z / 55
            l = min(1.0, self.eclat((x, 0.1, z)))
            for dz in (-0.08, 0.08):
                sx2, _ = proj((x * 0.99, 0.08, z + dz))
                self.crane(sx2, sy, k, l)

    def os_au_sol(self, x, z, n=7):
        c = self.c
        for i in range(n):
            px, py = proj((x + self.r.uniform(-0.25, 0.25), -0.98, z + self.r.uniform(-0.2, 0.2)))
            k = F / z / 60; a = self.r.uniform(0, math.pi)
            l = min(1.0, self.eclat((x, -1, z)))
            c.save(); c.translate(px, py); c.rotate(a)
            c.set_source_rgb(0.82 * l, 0.76 * l, 0.62 * l)
            c.rectangle(-4 * k, -0.6 * k, 8 * k, 1.2 * k); c.fill()
            for e in (-4, 4):
                c.arc(e * k, -0.6 * k, 0.9 * k, 0, 7); c.arc(e * k, 0.6 * k, 0.9 * k, 0, 7); c.fill()
            c.restore()
        px, py = proj((x, -0.9, z)); self.crane(px, py, F / z / 50, min(1.0, self.eclat((x, -1, z))))

    def toiles(self):
        c = self.c
        for (x0, y0, sx, sy) in [(0, 0, 1, 1), (L, 0, -1, 1)]:
            c.set_source_rgba(0.85, 0.85, 0.8, 0.35); c.set_line_width(0.45)
            for r in (10, 18, 26, 34):
                c.move_to(x0 + sx * r, y0)
                c.curve_to(x0 + sx * r * 0.8, y0 + sy * r * 0.3, x0 + sx * r * 0.3, y0 + sy * r * 0.8, x0, y0 + sy * r)
                c.stroke()
            for a in (0.15, 0.5, 0.85):
                c.move_to(x0, y0); c.line_to(x0 + sx * 38 * math.cos(a * math.pi / 2), y0 + sy * 38 * math.sin(a * math.pi / 2)); c.stroke()

    def chaines(self, cote, z):
        c = self.c; x = cote * 0.99
        for dz in (-0.15, 0.15):
            sx, sy = proj((x, 0.6, z + dz)); ex, ey = proj((x, 0.0, z + dz)); k = F / z / 60
            n = 7
            for i in range(n):
                t = i / n
                px, py = sx + (ex - sx) * t, sy + (ey - sy) * t + math.sin(t * math.pi) * 4 * k
                c.set_source_rgb(0.32, 0.32, 0.36); c.set_line_width(0.9 * k)
                c.arc(px, py, 1.4 * k, 0, 7); c.stroke()
            c.set_source_rgb(0.4, 0.38, 0.4); c.set_line_width(1.2 * k)
            c.arc(ex, ey + 4 * k, 3 * k, 0, 7); c.stroke()

    def grille(self, z0):
        """Une herse de fer au fond, levée à moitié."""
        c = self.c; z = self.prof - 0.02
        for i in range(-5, 6):
            x = i * 0.08
            a, b = proj((x, -0.45, z)), proj((x, 0.6, z))
            c.move_to(*a); c.line_to(*b); c.set_source_rgb(0.18, 0.18, 0.2); c.set_line_width(1.2); c.stroke()
            c.move_to(a[0], a[1]); c.line_to(a[0] - 0.6, a[1] + 2.5); c.line_to(a[0] + 0.6, a[1] + 2.5); c.close_path(); c.fill()
        for y in (-0.1, 0.3):
            c.move_to(*proj((-0.42, y, z))); c.line_to(*proj((0.42, y, z))); c.set_line_width(1.0); c.stroke()

    def sarcophage(self, z):
        c = self.c
        b = (0.55, 0.53, 0.50)
        x0, x1, y0, y1, z0, z1 = -0.42, 0.42, -1, -0.45, z - 0.7, z + 0.7
        self.quad([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], self.couleur((0.62, 0.6, 0.56), (0, y1, z)))
        self.quad([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], self.couleur(b, (0, -0.7, z0), -0.05),
                  self.couleur((0.15, 0.14, 0.13), (0, -0.7, z0)), 0.5)
        for s in (-1, 1):
            xs = x0 if s < 0 else x1
            self.quad([(xs, y0, z0), (xs, y1, z0), (xs, y1, z1), (xs, y0, z1)], self.couleur(b, (xs, -0.7, z), -0.15),
                      self.couleur((0.15, 0.14, 0.13), (xs, -0.7, z)), 0.5)
        # gisant stylisé et croix de pierre sur le couvercle
        self.quad([(-0.14, y1 + 0.01, z0 + 0.25), (0.14, y1 + 0.01, z0 + 0.25), (0.14, y1 + 0.01, z1 - 0.2), (-0.14, y1 + 0.01, z1 - 0.2)],
                  self.couleur((0.72, 0.7, 0.66), (0, y1, z)))
        px, py = proj((0, -0.75, z0)); k = F / z0 / 50
        c.set_source_rgb(*self.couleur((0.3, 0.29, 0.27), (0, -0.75, z0)))
        c.rectangle(px - 9 * k, py - 1 * k, 18 * k, 2 * k); c.rectangle(px - 1 * k, py - 5 * k, 2 * k, 10 * k); c.fill()

    def autel(self, z):
        b = (0.5, 0.48, 0.45)
        x0, x1, y1, z0, z1 = -0.5, 0.5, -0.4, z - 0.25, z + 0.25
        self.quad([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], self.couleur((0.62, 0.58, 0.52), (0, y1, z)))
        self.quad([(x0, -1, z0), (x1, -1, z0), (x1, y1, z0), (x0, y1, z0)], self.couleur(b, (0, -0.7, z0)),
                  self.couleur((0.15, 0.14, 0.13), (0, -0.7, z0)), 0.5)
        # nappe rouge
        self.quad([(-0.3, y1 + 0.005, z0), (0.3, y1 + 0.005, z0), (0.3, y1 + 0.005, z1), (-0.3, y1 + 0.005, z1)], self.couleur((0.5, 0.08, 0.08), (0, y1, z)))
        self.quad([(-0.3, -0.62, z0 - 0.003), (0.3, -0.62, z0 - 0.003), (0.3, y1, z0 - 0.003), (-0.3, y1, z0 - 0.003)], self.couleur((0.45, 0.07, 0.07), (0, -0.5, z0)))
        # livre ouvert (le manuscrit) et bougies
        c = self.c
        bx, by = proj((0, y1, z)); k = F / z / 50
        c.set_source_rgb(0.92, 0.85, 0.65)
        c.move_to(bx, by); c.line_to(bx - 9 * k, by - 2 * k); c.line_to(bx - 9 * k, by + 3 * k); c.line_to(bx, by + 4 * k); c.close_path(); c.fill()
        c.move_to(bx, by); c.line_to(bx + 9 * k, by - 2 * k); c.line_to(bx + 9 * k, by + 3 * k); c.line_to(bx, by + 4 * k); c.close_path(); c.fill()
        for xc in (-0.42, 0.42):
            self.bougie(xc, y1, z)

    def bougie(self, x, y, z):
        c = self.c; px, py = proj((x, y, z)); k = F / z / 50
        c.rectangle(px - 1.2 * k, py - 9 * k, 2.4 * k, 9 * k); c.set_source_rgb(0.9, 0.86, 0.72); c.fill()
        for r, a in [(14, 0.08), (7, 0.18)]:
            g = cairo.RadialGradient(px, py - 11 * k, 0, px, py - 11 * k, r * k)
            g.add_color_stop_rgba(0, 1, 0.8, 0.35, a * 3); g.add_color_stop_rgba(1, 1, 0.6, 0.2, 0)
            c.set_source(g); c.arc(px, py - 11 * k, r * k, 0, 7); c.fill()
        c.move_to(px - 1 * k, py - 9 * k); c.curve_to(px - 1.2 * k, py - 11 * k, px, py - 12.5 * k, px, py - 14 * k)
        c.curve_to(px + 0.4 * k, py - 12 * k, px + 1.2 * k, py - 11 * k, px + 1 * k, py - 9 * k); c.close_path()
        c.set_source_rgb(1, 0.85, 0.4); c.fill()

    def vitrail(self):
        z = self.prof; c = self.c
        pts = [(-0.12, 0.05), (-0.12, 0.5), (0, 0.66), (0.12, 0.5), (0.12, 0.05)]
        q = [proj((x, y, z)) for x, y in pts]
        c.move_to(*q[0]); [c.line_to(*v) for v in q[1:]]; c.close_path()
        g = cairo.LinearGradient(q[0][0], q[2][1], q[4][0], q[0][1])
        g.add_color_stop_rgb(0, 0.35, 0.45, 0.75); g.add_color_stop_rgb(0.5, 0.75, 0.3, 0.35); g.add_color_stop_rgb(1, 0.85, 0.7, 0.3)
        c.set_source(g); c.fill_preserve(); c.set_source_rgb(0.1, 0.08, 0.08); c.set_line_width(1.2); c.stroke()
        c.move_to(*proj((0, 0.05, z))); c.line_to(*proj((0, 0.66, z))); c.move_to(*proj((-0.12, 0.3, z))); c.line_to(*proj((0.12, 0.3, z))); c.stroke()
        # rayon de lumière
        a, b = proj((-0.12, 0.6, z)), proj((0.12, 0.6, z))
        c.move_to(*a); c.line_to(*b); c.line_to(*proj((0.5, -1, z - 1.2))); c.line_to(*proj((-0.3, -1, z - 1.2))); c.close_path()
        c.set_source_rgba(0.9, 0.85, 0.7, 0.07); c.fill()

    def cle(self, x, z):
        c = self.c; px, py = proj((x, -0.99, z)); k = F / z / 45
        c.set_source_rgb(0.85, 0.68, 0.25); c.set_line_width(1.1 * k)
        c.arc(px - 3 * k, py, 1.8 * k, 0, 7); c.stroke()
        c.move_to(px - 1.2 * k, py); c.line_to(px + 4 * k, py); c.stroke()
        c.move_to(px + 3 * k, py); c.line_to(px + 3 * k, py + 1.5 * k); c.move_to(px + 1.8 * k, py); c.line_to(px + 1.8 * k, py + 1.2 * k); c.stroke()
        g = cairo.RadialGradient(px, py, 0, px, py, 8 * k); g.add_color_stop_rgba(0, 1, 0.9, 0.5, 0.25); g.add_color_stop_rgba(1, 1, 0.9, 0.5, 0)
        c.set_source(g); c.arc(px, py, 8 * k, 0, 7); c.fill()

    def paille(self, x, z):
        c = self.c
        for i in range(60):
            px, py = proj((x + self.r.uniform(-0.3, 0.3), -0.99, z + self.r.uniform(-0.25, 0.25)))
            a = self.r.uniform(0, math.pi); k = F / z / 70
            c.move_to(px, py); c.line_to(px + 6 * k * math.cos(a), py + 2 * k * math.sin(a))
            c.set_source_rgb(*self.couleur((0.7, 0.58, 0.3), (x, -1, z), self.r.uniform(-0.2, 0.1))); c.set_line_width(0.5); c.stroke()

    def escalier_arriere(self):
        """Des marches qui montent vers le spectateur, en bas de l'image (on vient de les descendre)."""
        for i in range(3):
            y = -1 + 0.0
            z0 = 1.0 + i * 0.001
        # bord de la dernière marche au premier plan
        self.quad([(-1, -0.94, 1.02), (1, -0.94, 1.02), (1, -0.94, 1.25), (-1, -0.94, 1.25)], self.couleur((0.5, 0.49, 0.46), (0, -0.94, 1.1)))
        self.quad([(-1, -1, 1.25), (1, -1, 1.25), (1, -0.94, 1.25), (-1, -0.94, 1.25)], self.couleur((0.3, 0.29, 0.27), (0, -0.97, 1.25)))

    def vignettage(self):
        c = self.c
        g = cairo.RadialGradient(CX, CY, 40, CX, CY, 210)
        g.add_color_stop_rgba(0, 0, 0, 0, 0); g.add_color_stop_rgba(1, 0, 0, 0, 0.55)
        c.set_source(g); c.rectangle(0, 0, L, H); c.fill()

    def enregistrer(self, nom):
        """Réduction, puis le grain de la pierre : un bruit par pixel, plus fort dans les
        zones moyennes, comme les tramages du pixel art."""
        import numpy as np
        self.surf.write_to_png(nom + ".4x.png")
        im = Image.open(nom + ".4x.png").convert("RGB").resize((L, H), Image.LANCZOS)
        os.remove(nom + ".4x.png")
        a = np.asarray(im).astype(np.float32)
        g = np.random.default_rng(self.r.randint(0, 1 << 30))
        lum = a.mean(axis=2, keepdims=True) / 255.0
        bruit = g.normal(0, 1, (H, L, 1)).astype(np.float32)
        a = a * (1 + bruit * 0.11 * (0.4 + lum))
        Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(nom)


def salle(n, sortie, ouverte=False):
    if n == 1:   # Bas de l'escalier : N
        s = Scene(3.2, [(-0.9, 0.2, 2.0, 0.9)], seed=11)
        s.plafond(); s.sol(); s.mur_fond(); s.arche_fond(0.42, 0.35)
        s.mur_lateral(-1); s.mur_lateral(1); s.torche(-1, 2.0); s.escalier_arriere(); s.toiles()
    elif n == 2:  # Couloir des torches : N, E, S
        s = Scene(4.6, [(-0.9, 0.2, 1.8, 0.8), (0.9, 0.2, 3.2, 0.8)], seed=22)
        s.plafond(); s.sol(); s.mur_fond(); s.arche_fond(0.42, 0.35)
        s.mur_lateral(-1); s.mur_lateral(1, trous=[(2.1, 2.7, 0.35)])
        s.torche(-1, 1.8); s.torche(1, 3.2)
    elif n == 3:  # Ossuaire : E, S
        s = Scene(3.4, [(0.0, 0.6, 2.2, 0.55)], teinte=(0.9, 0.85, 0.7), seed=33)
        s.plafond(poutres=False); s.sol((0.38, 0.38, 0.36)); s.mur_fond()
        s.mur_lateral(-1, mousse=0.1); s.mur_lateral(1, trous=[(2.3, 2.9, 0.35)], mousse=0.1)
        s.niches_cranes(-1, [1.45, 2.05, 2.65]); s.niches_cranes(1, [1.55])
        z = s.prof
        for xn in (-0.55, 0.0, 0.55):     # niches au fond
            s.quad([(xn - 0.16, -0.1, z), (xn - 0.16, 0.32, z), (xn + 0.16, 0.32, z), (xn + 0.16, -0.1, z)], (0.03, 0.025, 0.03))
            sx, sy = proj((xn, 0.08, z)); k = F / z / 55
            for d in (-0.07, 0.07):
                sx2, _ = proj((xn + d, 0.08, z)); s.crane(sx2, sy, k, min(1.0, s.eclat((xn, 0.1, z))))
        s.os_au_sol(-0.4, 2.0); s.os_au_sol(0.45, 2.6, 5); s.toiles()
    elif n == 4:  # Cachot : N, O (la clé)
        s = Scene(3.0, [(0.9, 0.2, 1.9, 0.75)], teinte=(0.95, 0.8, 0.6), seed=44)
        s.plafond(); s.sol((0.36, 0.35, 0.32)); s.mur_fond(); s.arche_fond(0.42, 0.35)
        s.grille(s.prof)
        s.mur_lateral(-1, trous=[(1.7, 2.3, 0.35)]); s.mur_lateral(1)
        s.chaines(1, 2.5); s.torche(1, 1.9); s.paille(-0.35, 2.4)
    elif n == 5:  # Salle du sarcophage : O, S, E (porte fermée à l'est ? non : au fond)
        s = Scene(3.6, [(-0.9, 0.2, 1.7, 0.7), (0.9, 0.2, 1.7, 0.7)], seed=55)
        s.plafond(); s.sol(); s.mur_fond(); s.arche_fond(0.42, 0.35, porte=None if ouverte else "fermee")
        s.mur_lateral(-1, trous=[(2.3, 2.9, 0.35)]); s.mur_lateral(1)
        s.torche(-1, 1.7); s.torche(1, 1.7); s.sarcophage(2.6)
    elif n == 6:  # Chapelle : S (retour)
        s = Scene(3.2, [(0.0, 0.0, 2.6, 0.5)], teinte=(1.0, 0.85, 0.65), seed=66)
        s.plafond(); s.sol((0.45, 0.43, 0.40)); s.mur_fond(base=(0.5, 0.48, 0.45)); s.vitrail()
        s.mur_lateral(-1); s.mur_lateral(1); s.autel(2.7); s.toiles()
    s.vignettage()
    s.enregistrer(sortie)

if __name__ == "__main__":
    dos = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(dos, exist_ok=True)
    for n in range(1, 7):
        salle(n, os.path.join(dos, f"salle{n}.png"))
    salle(5, os.path.join(dos, "salle5o.png"), ouverte=True)    # la porte, une fois ouverte
    print("6 salles (et la porte ouverte) dessinées dans", dos)
