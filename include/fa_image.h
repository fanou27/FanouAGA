/*
 * FanouAGA - fa_image.h : images au format FAIM, produites par tools/fa_conv.py.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Format FAIM (gros-boutiste) :
 *   'FAIM', version (2 octets, = 1), largeur, hauteur, plans, nombre de couleurs,
 *   la palette (3 octets R, V, B par couleur), des zéros jusqu'à un multiple de 8,
 *   puis les plans de bits ENTRELACÉS (ligne par ligne, plan par plan),
 *   rowbytes = largeur arrondie au multiple de 16 pixels, divisée par 8.
 */
#ifndef FA_IMAGE_H
#define FA_IMAGE_H

#include <exec/types.h>
#include "fa_screen.h"

typedef struct {
    fa_bitmap bm;        /* les plans de bits */
    UWORD     ncolors;
    ULONG     rgb[256];  /* palette 0x00RRGGBB */
} fa_image;

fa_image *fa_image_load(const char *nom, int memoire);   /* avant fa_init() */
/* Copie l'image dans un écran, coin haut-gauche en (x, y) ; x multiple de 8. */
void      fa_image_draw(fa_bitmap *dest, const fa_image *img, UWORD x, UWORD y);

#endif
