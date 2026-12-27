/*
 * FanouAGA - fa_spmux.h : beaucoup de petits objets sur 2 sprites matériels (multiplexage).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Un sprite matériel peut montrer plusieurs objets l'un sous l'autre : après les lignes
 * du premier, ses mots de contrôle suivants le replacent plus bas (le DMA les lit sur la
 * ligne qui suit). Les 2 sprites d'une paire, NON attachés (3 couleurs chacun), donnent
 * ainsi 2 « canaux » : 2 objets au plus sur les mêmes lignes, autant qu'on veut l'un sous
 * l'autre (une ligne de libre entre deux). Rien à effacer, rien à dessiner dans l'écran :
 * pour les balles d'un shoot'em up, c'est gratuit pour le processeur et le blitter.
 *
 * Couleurs : la paire n non attachée prend les couleurs banque + 4n + 1 à 3 (banque 240 :
 * paire 2 = couleurs 249, 250 et 251).
 * Les listes sont en double tampon : on remplit celle qui n'est pas affichée, et
 * fa_spmux_end() la donne au copper pour la trame suivante.
 *
 *   fa_spmux_init(2, 32);                   avant fa_init() : paire 2, 32 objets par canal
 *   chaque image :  fa_spmux_begin();
 *                   fa_spmux_add(image, h, x, y) pour chaque objet, Y CROISSANTS ;
 *                   s'il rend 0 (pas de canal libre), dessinez l'objet autrement (fa_mini)
 *                   fa_spmux_end();
 *   ou, plus rapide : remplir un tableau de fa_spobj et appeler fa_spmux_list().
 */
#ifndef FA_SPMUX_H
#define FA_SPMUX_H

#include <exec/types.h>

/* image : h lignes de 2 mots (plan A puis plan B), 16 pixels de large, couleurs 1 à 3 */
int  fa_spmux_init(UWORD paire, UWORD objets_par_canal);
/* deux paires, 4 canaux : 4 objets sur les mêmes lignes (paire 3 : couleurs 253 à 255) (0.15) */
int  fa_spmux_init2(UWORD paire0, UWORD paire1, UWORD objets_par_canal);
/* 0.17.0 : n'utiliser que 2 canaux (la 1re paire) ou de nouveau 4 ; par exemple avec
   fa_dpf en mode défilement, où la paire 3 n'apparaît pas. Prend effet au prochain begin. */
void fa_spmux_channels(UWORD n);
void fa_spmux_begin(void);
int  fa_spmux_add(const UWORD *image, UWORD h, WORD x, WORD y);   /* x, y : coin, en pixels d'écran */
void fa_spmux_end(void);

/* Toute une liste d'un coup (en assembleur : bien plus rapide sans mémoire fast), Y CROISSANTS.
   Au retour, ok = 1 pour chaque objet placé, 0 pour ceux à dessiner autrement. (0.15) */
typedef struct { const UWORD *img; WORD x, y; UWORD h, ok; } fa_spobj;
void fa_spmux_list(fa_spobj *objets, UWORD n);

#endif
