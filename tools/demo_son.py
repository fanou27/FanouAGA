#!/usr/bin/env python3
"""demo_son - les données de l'exemple 04 : un petit module (data/demo.mod) et trois bruitages
(data/demo.fsb), entièrement calculés. (c) 2026 ALONSO Stéphane [Fanou] - licence MIT."""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fa_mod import Module, Sample, TAUX_C2, note  # noqa: E402
from fa_sons import ecrire_banque  # noqa: E402

T = TAUX_C2


def onde(f, n, forme):
    out = []
    for t in range(n):
        ph = (f * t / T) % 1.0
        out.append(math.sin(2 * math.pi * ph) if forme == "sin" else (1.0 if ph < 0.5 else -1.0))
    return out


m = Module("FanouAGA demo")
# sample bouclé d'un nombre entier de périodes : 8287 / 129.5 = 64 octets = une période de « C-2 »
per = 64
lead = m.sample(Sample("lead", onde(T / per, per * 4, "sin"), volume=48, loop_start=0, loop_len=per * 4))
basse = m.sample(Sample("basse", onde(T / per, per * 4, "car"), volume=40, loop_start=0, loop_len=per * 4))
r = random.Random(1)
bruit = [(r.random() * 2 - 1) * math.exp(-t / 300) for t in range(1600)]
hh = m.sample(Sample("charleston", bruit, volume=40))

p = m.pattern()
accords = [("C-2", "E-2", "G-2"), ("A-1", "C-2", "E-2"), ("F-1", "A-1", "C-2"), ("G-1", "B-1", "D-2")]
for mesure, acc in enumerate(accords):
    for k in range(16):
        ligne = mesure * 16 + k
        if k % 2 == 0:                                   # arpège de l'accord, une octave au-dessus
            n = acc[(k // 2) % 3]
            p.set(ligne, 0, note(n[:2] + str(int(n[2]) + 1)), lead)
        if k % 4 == 0:                                   # la fondamentale à la basse
            p.set(ligne, 1, note(acc[0]), basse)
        if k % 2 == 1:                                   # charleston sur les contretemps
            p.set(ligne, 2, note("C-3"), hh, 0xC, 24 if k % 4 == 1 else 14)
m.order = [0]
os.makedirs("data", exist_ok=True)
print("data/demo.mod :", m.write("data/demo.mod"), "octets")

bip = [math.sin(2 * math.pi * 880 * t / 11025) * (1 - t / 2200) for t in range(2200)]
boum = [math.sin(2 * math.pi * (60 + 120 * math.exp(-t / 400)) * t / 8287) * math.exp(-t / 2500) for t in range(6000)]
laser = [math.sin(2 * math.pi * (2000 - t * 0.5) * t / 11025) * math.exp(-t / 1500) for t in range(3300)]
print("data/demo.fsb :", ecrire_banque("data/demo.fsb", [(bip, 11025, 48), (boum, 8287, 64), (laser, 11025, 48)]), "octets")
