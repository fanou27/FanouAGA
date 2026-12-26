/*
 * FanouAGA - fa_mini.h : petits objets dessinés au processeur (tirs, bonus, éclats).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Pour un shoot'em up, des dizaines de petits objets de quelques pixels bougent à chaque
 * image. Pour quelques pixels, lancer le blitter et l'attendre ne vaut pas le coup :
 * le processeur les dessine lui-même. Chaque image est préparée au chargement dans ses 8 décalages (x & 7), avec son
 * masque : la dessiner revient à quelques octets lus et écrits par ligne et par plan.
 *
 * Écran en plans entrelacés de 4 plans (le PF1 de fa_dpf, par exemple). À chaque image :
 *   fa_mini_begin(fa_dpf_back(), fa_dpf_buffer());   efface ce que CE tampon montrait
 *   ... fa_mini_draw(image, x, y) pour chaque objet ...
 * Le dessin se fait par OU, seulement sur les plans dont l'image se sert, et
 * l'effacement remet ces plans à 0 sous le masque : tout ce qui est dessiné dans le
 * tampon doit donc être redessiné à chaque image (c'est le cas des objets d'un jeu).
 * Pour aller vite, donnez à une image des couleurs qui partagent peu de plans (par
 * exemple 2, 4 et 6 : seulement les plans 1 et 2).
 * Un objet qui sortirait de la zone fa_mini_clip n'est pas dessiné du tout.
 */
#ifndef FA_MINI_H
#define FA_MINI_H

#include <exec/types.h>
#include "fa_screen.h"

#define FA_MINI_MAX 192           /* objets dessinés par tampon et par image */

typedef struct {
    UWORD  w, h;                  /* en pixels (largeur jusqu'à 64)                    */
    WORD   ax, ay;                /* ancre : le point posé en (x, y)                   */
    UWORD  octets;                /* octets d'une ligne d'un plan, décalage compris     */
    UWORD  pas;                   /* octets d'une ligne préparée : 5 x octets          */
    UBYTE  plans;                 /* plans dont l'image se sert (bit 0 = plan 0)       */
    UBYTE *data;                  /* 8 décalages x (masque + 4 plans) x h x octets     */
    UBYTE *decal[8];              /* début des données de chaque décalage              */
} fa_mini;

typedef struct {
    UWORD    count;
    fa_mini *images;
} fa_miniset;

/* Prépare une image : pix = w x h index de couleur (0 = transparent, 1 à 15). */
fa_mini    *fa_mini_new(const UBYTE *pix, UWORD w, UWORD h, WORD ax, WORD ay);
/* Fichier FAMI : 'FAMI', version 1, nombre ; puis par image w, h, ax, ay (mots)
   et w x h octets (index). En n'importe quelle mémoire. Avant fa_init(). */
fa_miniset *fa_miniset_load(const char *nom);
/* Zone où les objets ont le droit d'être (coordonnées du bitmap), x1 et y1 exclus. */
void fa_mini_clip(WORD x0, WORD y0, WORD x1, WORD y1);
/* Efface les objets dessinés dans ce tampon à son image précédente et le prend pour
   les fa_mini_draw qui suivent. tampon = 0 ou 1. */
void fa_mini_begin(fa_bitmap *bm, UWORD tampon);
/* Dessine (par-dessus, découpe au masque). Rend 0 si l'objet est hors zone ou la liste pleine. */
int  fa_mini_draw(const fa_mini *m, WORD x, WORD y);
/* Oublie ce qui a été dessiné (après avoir effacé l'écran). */
void fa_mini_forget(void);

/* Toute une liste d'objets d'un coup (en assembleur : bien plus rapide sans mémoire fast),
   même travail que fa_mini_draw pour chacun. (0.15) */
typedef struct { const fa_mini *m; WORD x, y; } fa_minobj;
void fa_mini_draw_list(const fa_minobj *objets, UWORD n);

#endif
