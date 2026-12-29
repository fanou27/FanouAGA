/*
 * FanouAGA - fa_vec.h : personnages VECTORIELS remplis au blitter, dans les sprites.
 * (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT, voir LICENSE.
 *
 * Un personnage n'existe pas en image : on ne garde que ses CONTOURS. Une pose est
 * une liste de parties (tête, buste, bras...), chacune un polygone convexe d'une
 * couleur, dans l'ordre où on les dessine (du fond vers le devant). À chaque image,
 * fa_vec trace les arêtes de chaque partie (un point par ligne, au processeur), le
 * blitter la remplit (remplissage inclusif), puis la pose dans les 4 plans d'une
 * « figure » : deux paires de sprites attachés côte à côte, 128 pixels de large,
 * 15 couleurs. Le décor derrière n'est jamais redessiné.
 *
 * Fichier FAV1 (outil PC : par exemple tools/kumite_vec.py de KumiteAGA) :
 *   'FAV1' version nposes ncouleurs nanims, la palette, les animations (une pose
 *   par trame à 50 Hz), la table des poses, les poses. Voir le détail dans fa_vec.c.
 *
 *   fa_vecset *k = fa_vec_load("kenji.fav");          avant fa_init()
 *   fa_vecfig *f = fa_vec_fig_alloc(0, 176, 1);       paires 0 et 1, couleurs 1 à 7
 *   (la 2e figure : fa_vec_fig_alloc(2, 176, 9), couleurs 9 à 15 ; les plis ne changent qu'un plan
 *   si leurs deux tons ne diffèrent que d'un bit : 2-3, 4-5, 6-7)
 *   ...
 *   fa_vec_draw(f, k, pose, miroir);                  dans le tampon de derrière
 *   fa_vec_place(f, x, y);                            ancre (pieds) sur l'écran
 *   fa_vec_show(f);  fa_wait_vbl();                   visible à la trame suivante
 */
#ifndef FA_VEC_H
#define FA_VEC_H

#include <exec/types.h>

#define FA_VEC_LARGEUR 128          /* largeur d'une figure : 2 paires de 64 pixels */
#define FA_VEC_ANCRE   56           /* colonne de l'ancre : 56 pixels derrière, 71 devant */
#define FA_VEC_COUP    0x8000       /* dans une trame d'animation : le coup frappe  */

typedef struct {
    char   nom[12];
    UWORD  n;                       /* nombre de trames (une par image à 50 Hz)       */
    UWORD  mode;                    /* 0 : s'arrête, 1 : boucle, 2 : reste sur la fin */
    UWORD *trames;                  /* numéro de pose (| FA_VEC_COUP)                 */
} fa_vecanim;

typedef struct {
    UWORD       nposes, ncouleurs, nanims;
    ULONG       rgb[15];            /* 0x00RRGGBB, couleurs locales 1..ncouleurs       */
    fa_vecanim *anims;
    UBYTE     **poses;
} fa_vecset;

/* Les boîtes d'une pose, en pixels depuis l'ancre (x vers l'avant, y vers le haut). */
typedef struct {
    BYTE  x0, x1;
    UBYTE y0, y1;                   /* y1 = 0 : pas de boîte */
} fa_vecbox;

typedef struct fa_vecfig fa_vecfig;

fa_vecset  *fa_vec_load(const char *nom);                       /* avant fa_init() */
int         fa_vec_anim(const fa_vecset *s, const char *nom);   /* numéro, ou -1   */
void        fa_vec_boxes(const fa_vecset *s, UWORD pose, fa_vecbox *corps, fa_vecbox *coup);

/* Une figure : les paires de sprites p et p+1 (p = 0 ou 2), hauteur en lignes, et la
   première couleur de la banque des sprites (1 : couleurs 1 à 7, 8 : couleurs 8 à 14). */
fa_vecfig  *fa_vec_fig_alloc(UWORD paire, UWORD hauteur, UBYTE premiere);   /* avant fa_init() */
/* Les couleurs de la figure dans la palette (banque des sprites, 240 + premiere...). */
void        fa_vec_palette(const fa_vecfig *f, const fa_vecset *s, UWORD banque);
/* Dessine la pose dans le tampon de derrière ; miroir = 1 : regarde à gauche. */
void        fa_vec_draw(fa_vecfig *f, const fa_vecset *s, UWORD pose, int miroir);
void        fa_vec_place(fa_vecfig *f, WORD x, WORD y);   /* ancre en (x, y) sur l'écran */
void        fa_vec_show(fa_vecfig *f);                    /* montre le tampon dessiné    */
/* Déplace la pose déjà affichée, sans la redessiner (par exemple quand on ne redessine chaque
   figure qu'une trame sur deux, à tour de rôle). */
void        fa_vec_move(fa_vecfig *f, WORD x, WORD y);
void        fa_vec_hide(fa_vecfig *f);

/* 1 (par défaut) : les plis (parties marquées 0x80, l'ombre des vêtements) sont dessinés ; 0 : on les
   saute, la pose coûte environ 15 % de moins (par exemple sur un A1200 sans mémoire fast). */
extern int  fa_vec_plis;

#endif
