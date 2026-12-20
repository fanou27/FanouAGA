/*
 * FanouAGA - fa_image.c : images FAIM (produites par tools/fa_conv.py).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include <stdio.h>
#include <string.h>
#include "fanouaga.h"

static UWORD mot(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

fa_image *fa_image_load(const char *nom, int memoire)
{
    ULONG taille, entete;
    UBYTE *f = (UBYTE *)fa_load(nom, memoire, &taille);
    fa_image *img;
    UWORD i;
    if (!f) return NULL;
    if (taille < 14 || memcmp(f, "FAIM", 4) != 0 || mot(f + 4) != 1) {
        printf("FanouAGA : %s n'est pas une image FAIM version 1\n", nom);
        return NULL;
    }
    img = (fa_image *)fa_alloc(sizeof(fa_image));
    if (!img) return NULL;
    img->bm.width = mot(f + 6);
    img->bm.height = mot(f + 8);
    img->bm.depth = mot(f + 10);
    img->ncolors = mot(f + 12);
    if (img->ncolors > 256 || img->bm.depth < 1 || img->bm.depth > 8) {
        printf("FanouAGA : %s : en-tete incorrect\n", nom);
        return NULL;
    }
    for (i = 0; i < img->ncolors; i++) {
        const UBYTE *c = f + 14 + i * 3;
        img->rgb[i] = ((ULONG)c[0] << 16) | ((ULONG)c[1] << 8) | c[2];
    }
    entete = (14 + (ULONG)img->ncolors * 3 + 7) & ~7UL;
    img->bm.rowbytes = (UWORD)(((img->bm.width + 15) / 16) * 2);
    img->bm.modulo = (UWORD)(img->bm.rowbytes * img->bm.depth);
    if (entete + (ULONG)img->bm.modulo * img->bm.height > taille) {
        printf("FanouAGA : %s : fichier tronque\n", nom);
        return NULL;
    }
    img->bm.planes = f + entete;
    return img;
}

void fa_image_draw(fa_bitmap *dest, const fa_image *img, UWORD x, UWORD y)
{
    UWORD ligne, p, octets, xo = (UWORD)(x >> 3);
    const fa_bitmap *s = &img->bm;
    if (xo >= dest->rowbytes) return;
    octets = s->rowbytes;
    if (xo + octets > dest->rowbytes) octets = (UWORD)(dest->rowbytes - xo);
    for (ligne = 0; ligne < s->height && y + ligne < dest->height; ligne++) {
        UBYTE *d = dest->planes + (ULONG)(y + ligne) * dest->modulo + xo;
        const UBYTE *o = s->planes + (ULONG)ligne * s->modulo;
        for (p = 0; p < dest->depth; p++, d += dest->rowbytes) {
            if (p < s->depth) memcpy(d, o + p * s->rowbytes, octets);
            else memset(d, 0, octets);
        }
    }
}
