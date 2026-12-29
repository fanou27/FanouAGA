/*
 * FanouAGA - fa_palette.h : palette 24 bits de l'AGA et fondus.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Les couleurs se donnent en 0x00RRGGBB (8 bits par composante, 16,8 millions de
 * teintes). La palette est écrite par le copper en haut de chaque trame : la
 * changer ne coûte qu'une mise à jour de la liste, on peut donc la changer à
 * chaque trame (fondus, cycles de couleurs).
 */
#ifndef FA_PALETTE_H
#define FA_PALETTE_H

#include <exec/types.h>

#define FA_RGB(r, v, b) ((((ULONG)(r) & 255) << 16) | (((ULONG)(v) & 255) << 8) | ((ULONG)(b) & 255))   /* une couleur 0x00RRGGBB à partir de trois composantes de 0 à 255 */

void  fa_pal_set(const ULONG *rgb, UWORD nombre);   /* palette du jeu, affichée telle quelle */
void  fa_pal_color(UWORD index, ULONG rgb);         /* une seule couleur                     */
ULONG fa_pal_get(UWORD index);   /* la couleur 0x00RRGGBB de la palette du jeu */
void  fa_pal_level(UWORD niveau);                   /* 0 = noir, 256 = palette normale       */
void  fa_pal_fade_in(UWORD trames);                 /* du noir à la palette (bloquant)       */
void  fa_pal_fade_out(UWORD trames);                /* de la palette au noir (bloquant)      */
void  fa_pal_rotate(UWORD premier, UWORD dernier);  /* décale ces couleurs d'un cran (cycle) */

#endif
