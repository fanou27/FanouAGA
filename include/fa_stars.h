/*
 * FanouAGA - fa_stars.h : champs d'étoiles en plusieurs couches, dessinés au processeur.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Une étoile = un pixel. Chaque couche a sa vitesse (parallaxe) et ses couleurs.
 * Pour le double tampon, chaque tampon retient où il a dessiné ses étoiles : à
 * chaque image, on efface celles d'il y a deux images (dans le tampon de derrière),
 * on avance tout le monde et on redessine. Coût mesuré (FS-UAE, A1200 14 MHz) : 76
 * étoiles + défilement = 66 lignes d'écran sans mémoire Fast, 38 avec (THEA1200).
 * Les couleurs d'un seul plan (index 1, 2, 4, 8) sont les moins chères.
 *
 *   fa_stars_zone(64, 384, 0, 215);           x visibles (avec la marge de fa_dpf) et lignes
 *   fa_stars_layer(0, 40, 38, coul_loin, 3);  couche 0 : 40 étoiles, 38/256 de pixel par image
 *   boucle : fa_stars_draw(fa_dpf_back(), fa_dpf_buffer(), vitesse);   avant les BOBs
 */
#ifndef FA_STARS_H
#define FA_STARS_H

#include <exec/types.h>
#include "fa_screen.h"

#define FA_STARS_COUCHES 4
#define FA_STARS_MAX     128      /* étoiles en tout, toutes couches */

/* Zone des étoiles : abscisses x0 (compris) à x1 (exclu), lignes y0 à y1 (comprises). */
void fa_stars_zone(UWORD x0, UWORD x1, UWORD y0, UWORD y1);
/* Couche n : nombre d'étoiles, facteur de vitesse (256 = vitesse du défilement),
   jusqu'à 4 couleurs (index de la palette) tirées au hasard pour chaque étoile. */
void fa_stars_layer(UWORD n, UWORD nombre, UWORD facteur, const UBYTE *couleurs, UWORD ncouleurs);
/* Efface les étoiles dessinées dans ce tampon, les avance de vitesse x facteur
   (vitesse en 1/256 de pixel par image), et les redessine. tampon = 0 ou 1. */
void fa_stars_draw(fa_bitmap *bm, UWORD tampon, UWORD vitesse);
/* Bande de lignes y0..y1 où les étoiles ne sont pas dessinées (un message, par
   exemple) ; y0 > y1 : aucune. */
void fa_stars_hole(UWORD y0, UWORD y1);
/* Oublie les positions dessinées (après avoir effacé l'écran, par exemple). */
void fa_stars_forget(void);

#endif
