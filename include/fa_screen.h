/*
 * FanouAGA - fa_screen.h : l'écran AGA, double tampon.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Un écran basse résolution PAL (320 x 256 en général), de 1 à 8 plans de bits
 * (2 à 256 couleurs), en plans ENTRELACÉS : les plans d'une même ligne se suivent
 * en mémoire, ce qui permet au blitter de dessiner un objet en un seul passage.
 * La lecture vidéo se fait en 64 bits (FMODE = 3), ce qui laisse le bus libre au
 * processeur et au blitter. Deux tampons : on dessine dans celui de derrière, puis
 * fa_screen_swap() le montre à la trame suivante, sans scintillement.
 *
 *   fa_screen_open(320, 256, 8);     avant fa_init() : réserve la mémoire chip
 *   fa_init(FA_NEED_AGA);
 *   fa_screen_show();                après fa_init() : l'écran apparaît
 *   ... dessiner dans fa_screen_back(), puis fa_screen_swap() ...
 */
#ifndef FA_SCREEN_H
#define FA_SCREEN_H

#include <exec/types.h>

/* Une image en plans entrelacés : la ligne y du plan p commence à
   planes + y * modulo + p * rowbytes. */
typedef struct {
    UBYTE *planes;
    UWORD  width, height, depth;
    UWORD  rowbytes;      /* octets d'une ligne d'UN plan (multiple de 8)  */
    UWORD  modulo;        /* octets d'une ligne de TOUS les plans          */
} fa_bitmap;

int        fa_screen_open(UWORD largeur, UWORD hauteur, UWORD plans);
void       fa_screen_show(void);
void       fa_screen_swap(void);       /* montre le tampon de derrière, attend la trame */
fa_bitmap *fa_screen_back(void);       /* celui où l'on dessine        */
fa_bitmap *fa_screen_front(void);      /* celui qui est affiché        */
/* Un bitmap de plus, de la taille et du format de l'écran (en chip), par exemple
   le fond d'une salle d'où l'on efface les objets. Après fa_screen_open(). */
fa_bitmap *fa_bitmap_alloc(void);

/* Dessin au processeur (lent mais simple ; le blitter viendra à l'étape 2). */
void fa_bm_clear(fa_bitmap *bm);
void fa_bm_plot(fa_bitmap *bm, UWORD x, UWORD y, UBYTE couleur);   /* un point de couleur en (x, y), au processeur */
void fa_bm_hline(fa_bitmap *bm, UWORD y, UBYTE couleur);           /* ligne entière */
void fa_bm_copy(fa_bitmap *dest, const fa_bitmap *src);            /* même taille */

#endif
