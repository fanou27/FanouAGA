/*
 * FanouAGA - fa_sprite.c : sprites AGA de 64 pixels, par paires attachées.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Format DMA d'un sprite en lecture 64 bits (FMODE bits 2 et 3) : chaque mot de
 * contrôle et chaque ligne de données sont des blocs de 64 bits.
 *   [POS 0 0 0] [CTL 0 0 0]  puis pour chaque ligne [A A A A] [B B B B]  puis [0 x 8]
 * A = plan de poids faible, B = plan de poids fort ; le sprite impair de la paire
 * donne les plans 2 et 3 (bit « attach » dans son CTL).
 */
#include <string.h>
#include "fanouaga.h"
#include "fa_interne.h"

#define MOTS_LIGNE 8                 /* 64 bits de A + 64 bits de B */

static fa_sprpair *paires[4];
static UWORD *vide;                  /* sprite vide pour les numéros inutilisés */

/* 0.8.0 : fa_quit() libère toute la mémoire : on oublie les sprites (fa_init peut être rappelé) */
void fa__spr_oublier(void)
{
    int k;
    vide = NULL;
    for (k = 0; k < 4; k++) paires[k] = NULL;
}

UWORD *fa__spr_vide(void)
{
    if (!vide) vide = (UWORD *)fa_alloc_chip(16 * 2);
    return vide;
}

fa_sprpair *fa_pair_alloc(UWORD n, UWORD hauteur)
{
    fa_sprpair *p;
    int k;
    if (n > 3 || !hauteur) return NULL;
    p = (fa_sprpair *)fa_alloc(sizeof(fa_sprpair));
    if (!p) return NULL;
    p->n = n;
    p->height = hauteur;
    for (k = 0; k < 2; k++) {
        p->spr[k] = (UWORD *)fa_alloc_chip(((ULONG)hauteur * MOTS_LIGNE + 16) * 2);
        if (!p->spr[k]) return NULL;
    }
    fa__spr_vide();
    paires[n] = p;
    fa__spr_pointers();               /* la liste copper de l'écran pointe sur eux */
    return p;
}

void fa_pair_clear(fa_sprpair *p)
{
    int k;
    for (k = 0; k < 2; k++) memset(p->spr[k] + 8, 0, (size_t)p->height * MOTS_LIGNE * 2);
}

/* 0.10.0 : images d'animation précalculées (fa_pair_save une fois, fa_pair_load à chaque
   changement d'image : une simple copie, au lieu de redessiner pixel par pixel) */
ULONG fa_pair_size(const fa_sprpair *p) { return (ULONG)p->height * MOTS_LIGNE * 2 * 2; }

void fa_pair_save(const fa_sprpair *p, UWORD *dest)
{
    ULONG n = (ULONG)p->height * MOTS_LIGNE;
    memcpy(dest, p->spr[0] + 8, n * 2);
    memcpy(dest + n, p->spr[1] + 8, n * 2);
}

void fa_pair_load(fa_sprpair *p, const UWORD *src)
{
    ULONG n = (ULONG)p->height * MOTS_LIGNE;
    memcpy(p->spr[0] + 8, src, n * 2);
    memcpy(p->spr[1] + 8, src + n, n * 2);
}

void fa_pair_plot(fa_sprpair *p, UWORD x, UWORD y, UBYTE c)
{
    UWORD *l0, *l1, mot = (UWORD)(x >> 4), bit = (UWORD)(0x8000 >> (x & 15));
    if (x >= 64 || y >= p->height) return;
    l0 = p->spr[0] + 8 + (ULONG)y * MOTS_LIGNE;   /* sprite pair : plans 0 et 1 */
    l1 = p->spr[1] + 8 + (ULONG)y * MOTS_LIGNE;   /* sprite impair : plans 2 et 3 */
    if (c & 1) l0[mot] |= bit; else l0[mot] &= (UWORD)~bit;
    if (c & 2) l0[4 + mot] |= bit; else l0[4 + mot] &= (UWORD)~bit;
    if (c & 4) l1[mot] |= bit; else l1[mot] &= (UWORD)~bit;
    if (c & 8) l1[4 + mot] |= bit; else l1[4 + mot] &= (UWORD)~bit;
}

void fa_pair_image(fa_sprpair *p, const UBYTE *px, UWORD l, UWORD h, UWORD x, UWORD y)
{
    UWORD i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < l; i++)
            fa_pair_plot(p, (UWORD)(x + i), (UWORD)(y + j), px[(ULONG)j * l + i]);
}

/* Mots de contrôle. Horizontal : HSTART en pixels basse résolution, 0x80 + x
   correspond à la colonne x de l'écran (fenêtre DIWSTRT à 0x81). Vertical : 0x2C + y. */
static void controle(UWORD *s, WORD x, WORD y, UWORD h, int attache)
{
    UWORD hs = (UWORD)(0x80 + x), vs = (UWORD)(0x2C + y), ve = (UWORD)(vs + h);
    s[0] = (UWORD)(((vs & 0xff) << 8) | ((hs >> 1) & 0xff));
    s[4] = (UWORD)(((ve & 0xff) << 8) | (attache ? 0x80 : 0) | ((vs >> 8) & 1) << 2 | ((ve >> 8) & 1) << 1 | (hs & 1));
}

void fa_pair_move(fa_sprpair *p, WORD x, WORD y)
{
    p->x = x; p->y = y; p->visible = 1;
    controle(p->spr[0], x, y, p->height, 0);
    controle(p->spr[1], x, y, p->height, 1);
}

void fa_pair_hide(fa_sprpair *p)
{
    p->visible = 0;
    p->spr[0][0] = p->spr[0][4] = 0;       /* VSTART = VSTOP = 0 : rien ne s'affiche */
    p->spr[1][0] = p->spr[1][4] = 0;
}

UWORD *fa__spr_data(UWORD sprite)          /* pour la liste copper de fa_screen */
{
    fa_sprpair *p = paires[sprite >> 1];
    return p ? p->spr[sprite & 1] : fa__spr_vide();
}
