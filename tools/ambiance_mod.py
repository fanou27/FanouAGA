#!/usr/bin/env python3
"""ambiance_mod - transforme un extrait sonore (mp3, wav, ogg...) en petit module .mod qui
le joue en boucle sans fin, pour fa_mod_load() / fa_mod_play() de FanouAGA.
(c) 2026 ALONSO Stéphane [Fanou] - licence MIT.

    python3 tools/ambiance_mod.py entree.mp3 sortie.mod [--debut 45] [--duree 24] [--periode 640]

Le module contient deux échantillons (gauche et droite, voies 0 et 1 de Paula) joués une
fois au début du morceau et laissés en boucle : la position 1 est un motif vide qui saute
sur lui-même (effet B01), la note n'est donc jamais relancée. Les dernières secondes sont
fondues avec celles qui précèdent le début de l'extrait : la jonction de la boucle ne
s'entend pas. ProTracker limite un échantillon à 128 Ko : à la période 640 (5 542 Hz),
cela fait 23,6 s. Il faut ffmpeg pour lire le fichier d'entrée.
"""
import argparse, struct, subprocess, sys
import numpy as np

PAL = 3546895

def lire(nom, debut, duree, taux, fondu):
    d = max(0.0, debut - fondu)
    brut = subprocess.run(["ffmpeg", "-v", "error", "-ss", str(d), "-t", str(duree + (debut - d)),
                           "-i", nom, "-ac", "2", "-ar", str(taux), "-f", "s16le", "-"],
                          capture_output=True, check=True).stdout
    a = np.frombuffer(brut, np.int16).reshape(-1, 2).astype(np.float64)
    pre = int(round((debut - d) * taux))
    return a[:pre], a[pre:]

def boucler(avant, seg, nf):
    """Fond les nf derniers échantillons de seg avec les nf qui précèdent son début."""
    nf = min(nf, len(avant), len(seg) // 4)
    if nf > 0:
        t = np.linspace(0.0, 1.0, nf)[:, None]
        seg = seg.copy()
        seg[-nf:] = seg[-nf:] * (1 - t) + avant[-nf:] * t
    return seg

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("entree"); ap.add_argument("sortie")
    ap.add_argument("--debut", type=float, default=45.0, help="début de l'extrait, en secondes")
    ap.add_argument("--duree", type=float, default=24.0)
    ap.add_argument("--periode", type=int, default=640, help="période Paula (640 = 5 542 Hz)")
    ap.add_argument("--fondu", type=float, default=1.5, help="secondes de fondu à la jonction")
    a = ap.parse_args()
    taux = PAL // a.periode
    duree = min(a.duree, 131070 / taux)                 # 128 Ko au plus par échantillon
    avant, seg = lire(a.entree, a.debut, duree, taux, a.fondu)
    seg = boucler(avant, seg, int(a.fondu * taux))
    seg = seg[: (len(seg) // 2) * 2]                     # longueur paire (en mots)
    crete = np.abs(seg).max() or 1
    ech = np.clip(np.round(seg / crete * 120), -128, 127).astype(np.int8)
    n = len(ech)
    gauche, droite = ech[:, 0].tobytes(), ech[:, 1].tobytes()

    titre = b"La Crypte - ambiance".ljust(20, b"\0")
    entetes = b""
    for i in range(31):
        if i < 2:
            nom = (b"ambiance gauche" if i == 0 else b"ambiance droite").ljust(22, b"\0")
            entetes += nom + struct.pack(">HBBHH", n // 2, 0, 64, 0, n // 2)
        else:
            entetes += b"\0" * 22 + struct.pack(">HBBHH", 0, 0, 0, 0, 1)
    ordre = bytes([0, 1] + [0] * 126)
    def case(echantillon=0, periode=0, effet=0, param=0):
        return struct.pack(">BBBB", (echantillon & 0xF0) | (periode >> 8), periode & 0xFF,
                           ((echantillon & 0x0F) << 4) | effet, param)
    vide = case()
    m0 = bytearray()
    for ligne in range(64):
        for voie in range(4):
            if ligne == 0 and voie == 0: m0 += case(1, a.periode)      # voie 0 : à gauche
            elif ligne == 0 and voie == 1: m0 += case(2, a.periode)    # voie 1 : à droite
            else: m0 += vide
    m1 = bytearray()
    for ligne in range(64):
        for voie in range(4):
            m1 += case(0, 0, 0xB, 1) if (ligne == 63 and voie == 0) else vide
    with open(a.sortie, "wb") as f:
        f.write(titre + entetes + bytes([2, 127]) + ordre + b"M.K." + m0 + m1 + gauche + droite)
    print(f"{a.sortie} : {n / taux:.1f} s en boucle, {taux} Hz stéréo, {n * 2 // 1024} Ko d'échantillons")

if __name__ == "__main__":
    main()
