/*
 * FanouAGA - fa_bobs.h : les objets animés (BOB) d'un jeu, dessinés et effacés par tampon.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Pour les ennemis et les explosions d'un shoot'em up : chaque image, on efface ce que le
 * tampon de derrière montrait il y a deux images (un rectangle par objet, au blitter,
 * canal D seul), puis on redessine tous les objets (découpe au masque, minterm $CA).
 * Les objets sont gardés dans la zone fa_bobs_clip : coupés en haut et en bas, et à
 * gauche jusqu'à 15 pixels près (à cacher dans la marge de fa_dpf, 32 pixels).
 *
 *   fa_bobs_begin(fa_dpf_back(), fa_dpf_buffer());   efface (le blitter travaille seul)
 *   ... fa_bobs_draw(&set->frames[n], x, y) ...
 *   fa_blit_wait();                                   avant d'écrire au processeur dans le même tampon
 *
 * Ordre conseillé avec fa_mini et fa_stars (qui écrivent au processeur) :
 *   fa_mini_begin, fa_bobs_begin, fa_blit_wait, étoiles, fa_bobs_draw..., fa_blit_wait, fa_mini_draw...
 */
#ifndef FA_BOBS_H
#define FA_BOBS_H

#include <exec/types.h>
#include "fa_blit.h"

#define FA_BOBS_MAX 64            /* objets dessinés par tampon et par image */

void fa_bobs_clip(WORD x0, WORD y0, WORD x1, WORD y1);   /* x1 et y1 exclus */
void fa_bobs_begin(fa_bitmap *bm, UWORD tampon);
int  fa_bobs_draw(const fa_bob *b, WORD x, WORD y);      /* ancre en (x, y) ; 0 = pas dessiné */
void fa_bobs_forget(void);   /* oublie les zones à effacer (après avoir redessiné tout l'écran) */
/* Efface un rectangle aligné sur 16 pixels (tous les plans), au blitter. */
void fa_blit_clear_rect(fa_bitmap *bm, const fa_rect *r);

/* Toute une liste de BOBs d'un coup (préparés en assembleur, dessinés par le blitter pendant
   que le processeur continue). (0.15) */
typedef struct { const fa_bob *b; WORD x, y; } fa_bobobj;
void fa_bobs_draw_list(const fa_bobobj *objets, UWORD n);

#endif
