/*
 * FanouAGA - fa_dpf.h : double champ de jeu (dual playfield), défilement matériel
 * en bandes de parallaxe et dégradé du fond ligne par ligne.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Deux images superposées, de 4 plans chacune (15 couleurs + la transparence) :
 *   - PF1, devant : les objets du jeu, le panneau. Double tampon, comme fa_screen.
 *     Chaque tampon fait 352 pixels de large : les 32 premiers sont CACHÉS à gauche
 *     (FA_DPF_MARGE). On peut donc y dessiner un objet qui sort de l'écran par la
 *     gauche sans le découper. Le premier pixel visible est en x = FA_DPF_MARGE.
 *   - PF2, derrière : le décor. Un seul bitmap, qui ne bouge que par le matériel
 *     (pointeurs et décalage fin au quart de pixel, registre BPLCON1 de l'AGA).
 *     Le décor est une image qui se répète, de largeur L (multiple de 32) ; le
 *     bitmap fait L + 352 pixels : ses 352 dernières colonnes recopient les 352
 *     premières, pour boucler sans raccord visible.
 *
 * Lecture des plans en 32 bits (FMODE), sprites en 64 pixels. Pour défiler, le
 * matériel lit un bloc de 32 pixels de plus à gauche (DDFSTRT = $28) : cela prend
 * le temps de DMA des sprites 6 et 7. Avec fa_dpf, il reste donc 3 paires de
 * sprites (0, 1 et 2) ; la paire 3 n'apparaît pas.
 *
 * Le décor peut être coupé en BANDES horizontales qui défilent chacune à sa vitesse
 * (parallaxe) : le copper change le décalage au début de chaque bande. Rien n'est
 * redessiné pendant le jeu : défiler ne coûte rien au processeur ni au blitter.
 *
 * Couleurs : PF1 = 0 à 15, PF2 = 16 à 31, sprites = 240 à 255 (fa_spr_bank).
 * La couleur 0 (le fond, visible là où les deux champs sont transparents) peut
 * changer à chaque ligne : fa_raster_color (dégradé du ciel, fond du panneau).
 *
 *   fa_dpf_conf c = { 256, 384, 1, {0}, 1 };
 *   fa_dpf_open(&c);                  avant fa_init()
 *   fa_init(FA_NEED_AGA);
 *   ... remplir fa_dpf_pf2(), palette ...
 *   fa_dpf_show();
 *   boucle : dessiner dans fa_dpf_back(), fa_scroll_set(0, x), fa_dpf_swap()
 */
#ifndef FA_DPF_H
#define FA_DPF_H

#include <exec/types.h>
#include "fa_screen.h"

#define FA_DPF_LARGEUR 320      /* largeur visible                              */
#define FA_DPF_MARGE   32       /* abscisse du premier pixel visible dans PF1   */
#define FA_DPF_MARGE_FIXE 64    /* la même en mode fixe (lecture 64 bits)       */
#define FA_DPF_BANDES  8        /* nombre maximal de bandes de défilement       */
#define FA_DPF_PF2     16       /* première couleur de PF2                      */

typedef struct {
    UWORD hauteur;                 /* lignes affichées (256 en général)              */
    UWORD pf2_largeur;             /* largeur L du décor qui se répète (multiple de 32) */
    UWORD nbandes;                 /* 1 à FA_DPF_BANDES                              */
    UWORD bande[FA_DPF_BANDES];    /* ligne de début de chaque bande (bande[0] = 0), croissantes */
    UWORD degrade;                 /* 1 : la couleur 0 se règle ligne par ligne      */
    /* 0.14.0 : mode FIXE. Le décor ne défile pas : pas de bloc de plus à lire à gauche,
       donc lecture des plans en 64 bits (deux fois moins d'accès à la mémoire chip pour
       l'affichage : le processeur et le blitter vont plus vite) et les 4 paires de
       sprites. PF1 fait 384 pixels (marge cachée de 64 : FA_DPF_MARGE_FIXE), PF2
       pf2_largeur (320). nbandes et bande[] sont ignorés. */
    UWORD fixe;
    /* 0.14.0 (0.17.0 : aussi en défilement) : toutes les pal_lignes lignes, le copper change les 15 couleurs
       de PF2 (pendant le retour du faisceau) : un décor de 15 couleurs PAR BANDE, soit
       des centaines de couleurs sur l'écran. 0 = une seule palette. */
    UWORD pal_lignes;
    /* 0.24.0 : mode FIXE seulement. Hauteur de PF2 (0 = celle de l'écran). Plus haut que
       l'écran, PF2 DÉFILE VERTICALEMENT : fa_scroll_set(0, y) montre PF2 à partir de sa
       ligne y (0 = en haut, au plus pf2_hauteur - hauteur). Pour un shoot vertical : un
       décor de 320 x 2048 (320 Ko de mémoire chip), la caméra part du bas et monte. */
    UWORD pf2_hauteur;
} fa_dpf_conf;

int        fa_dpf_open(const fa_dpf_conf *c);  /* avant fa_init() : mémoire chip et listes copper */
/* 0.17.0 : DEUX modes dans la même partie, par exemple a = fixe (pal_lignes 12) et b =
   défilement en bandes (parallaxe). PF1 commun : 384 pixels, premier pixel visible en
   x = FA_DPF_MARGE_FIXE (64) dans les DEUX modes. PF2 : une seule mémoire, de la taille du
   plus grand ; sa géométrie (fa_dpf_pf2()) dépend du mode : redessinez le décor après
   fa_dpf_mode(). Même hauteur pour a et b. On démarre dans le mode 0 (a).
   Attention : en mode défilement, la paire de sprites 3 n'apparaît pas (fa_spmux_channels). */
int        fa_dpf_open2(const fa_dpf_conf *a, const fa_dpf_conf *b);
void       fa_dpf_mode(UWORD k);               /* 0 = a, 1 = b ; à la trame suivante, défilement remis à 0 */
UWORD      fa_dpf_current(void);               /* le mode montré                                   */
void       fa_dpf_show(void);                  /* après fa_init() : l'écran apparaît               */
void       fa_dpf_swap(void);                  /* montre PF1 de derrière et applique le défilement */
fa_bitmap *fa_dpf_back(void);                  /* PF1 où l'on dessine                              */
fa_bitmap *fa_dpf_front(void);                 /* PF1 affiché                                      */
fa_bitmap *fa_dpf_pf2(void);                   /* le décor (L + 352 pixels de large)               */
UWORD      fa_dpf_buffer(void);                /* numéro (0 ou 1) du tampon de derrière            */

/* Position du décor dans une bande, en QUARTS de pixel. Elle peut croître sans fin :
   elle est ramenée dans le décor (modulo 4 x L). Appliquée au prochain fa_dpf_swap(). */
void  fa_scroll_set(UWORD bande, ULONG x_quarts);
ULONG fa_scroll_get(UWORD bande);   /* la position du décor dans la bande, en quarts de pixel (mode fixe : en lignes) */

/* Couleur du fond (couleur 0) à partir de cette ligne de l'écran (0 = première ligne
   visible). 4 bits par composante dans la liste (l'AGA recopie les bits forts). */
void  fa_raster_color(UWORD ligne, ULONG rgb);
/* 0.14.0, mode fixe avec pal_lignes (0.17.0 : aussi en défilement) : couleur i (1 à 15)
   de PF2 dans la bande b (b >= 1 ; la bande 0 prend la palette normale, couleurs 17 à 31).
   12 bits. Écrit dans le mode courant. */
void  fa_dpf_band_color(UWORD bande, UWORD i, ULONG rgb);
UWORD fa_dpf_bands(void);                      /* nombre de bandes de palette */

#endif
