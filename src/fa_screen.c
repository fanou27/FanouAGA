/*
 * FanouAGA - fa_screen.c : écran AGA entrelacé, lecture 64 bits, double tampon.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Trois listes copper :
 *  - une petite liste par tampon, qui donne l'adresse des plans de bits puis saute
 *    (COPJMP2) dans la liste commune ; fa_screen_swap() change seulement COP1LC,
 *    que le matériel relit au début de chaque trame : l'échange est instantané ;
 *  - la liste commune : réglages de l'écran et palette.
 */
#include <string.h>
#include "fanouaga.h"
#include "fa_interne.h"

#define FA_COP2LC 0x084
#define FA_COPJMP2 0x08A
#define FA_BPL1PTH 0x0E0
#define LIGNE_HAUT 0x2C      /* première ligne visible en PAL */
#define COLONNE_GAUCHE 0x81  /* premier pixel visible        */
#define LIGNE_PALETTE 0x10   /* la palette est écrite à partir de cette ligne */

static fa_bitmap ecran[2];
static UWORD *liste[2];
static UWORD *commune;
static int devant;
static int ouvert;
static UWORD *ptr_spr;      /* les 16 MOVE SPRxPTH/L dans la liste commune */
static UWORD *val_bplcon4;  /* valeur de BPLCON4 (banque des sprites) */

#define FA_SPR0PTH 0x120

int fa_screen_open(UWORD largeur, UWORD hauteur, UWORD plans)
{
    ULONG taille;
    UWORD rowbytes, mots, p, i, ncoul, ddfstop, bplcon0;
    fa_cop_t c;
    UBYTE *mem;

    if (plans < 1 || plans > 8 || largeur < 64 || hauteur < 8) return 0;
    /* En lecture 64 bits, le matériel lit 64 pixels à la fois : la ligne d'un plan
       doit faire un multiple de 8 octets, et chaque plan commencer sur 8 octets. */
    rowbytes = (UWORD)(((largeur + 63) / 64) * 8);
    taille = (ULONG)rowbytes * plans * hauteur;
    mem = (UBYTE *)fa_alloc_chip(taille * 2);
    if (!mem) return 0;
    for (i = 0; i < 2; i++) {
        ecran[i].planes = mem + taille * i;
        ecran[i].width = largeur;
        ecran[i].height = hauteur;
        ecran[i].depth = plans;
        ecran[i].rowbytes = rowbytes;
        ecran[i].modulo = (UWORD)(rowbytes * plans);
    }

    /* listes des tampons : 8 pointeurs de plan (2 MOVE chacun) + le saut */
    for (i = 0; i < 2; i++) {
        liste[i] = fa_cop_alloc(plans * 4 + 4 + 2);
        if (!liste[i]) return 0;
        fa_cop_begin(&c, liste[i], (UWORD)(plans * 4 + 4 + 2));
        for (p = 0; p < plans; p++) {
            ULONG a = (ULONG)(ecran[i].planes + p * rowbytes);
            fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 4), (UWORD)(a >> 16));
            fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 4 + 2), (UWORD)(a & 0xffff));
        }
        fa_cop_move(&c, FA_COPJMP2, 0);       /* la suite est dans la liste commune */
        fa_cop_end(&c);
    }

    /* liste commune */
    ncoul = (UWORD)(1 << plans);
    if (ncoul < 32) ncoul = 32;
    mots = (UWORD)(40 + 32 + fa__pal_words(ncoul));
    commune = fa_cop_alloc(mots);
    if (!commune) return 0;
    fa_cop_begin(&c, commune, mots);
    bplcon0 = (UWORD)(((plans & 7) << 12) | (plans == 8 ? 0x0010 : 0) | 0x0201);
    /* Fenêtre de récupération des données (DDF) en lecture 64 bits, basse résolution :
       un bloc de 64 pixels toutes les 32 « colour clocks ». */
    ddfstop = (UWORD)(0x38 + (rowbytes / 8 - 1) * 32);
    /* les 8 pointeurs de sprites, relus par le matériel à chaque trame */
    ptr_spr = c.pos;
    for (i = 0; i < 16; i++) fa_cop_move(&c, (UWORD)(FA_SPR0PTH + i * 2), 0);
    fa_cop_move(&c, FA_FMODE, 0x000F);           /* lecture 64 bits : plans ET sprites (64 pixels) */
    fa_cop_move(&c, FA_BPLCON0, bplcon0);
    fa_cop_move(&c, FA_BPLCON1, 0x0000);
    fa_cop_move(&c, FA_BPLCON2, 0x0224);         /* sprites devant l'image ; KILLEHB */
    val_bplcon4 = fa_cop_move_ref(&c, FA_BPLCON4, 0x00FF);   /* sprites : couleurs 240 à 255 */
    fa_cop_move(&c, FA_DIWSTRT, (UWORD)((LIGNE_HAUT << 8) | COLONNE_GAUCHE));
    fa_cop_move(&c, FA_DIWSTOP, (UWORD)((((LIGNE_HAUT + hauteur) & 0xff) << 8) | ((COLONNE_GAUCHE + largeur) & 0xff)));
    fa_cop_move(&c, FA_DDFSTRT, 0x0038);
    fa_cop_move(&c, FA_DDFSTOP, ddfstop);
    fa_cop_move(&c, FA_BPL1MOD, (UWORD)(rowbytes * (plans - 1)));
    fa_cop_move(&c, FA_BPL2MOD, (UWORD)(rowbytes * (plans - 1)));
    /* La palette est écrite après la ligne $10, pour laisser au processeur le temps
       de la mettre à jour au début de la trame (fondus) avant que le copper la lise. */
    fa_cop_wait(&c, LIGNE_PALETTE);
    fa__pal_build(c.pos, ncoul);
    c.pos += fa__pal_words(ncoul);
    fa_cop_move(&c, FA_BPLCON3, FA_BPLCON3_BASE);
    fa_cop_end(&c);
    if (c.deborde) return 0;
    devant = 0;
    ouvert = 1;
    fa__spr_pointers();
    return 1;
}

void fa__spr_pointers(void)
{
    UWORD i;
    if (!ptr_spr) return;
    for (i = 0; i < 8; i++) {
        ULONG a = (ULONG)fa__spr_data(i);
        ptr_spr[i * 4 + 1] = (UWORD)(a >> 16);
        ptr_spr[i * 4 + 3] = (UWORD)(a & 0xffff);
    }
}

/* 0.10.0 : fa_dpf construit sa propre liste copper et y place ces deux zones */
void fa__spr_pointers_at(UWORD *zone) { ptr_spr = zone; fa__spr_pointers(); }
void fa__spr_bank_at(UWORD *valeur)   { val_bplcon4 = valeur; }

void fa_spr_bank(UWORD banque)
{
    banque &= 15;
    if (val_bplcon4) *val_bplcon4 = (UWORD)((banque << 4) | banque);
}

void fa_screen_show(void)
{
    if (!ouvert) return;
    FA_REG32(FA_COP2LC) = (ULONG)commune;
    fa_set_copper(liste[devant]);
    FA_REG(FA_DMACON) = FA_DMA_SET | FA_DMA_MASTER | FA_DMA_RASTER | FA_DMA_COPPER | FA_DMA_SPRITE;
}

void fa_screen_swap(void)
{
    devant ^= 1;
    FA_REG32(FA_COP1LC) = (ULONG)liste[devant];   /* pris en compte à la prochaine trame */
    fa_wait_vbl();
}

/* 0.8.0 : après fa_quit() (mémoire libérée), l'écran est à rouvrir */
void fa__screen_oublier(void)
{
    ouvert = 0;
    devant = 0;
    liste[0] = liste[1] = NULL;
    commune = NULL;
    ptr_spr = val_bplcon4 = NULL;
}

fa_bitmap *fa_bitmap_alloc(void)
{
    fa_bitmap *b = (fa_bitmap *)fa_alloc(sizeof(fa_bitmap));
    if (!b || !ouvert) return NULL;
    *b = ecran[0];
    b->planes = (UBYTE *)fa_alloc_chip((ULONG)b->modulo * b->height);
    return b->planes ? b : NULL;
}

fa_bitmap *fa_screen_back(void)  { return &ecran[devant ^ 1]; }
fa_bitmap *fa_screen_front(void) { return &ecran[devant]; }

void fa_bm_clear(fa_bitmap *bm)
{
    memset(bm->planes, 0, (size_t)bm->modulo * bm->height);
}

void fa_bm_plot(fa_bitmap *bm, UWORD x, UWORD y, UBYTE couleur)
{
    UBYTE *o, masque = (UBYTE)(0x80 >> (x & 7));
    UWORD p;
    if (x >= bm->width || y >= bm->height) return;
    o = bm->planes + (ULONG)y * bm->modulo + (x >> 3);
    for (p = 0; p < bm->depth; p++, o += bm->rowbytes, couleur >>= 1) {
        if (couleur & 1) *o |= masque; else *o &= (UBYTE)~masque;
    }
}

void fa_bm_hline(fa_bitmap *bm, UWORD y, UBYTE couleur)
{
    UBYTE *o;
    UWORD p;
    if (y >= bm->height) return;
    o = bm->planes + (ULONG)y * bm->modulo;
    for (p = 0; p < bm->depth; p++, o += bm->rowbytes, couleur >>= 1)
        memset(o, (couleur & 1) ? 0xff : 0x00, bm->rowbytes);
}

void fa_bm_copy(fa_bitmap *dest, const fa_bitmap *src)
{
    memcpy(dest->planes, src->planes, (size_t)src->modulo * src->height);
}
