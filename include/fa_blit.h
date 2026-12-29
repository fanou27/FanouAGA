/*
 * FanouAGA - fa_blit.h : le blitter. Copies de rectangles et objets animés (BOB).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Toutes les images sont en plans ENTRELACÉS : une seule opération du blitter
 * traite les 8 plans d'un coup (hauteur de l'opération = hauteur x plans).
 * Les données dessinées par le blitter doivent être en mémoire CHIP.
 *
 * Un BOB (Blitter OBject) se dessine par « découpe à l'emporte-pièce » (cookie-cut) :
 *   écran = (masque ET image) OU (NON masque ET fond)      minterm $CA
 * Le masque vaut 1 là où l'objet est opaque. Le blitter décale l'image de 0 à
 * 15 pixels au vol : on peut placer un BOB à n'importe quelle abscisse.
 */
#ifndef FA_BLIT_H
#define FA_BLIT_H

#include <exec/types.h>
#include "fa_screen.h"

/* Une image de BOB : plans entrelacés + masque entrelacé (répété pour chaque plan). */
typedef struct {
    UWORD  width, height;     /* en pixels                                        */
    UWORD  words;             /* largeur en mots de 16 pixels                     */
    WORD   ax, ay;            /* ancre : le point posé (les pieds d'un personnage) */
    UBYTE *data;              /* words*2 octets x height x plans                  */
    UBYTE *mask;              /* même taille                                      */
} fa_bob;

/* Un jeu d'images de BOB (fichier FABO, produit par un outil PC). */
typedef struct {
    UWORD   count, depth;
    fa_bob *frames;
} fa_bobset;

/* Un rectangle d'écran aligné sur les mots, pour effacer un BOB. */
typedef struct {
    WORD  x, y;               /* x multiple de 16 */
    UWORD words, height;      /* 0 = rien à effacer */
} fa_rect;

void fa_blit_wait(void);   /* attend la fin du travail du blitter (et des BOBs en file) avant d'écrire au processeur */
/* Efface un bitmap entier (couleur 0). */
void fa_blit_clear(fa_bitmap *bm);
/* Copie le rectangle r de src vers dest (mêmes dimensions de bitmap). */
void fa_blit_copy_rect(fa_bitmap *dest, const fa_bitmap *src, const fa_rect *r);
/* Copie un bitmap entier (même taille). */
void fa_blit_copy(fa_bitmap *dest, const fa_bitmap *src);
/* Dessine un BOB, ancre en (x, y). Rend dans *zone le rectangle touché (pour l'effacer
   plus tard), ou une zone vide si le BOB est hors de l'écran. zone peut être NULL. */
void fa_bob_draw(fa_bitmap *dest, const fa_bob *bob, WORD x, WORD y, fa_rect *zone);

fa_bobset *fa_bobset_load(const char *nom);    /* avant fa_init(), en mémoire chip */

/* Un masque d'un seul plan, posé sur l'écran (x multiple de 16), en mémoire chip :
   par exemple la silhouette d'un bloc du décor. */
typedef struct {
    WORD   x, y;
    UWORD  words, height;
    UBYTE *bits;              /* words*2 octets par ligne */
} fa_mask;

/* Là où le masque vaut 1, et seulement dans le rectangle « dans », recopie src dans
   dest : dest = masque ? src : dest. Sert à redessiner le décor qui passe DEVANT un
   personnage (src = le fond de la salle). Une opération du blitter par plan. */
void fa_blit_mask_copy(fa_bitmap *dest, const fa_bitmap *src, const fa_mask *m, const fa_rect *dans);
/* 1 si le rectangle et le masque se touchent */
int  fa_rect_hits_mask(const fa_rect *r, const fa_mask *m);

/* 0.7.0 : la silhouette d'un BOB posé en (x, y) (par exemple un bloc du décor composé au
   blitter), en fa_mask. bits : mémoire chip d'au moins fa_mask_size(bob) octets ;
   depth = nombre de plans du jeu d'images (fa_bobset.depth). */
ULONG fa_mask_size(const fa_bob *bob);
void  fa_mask_from_bob(fa_mask *m, UBYTE *bits, const fa_bob *bob, UWORD depth, WORD x, WORD y);   /* fabrique le masque d'un seul plan d'un BOB posé en (x, y) (collisions avec le décor) */

#endif
