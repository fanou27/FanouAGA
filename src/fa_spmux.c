/*
 * FanouAGA - fa_spmux.c : sprites multiplexés, voir fa_spmux.h.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Liste DMA d'un sprite en lecture 64 bits (comme fa_sprite.c) :
 *   [POS 0 0 0] [CTL 0 0 0] [A A A A] [B B B B] x h  ...objet suivant...  [0 x 8]
 * Une paire = 2 canaux ; avec fa_spmux_init2, deux paires = 4 canaux.
 */
#include <string.h>
#include "fanouaga.h"
#include "fa_interne.h"

#define MOTS_LIGNE 8
#define CANAUX_MAX 4
static fa_sprpair *paire[2];
static UWORD *liste[2][CANAUX_MAX];  /* [tampon][canal] */
static ULONG  capacite;              /* mots d'une liste */
static UWORD  tampon;
static UWORD  canaux_max;

/* l'état des canaux (lu et écrit aussi par asm/fa_spmux_asm.s : ne pas réordonner) */
static struct {
    UWORD *ecrit[CANAUX_MAX];        /* où l'on écrit, par canal */
    UWORD *fin[CANAUX_MAX];          /* la fin de la liste en cours (8 mots gardés pour la fin) */
    WORD   libre[CANAUX_MAX];        /* première ligne d'écran libre, par canal */
    UWORD  canaux;
} st;
void fa__spmux_liste(fa_spobj *objets, ULONG n, void *etat);

static void montrer(UWORD t)         /* les sprites lisent les listes du tampon t */
{
    UWORD c;
    for (c = 0; c < st.canaux; c++) paire[c >> 1]->spr[c & 1] = liste[t][c];
    fa__spr_pointers();
}

int fa_spmux_init2(UWORD p0, UWORD p1, UWORD objets)
{
    UWORD t, c;
    ULONG mots = (ULONG)objets * (8 + 16 * MOTS_LIGNE) + 16;   /* objets de 16 lignes au plus */
    st.canaux = canaux_max = (UWORD)(p1 <= 3 ? 4 : 2);
    paire[0] = fa_pair_alloc(p0, 1);
    if (!paire[0]) return 0;
    if (st.canaux == 4) { paire[1] = fa_pair_alloc(p1, 1); if (!paire[1]) return 0; }
    for (t = 0; t < 2; t++)
        for (c = 0; c < st.canaux; c++) {
            liste[t][c] = (UWORD *)fa_alloc_chip(mots * 2);
            if (!liste[t][c]) return 0;
        }
    capacite = mots;
    tampon = 0;
    montrer(1);                        /* des listes vides (mémoire mise à 0) pour commencer */
    return 1;
}

int fa_spmux_init(UWORD n, UWORD objets) { return fa_spmux_init2(n, 0xffff, objets); }

void fa_spmux_channels(UWORD n)
{
    UWORD t, c;
    if (n != 2 && n != 4) return;
    if (n > canaux_max) n = canaux_max;
    if (n == st.canaux) return;
    st.canaux = n;
    if (n == 2 && canaux_max == 4) {             /* la 2e paire : des listes vides */
        for (t = 0; t < 2; t++)
            for (c = 2; c < 4; c++) memset(liste[t][c], 0, 16);
        paire[1]->spr[0] = liste[0][2];
        paire[1]->spr[1] = liste[0][3];
        fa__spr_pointers();
    }
}

void fa_spmux_begin(void)
{
    UWORD c;
    for (c = 0; c < st.canaux; c++) {
        st.ecrit[c] = liste[tampon][c]; st.libre[c] = -100;
        st.fin[c] = liste[tampon][c] + capacite - 8;
    }
}

int fa_spmux_add(const UWORD *img, UWORD h, WORD x, WORD y)
{
    fa_spobj o;
    o.img = img; o.x = x; o.y = y; o.h = h;
    if (h == 0 || h > 16) return 0;
    fa__spmux_liste(&o, 1, &st);
    return o.ok;
}

void fa_spmux_list(fa_spobj *objets, UWORD n)
{
    if (n) fa__spmux_liste(objets, n, &st);
}

void fa_spmux_end(void)
{
    UWORD c;
    for (c = 0; c < st.canaux; c++) memset(st.ecrit[c], 0, 16);   /* fin de liste */
    montrer(tampon);                   /* le copper les prendra au début de la trame suivante */
    tampon ^= 1;
}
