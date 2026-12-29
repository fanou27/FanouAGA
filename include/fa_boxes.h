/*
 * FanouAGA - fa_boxes.h : collisions de boîtes en série (tirs contre ennemis), en assembleur.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Tester chaque tir contre chaque ennemi en C coûte cher sur un A1200 sans mémoire fast
 * (le code se relit en mémoire chip). Ici, toute la double boucle est en assembleur ; le
 * jeu ne traite ensuite que les tirs qui touchent vraiment quelque chose.
 *
 *   fa_box tirs[n], ennemis[m];  BYTE res[n];
 *   fa_boxes_first(tirs, n, ennemis, m, res);    res[i] = première boîte touchée, ou -1
 */
#ifndef FA_BOXES_H
#define FA_BOXES_H
#include <exec/types.h>

typedef struct { WORD x0, y0, x1, y1; } fa_box;       /* bornes comprises */

void fa_boxes_first(const fa_box *objets, ULONG n, const fa_box *boites, ULONG m, BYTE *res);

#endif
