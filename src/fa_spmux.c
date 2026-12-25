/*
 * FanouAGA - fa_spmux.c : sprites multiplexés, voir fa_spmux.h.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Liste DMA d'un sprite en lecture 64 bits (comme fa_sprite.c) :
 *   [POS 0 0 0] [CTL 0 0 0] [A A A A] [B B B B] x h  ...objet suivant...  [0 x 8]
 */
#include <string.h>
#include "fanouaga.h"
#include "fa_interne.h"

#define MOTS_LIGNE 8
static fa_sprpair *paire;
static UWORD *liste[2][2];           /* [tampon][canal] */
static UWORD *ecrit[2];              /* où l'on écrit, par canal */
static WORD   libre[2];              /* première ligne d'écran libre, par canal */
static ULONG  capacite;              /* mots d'une liste */
static UWORD  tampon;

int fa_spmux_init(UWORD n, UWORD objets)
{
    UWORD t, c;
    ULONG mots = (ULONG)objets * (8 + 16 * MOTS_LIGNE) + 16;   /* objets de 16 lignes au plus */
    paire = fa_pair_alloc(n, 1);
    if (!paire) return 0;
    for (t = 0; t < 2; t++)
        for (c = 0; c < 2; c++) {
            liste[t][c] = (UWORD *)fa_alloc_chip(mots * 2);
            if (!liste[t][c]) return 0;
        }
    capacite = mots;
    tampon = 0;
    paire->spr[0] = liste[1][0];       /* une liste vide (mémoire mise à 0) pour commencer */
    paire->spr[1] = liste[1][1];
    fa__spr_pointers();
    return 1;
}

void fa_spmux_begin(void)
{
    UWORD c;
    for (c = 0; c < 2; c++) { ecrit[c] = liste[tampon][c]; libre[c] = -100; }
}

int fa_spmux_add(const UWORD *img, UWORD h, WORD x, WORD y)
{
    UWORD c, j, hs, vs, ve;
    UWORD *s;
    if (h == 0 || h > 16 || y < 0) return 0;
    for (c = 0; c < 2; c++)
        if (y >= libre[c] && (ULONG)(ecrit[c] - liste[tampon][c]) + 8 + (ULONG)h * MOTS_LIGNE + 8 <= capacite) break;
    if (c == 2) return 0;
    s = ecrit[c];
    hs = (UWORD)(0x80 + x); vs = (UWORD)(0x2C + y); ve = (UWORD)(vs + h);
    memset(s, 0, 16);
    s[0] = (UWORD)(((vs & 0xff) << 8) | ((hs >> 1) & 0xff));
    s[4] = (UWORD)(((ve & 0xff) << 8) | ((vs >> 8) & 1) << 2 | ((ve >> 8) & 1) << 1 | (hs & 1));
    s += 8;
    for (j = 0; j < h; j++) {
        s[0] = img[2 * j]; s[1] = s[2] = s[3] = 0;
        s[4] = img[2 * j + 1]; s[5] = s[6] = s[7] = 0;
        s += MOTS_LIGNE;
    }
    ecrit[c] = s;
    libre[c] = (WORD)(y + h + 1);      /* le DMA lit les mots de contrôle suivants sur la ligne d'après */
    return 1;
}

void fa_spmux_end(void)
{
    UWORD c;
    for (c = 0; c < 2; c++) memset(ecrit[c], 0, 16);   /* fin de liste */
    paire->spr[0] = liste[tampon][0];
    paire->spr[1] = liste[tampon][1];
    fa__spr_pointers();                /* le copper les prendra au début de la trame suivante */
    tampon ^= 1;
}
