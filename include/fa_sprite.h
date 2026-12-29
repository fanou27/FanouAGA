/*
 * FanouAGA - fa_sprite.h : les sprites AGA, 64 pixels de large, par paires de 15 couleurs.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * L'AGA a 8 sprites matériels. FanouAGA les règle en 64 pixels de large (FMODE) et
 * les utilise par paires « attachées » : la paire n (0 à 3) = sprites 2n et 2n+1,
 * 4 plans, donc 15 couleurs + la transparence. Un sprite se superpose à l'écran
 * sans rien coûter au blitter ni au processeur : idéal pour un chronomètre, un
 * inventaire, un pointeur. Les couleurs viennent d'une banque de 16 couleurs de la
 * palette (fa_spr_bank) : par défaut 240 à 255 (240 = transparent).
 *
 *   fa_sprpair *p = fa_pair_alloc(0, 16);     avant fa_init() : paire 0, 16 lignes
 *   fa_pair_plot(p, 3, 5, 12);                après : dessiner (couleur 1 à 15)
 *   fa_pair_move(p, 100, 230);                coin haut-gauche, en pixels d'écran
 */
#ifndef FA_SPRITE_H
#define FA_SPRITE_H

#include <exec/types.h>

typedef struct {
    UWORD  n;               /* numéro de la paire, 0 à 3 */
    UWORD  height;
    UWORD *spr[2];          /* données DMA des deux sprites (mémoire chip, alignées sur 8) */
    WORD   x, y;
    UWORD  visible;
} fa_sprpair;

fa_sprpair *fa_pair_alloc(UWORD n, UWORD hauteur);       /* avant fa_init() */
void fa_pair_clear(fa_sprpair *p);   /* efface tous les pixels de la paire de sprites */
void fa_pair_plot(fa_sprpair *p, UWORD x, UWORD y, UBYTE couleur);   /* couleur 0 = transparent */
/* Une image en octets (une couleur 0..15 par octet), coin en (x, y) dans la paire. */
void fa_pair_image(fa_sprpair *p, const UBYTE *pixels, UWORD l, UWORD h, UWORD x, UWORD y);
void fa_pair_move(fa_sprpair *p, WORD x, WORD y);       /* coordonnées de l'écran (0,0 en haut à gauche) */
void fa_pair_hide(fa_sprpair *p);   /* cache la paire (fa_pair_move la remontre) */

void fa_spr_bank(UWORD banque);   /* la banque de 16 couleurs des sprites (15 = couleurs 240 à 255, par défaut) */

/* 0.10.0 : animation sans redessiner. Dessiner chaque image une fois, la ranger avec
   fa_pair_save (tampon de fa_pair_size octets, en n'importe quelle mémoire), puis la
   remettre en place d'une simple copie avec fa_pair_load. */
ULONG fa_pair_size(const fa_sprpair *p);
void  fa_pair_save(const fa_sprpair *p, UWORD *dest);   /* range les données de la paire dans dest (fa_pair_size octets) */
void  fa_pair_load(fa_sprpair *p, const UWORD *src);                          /* banque de 16 couleurs (0 à 15) ; 15 par défaut */

#endif
