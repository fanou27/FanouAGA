/*
 * FanouAGA - fa_map.h : les décors en tuiles (fichier FAMP, fait par l'éditeur de décors
 * d'AmigaStudio), et les jeux d'images de sprites matériels (fichier FASP).
 * (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT, voir LICENSE.
 *
 *   fa_map *m = fa_map_load("niveau1.fam");       avant fa_init() (les tuiles vont en chip)
 *   fa_map_draw(fa_screen_back(), m, 0, 0);       la carte vue depuis la tuile (0, 0)
 *   if (fa_map_flags(m, x, y) & FA_TUILE_SOLIDE)  le pixel (x, y) de la carte est dans un mur
 *
 * Format FAMP (gros-boutiste) : 'FAMP', version 1, largeur et hauteur d'une tuile (pixels,
 * largeur multiple de 16), plans, nombre de tuiles, largeur et hauteur de la carte (en
 * tuiles), nombre de couleurs, la palette (3 octets par couleur), un octet de drapeaux par
 * tuile, puis la carte (un mot par case, ligne par ligne), des zéros jusqu'à un multiple de
 * 8, puis les tuiles l'une après l'autre en plans entrelacés.
 */
#ifndef FA_MAP_H
#define FA_MAP_H

#include <exec/types.h>
#include "fa_screen.h"
#include "fa_sprite.h"

#define FA_TUILE_SOLIDE  0x01    /* on ne traverse pas            */
#define FA_TUILE_DANGER  0x02    /* elle fait mal                 */
#define FA_TUILE_ECHELLE 0x04    /* on y grimpe                   */
#define FA_TUILE_PLATE   0x08    /* on s'y pose par le dessus     */

typedef struct {
    UWORD  tw, th, depth, count;     /* une tuile : largeur, hauteur ; plans ; nombre de tuiles */
    UWORD  w, h;                     /* la carte, en tuiles                                      */
    UWORD  ncolors;
    ULONG  rgb[256];                 /* palette 0x00RRGGBB                                       */
    UBYTE *flags;                    /* count octets                                             */
    UWORD *map;                      /* w * h numéros de tuile (modifiable : fa_map_set)         */
    UBYTE *tiles;                    /* count tuiles en plans entrelacés, mémoire chip            */
} fa_map;

fa_map *fa_map_load(const char *nom);                          /* avant fa_init() */
/* Dessine la carte dans bm, la tuile (tx, ty) dans le coin haut-gauche (au blitter). */
void  fa_map_draw(fa_bitmap *bm, const fa_map *m, WORD tx, WORD ty);
/* Une tuile en (x, y) de l'écran, x multiple de 16. */
void  fa_map_tile(fa_bitmap *bm, const fa_map *m, UWORD n, WORD x, WORD y);
UWORD fa_map_get(const fa_map *m, WORD tx, WORD ty);           /* 0 hors de la carte */
void  fa_map_set(fa_map *m, WORD tx, WORD ty, UWORD n);   /* change la tuile de la case (tx, ty) (par exemple une brique cassée) */
/* Les drapeaux de la tuile sous le pixel (x, y) de la carte (0 hors de la carte). */
UBYTE fa_map_flags(const fa_map *m, WORD x, WORD y);

/* Sprites matériels animés (FASP) : 'FASP', version 1, nombre d'images, largeur (64 au
   plus), hauteur, ancre x, ancre y, vitesse (trames par image), puis les images en octets
   (couleur 0 à 15 de la banque, 0 = transparent), l'une après l'autre. */
typedef struct {
    UWORD count, width, height;
    WORD  ax, ay;
    UWORD speed;
    UBYTE *pixels;
    UWORD **pretes;      /* les images déjà mises au format de la paire (fa_sprset_show) */
    UWORD derniere;      /* la dernière image montrée (0xFFFF : aucune)                  */
} fa_sprset;

fa_sprset *fa_sprset_load(const char *nom);   /* charge un fichier FASP (avant fa_init) ; NULL si erreur */
#define fa_sprset_frame(s, i) ((s)->pixels + (ULONG)(i) * (s)->width * (s)->height)   /* les pixels de l'image i d'un jeu d'images FASP */
/* Avant fa_init() : prépare toutes les images au format de la paire p (fa_pair_save), pour
   que fa_sprset_show ne soit plus qu'une copie. 0 si la mémoire manque (show dessine alors). */
int  fa_sprset_prepare(fa_sprpair *p, fa_sprset *s);
/* Met l'image i dans la paire p (fa_pair_alloc avec au moins s->height lignes), si elle change. */
void fa_sprset_show(fa_sprpair *p, fa_sprset *s, UWORD i);

#endif
