#!/usr/bin/env python3
"""FanouAGA - fa_ham8.py : une image PNG en HAM8 (fichier FAIM 8 plans, 64 couleurs de base).
(c) 2026 ALONSO Stéphane [Fanou] - licence MIT.

HAM8 (AGA) : chaque pixel a 8 bits ; les 2 du bas (plans 1 et 2) disent quoi faire, les
6 du haut sont la donnée : 00 = couleur de base n (0..63) ; 10 = rouge, 11 = vert,
01 = bleu : la composante prend la donnée, les autres viennent du pixel de gauche.
ATTENTION (0.16.2) : FS-UAE lit bien le contrôle dans les plans 1-2, mais l'émulateur de
la THEA1200 non (image « psychédélique »). Pour une image qui doit marcher partout,
utiliser --indexe : 256 couleurs (8 plans, sans HAM), tramées ; fa_ham8 l'affiche aussi.

Codage : 64 couleurs de base (médiane), puis, pixel par pixel, le meilleur des 67 choix
(64 couleurs, ou changer une des trois composantes), avec une erreur pondérée (l'oeil voit
mieux le vert) et une petite diffusion d'erreur vers la droite et le bas.

  python3 tools/fa_ham8.py titre.png -o data/titre.fai --apercu titre_ham8.png
"""
import argparse, struct
import numpy as np
from PIL import Image

POIDS = np.array([3.0, 4.0, 2.0])


def coder(rgb, bas=True):   # bas=False : contrôle dans les plans 7-8 (essai)
    h, w, _ = rgb.shape
    q = Image.fromarray(rgb).quantize(colors=63, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    p = q.getpalette()[:63 * 3]
    pal = [(0, 0, 0)] + [tuple(p[i * 3:i * 3 + 3]) for i in range(len(p) // 3)]
    pal += [pal[-1]] * (64 - len(pal))
    P = np.array(pal, dtype=float)
    cible = rgb.astype(float)
    pix = np.zeros((h, w), dtype=np.uint8)
    rendu = np.zeros((h, w, 3), dtype=np.uint8)
    err_bas = np.zeros((w, 3))
    for y in range(h):
        prec = P[0].copy()
        err = np.zeros(3)
        err_ligne = err_bas.copy()
        err_bas[:] = 0
        for x in range(w):
            t = np.clip(cible[y, x] + err * 0.4 + err_ligne[x] * 0.3, 0, 255)
            d = ((P - t) ** 2 * POIDS).sum(axis=1)
            k = int(d.argmin()); meilleur = d[k]; v = (k << 2) if bas else k; c = P[k]
            t6 = (t.astype(int) >> 2)
            for comp, ctrl in ((0, 2), (1, 3), (2, 1)):
                n = prec.copy()
                n[comp] = (t6[comp] << 2) | (int(prec[comp]) & 3)
                e = ((n - t) ** 2 * POIDS).sum()
                if e < meilleur:
                    meilleur, c = e, n
                    v = ((int(t6[comp]) << 2) | ctrl) if bas else (int(t6[comp]) | (ctrl << 6))
            pix[y, x] = v
            prec = np.array(c, dtype=float)
            rendu[y, x] = prec
            e3 = t - prec
            err = e3
            err_bas[x] += e3
    return pix, pal, rendu


def indexer(rgb):
    """256 couleurs (8 plans, sans HAM), tramage Floyd-Steinberg : marche sur toutes les machines."""
    im = Image.fromarray(np.asarray(rgb, dtype=np.uint8), "RGB")
    q = im.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:256 * 3]
    pal += [0] * (256 * 3 - len(pal))
    pal = [tuple(pal[i * 3:i * 3 + 3]) for i in range(256)]
    pix = np.array(q, dtype=np.uint8)
    rendu = np.array(q.convert("RGB"))
    return pix, pal, rendu


def ecrire_faim(chemin, pix, pal):
    h, w = pix.shape
    rb = ((w + 63) // 64) * 8                  # lignes multiples de 8 octets (lecture 64 bits)
    with open(chemin, "wb") as f:
        f.write(b"FAIM" + struct.pack(">HHHHH", 1, w, h, 8, len(pal)))
        for c in pal:
            f.write(bytes(c))
        while f.tell() % 8:
            f.write(b"\0")
        for y in range(h):
            for p in range(8):
                bits = ((pix[y] >> p) & 1).astype(np.uint8)
                ligne = np.packbits(bits).tobytes()
                f.write(ligne + bytes(rb - len(ligne)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("-o", required=True)
    ap.add_argument("--apercu")
    ap.add_argument("--indexe", action="store_true", help="256 couleurs sans HAM (marche partout)")
    a = ap.parse_args()
    rgb = np.array(Image.open(a.image).convert("RGB"))
    pix, pal, rendu = indexer(rgb) if a.indexe else coder(rgb)
    ecrire_faim(a.o, pix, pal)
    if a.apercu:
        Image.fromarray(rendu).resize((rgb.shape[1] * 2, rgb.shape[0] * 2), Image.NEAREST).save(a.apercu)
    print(f"{a.o} : HAM8 {rgb.shape[1]} x {rgb.shape[0]}, {len(set(map(tuple, rendu.reshape(-1, 3))))} couleurs différentes")


if __name__ == "__main__":
    main()
