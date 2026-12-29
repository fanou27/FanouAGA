/*
 * FanouAGA - fa_text.h : texte en police bitmap proportionnelle (avec les accents).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Les polices (format FAFT) sont produites par tools/fa_police.py à partir d'une
 * police TrueType. Les chaînes sont en UTF-8 (comme les sources C) : les lettres
 * accentuées du français sont prises en charge (jeu latin-1).
 * Dessin au processeur : pour du texte qui change peu (noms, messages, panneau).
 */
#ifndef FA_TEXT_H
#define FA_TEXT_H

#include <exec/types.h>
#include "fa_screen.h"
#include "fa_sprite.h"

typedef struct {
    UWORD  first, count;     /* premier caractère (32) et nombre de caractères */
    UWORD  height, base;     /* hauteur des lignes, ligne de base */
    UBYTE *widths;           /* largeur de chaque caractère (16 au plus) */
    UWORD *rows;             /* height mots par caractère, bit 15 = colonne 0 */
} fa_font;

fa_font *fa_font_load(const char *nom);                              /* avant fa_init() */
UWORD    fa_text_width(const fa_font *f, const char *texte);   /* la largeur en pixels d'un texte dans cette police */
/* Dessine le texte, coin haut-gauche en (x, y). */
void     fa_text_draw(fa_bitmap *bm, const fa_font *f, WORD x, WORD y, const char *texte, UBYTE couleur);
/* Même chose dans une paire de sprites (couleur 1 à 15). */
void     fa_text_pair(fa_sprpair *p, const fa_font *f, WORD x, WORD y, const char *texte, UBYTE couleur);

#endif
