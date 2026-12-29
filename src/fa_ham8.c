/*
 * FanouAGA - fa_ham8.c : une image HAM8 plein écran, voir fa_ham8.h.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include "fanouaga.h"
#include "fa_interne.h"

#define FA_BPL1PTH 0x0E0
#define FA_SPR0PTH 0x120
#define LIGNE_HAUT 0x2C
#define COLONNE_GAUCHE 0x81

static UWORD *liste, *couleurs;      /* couleurs : les n x 2 valeurs (haut, bas) dans la liste */
static UWORD ncoul;                  /* 64 (HAM8) ou 256 (image indexée, 0.16.2) */
static const fa_image *image;
static UWORD *vide;                  /* données de sprite vides (les 8 sprites éteints) */

static void ecrire(UWORD niveau)
{
    UWORD i;
    for (i = 0; i < ncoul; i++) {
        ULONG c = i < image->ncolors ? image->rgb[i] : 0;
        UWORD r = (UWORD)((((c >> 16) & 255) * niveau) >> 8);
        UWORD v = (UWORD)((((c >> 8) & 255) * niveau) >> 8);
        UWORD b = (UWORD)(((c & 255) * niveau) >> 8);
        UWORD k = (UWORD)((i & 31) + (i >> 5) * 66);   /* par banque : BPLCON3, 32, BPLCON3, 32 MOVE */
        couleurs[k * 2 + 1] = (UWORD)(((r >> 4) << 8) | ((v >> 4) << 4) | (b >> 4));        /* 4 bits du haut */
        couleurs[(k + 33) * 2 + 1] = (UWORD)(((r & 15) << 8) | ((v & 15) << 4) | (b & 15)); /* 4 bits du bas */
    }
}

int fa_ham8_open(const fa_image *img)
{
    fa_cop_t c;
    UWORD p, i, b, mots = 1300;
    if (!img || img->bm.depth != 8) return 0;
    image = img;
    ncoul = (UWORD)(img->ncolors > 64 ? 256 : 64);   /* plus de 64 couleurs : image indexée, sans HAM */
    vide = (UWORD *)fa_alloc_chip(32);
    liste = fa_cop_alloc(mots);
    if (!liste || !vide) return 0;
    fa_cop_begin(&c, liste, mots);
    for (i = 0; i < 8; i++) {
        fa_cop_move(&c, (UWORD)(FA_SPR0PTH + i * 4), (UWORD)((ULONG)vide >> 16));
        fa_cop_move(&c, (UWORD)(FA_SPR0PTH + i * 4 + 2), (UWORD)((ULONG)vide & 0xffff));
    }
    for (p = 0; p < 8; p++) {
        ULONG a = (ULONG)(img->bm.planes + p * img->bm.rowbytes);
        fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 4), (UWORD)(a >> 16));
        fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 4 + 2), (UWORD)(a & 0xffff));
    }
    fa_cop_move(&c, FA_FMODE, 0x0003);               /* plans en 64 bits */
    fa_cop_move(&c, FA_BPLCON0, ncoul == 256 ? 0x0211 : 0x0A11);  /* 8 plans (BPU3), HAM ou non, COLOR, ECSENA */
    fa_cop_move(&c, FA_BPLCON1, 0x0000);
    fa_cop_move(&c, FA_BPLCON2, 0x0224);
    fa_cop_move(&c, FA_BPLCON4, 0x0000);
    fa_cop_move(&c, FA_DIWSTRT, (UWORD)((LIGNE_HAUT << 8) | COLONNE_GAUCHE));
    fa_cop_move(&c, FA_DIWSTOP, (UWORD)((((LIGNE_HAUT + img->bm.height) & 0xff) << 8) | ((COLONNE_GAUCHE + 320) & 0xff)));
    fa_cop_move(&c, FA_DDFSTRT, 0x0038);
    fa_cop_move(&c, FA_DDFSTOP, (UWORD)(0x38 + (img->bm.rowbytes / 8 - 1) * 32));
    fa_cop_move(&c, FA_BPL1MOD, (UWORD)(img->bm.rowbytes * 7));
    fa_cop_move(&c, FA_BPL2MOD, (UWORD)(img->bm.rowbytes * 7));
    couleurs = c.pos;
    for (b = 0; b < ncoul / 32; b++) {              /* 64 couleurs de base (HAM8) ou 256, en 24 bits */
        fa_cop_move(&c, FA_BPLCON3, (UWORD)((b << 13) | FA_BPLCON3_BASE));
        for (i = 0; i < 32; i++) fa_cop_move(&c, (UWORD)(FA_COLOR00 + i * 2), 0);
        fa_cop_move(&c, FA_BPLCON3, (UWORD)((b << 13) | FA_BPLCON3_BASE | 0x0200));
        for (i = 0; i < 32; i++) fa_cop_move(&c, (UWORD)(FA_COLOR00 + i * 2), 0);
    }
    couleurs += 2;                                   /* après le premier MOVE BPLCON3 */
    fa_cop_move(&c, FA_BPLCON3, FA_BPLCON3_BASE);
    fa_cop_end(&c);
    if (c.deborde) return 0;
    ecrire(256);
    return 1;
}

/* 0.16.2 : à la trame, et en allumant le DMA des plans et des sprites (fa_init les coupe :
   avant, le premier titre restait noir, ou montrait ce qui traînait). */
void fa_ham8_show(void)
{
    fa_wait_vbl();
    fa_set_copper(liste);
    FA_REG(FA_DMACON) = FA_DMA_SET | FA_DMA_MASTER | FA_DMA_RASTER | FA_DMA_COPPER | FA_DMA_SPRITE;
}
void fa_ham8_level(UWORD niveau) { if (liste) ecrire(niveau > 256 ? 256 : niveau); }
