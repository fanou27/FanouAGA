/*
 * FanouAGA - fa_ham8.h : une image HAM8 plein écran (262 144 couleurs à la fois),
 * ou 256 couleurs indexées si l'image en a plus de 64 (0.16.2 : marche sur toutes les machines ;
 * l'émulateur de la THEA1200 n'affiche pas le HAM8 comme FS-UAE).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * HAM8 : 8 plans ; les 2 bits du bas disent quoi faire du pixel (00 : couleur de base
 * 0..63 de la palette, 10 : changer le rouge, 11 : le vert, 01 : le bleu, avec les 6 bits
 * du haut), le reste vient du pixel de gauche. Parfait pour une image fixe (écran titre) ;
 * pas pour le jeu (pas de double champ, franges derrière ce qui bouge).
 *
 *   fa_image *t = fa_image_load("titre.fai", FA_MEM_CHIP);   avant fa_init()
 *   fa_ham8_open(t);                                          avant fa_init()
 *   ... fa_init(...) ... fa_ham8_show(); fa_ham8_level(0..256);
 *   puis fa_dpf_show() (ou fa_screen_show()) pour revenir au jeu.
 * L'image vient de tools/fa_ham8.py (fichier FAIM 8 plans, 64 couleurs de base).
 */
#ifndef FA_HAM8_H
#define FA_HAM8_H
#include "fa_image.h"

int  fa_ham8_open(const fa_image *img);   /* avant fa_init() : liste copper en mémoire chip */
void fa_ham8_show(void);
void fa_ham8_level(UWORD niveau);         /* 0 = noir, 256 = normal (fondus) */

#endif
