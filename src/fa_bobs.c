/*
 * FanouAGA - fa_bobs.c : objets animés effacés par rectangles, voir fa_bobs.h.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include "fanouaga.h"

#define BLTCON0  0x040
#define BLTCON1  0x042
#define BLTAFWM  0x044
#define BLTALWM  0x046
#define BLTCPT   0x048
#define BLTBPT   0x04C
#define BLTAPT   0x050
#define BLTDPT   0x054
#define BLTSIZV  0x05C
#define BLTSIZH  0x05E
#define BLTCMOD  0x060
#define BLTBMOD  0x062
#define BLTAMOD  0x064
#define BLTDMOD  0x066

static WORD cx0 = 0, cy0 = 0, cx1 = 352, cy1 = 256;
static fa_bitmap *bm_cour;
static UWORD tampon_cour;
/* rectangles à effacer, par tampon (tableaux séparés : voir fa_stars.c) */
static WORD  r_x[2][FA_BOBS_MAX], r_y[2][FA_BOBS_MAX];
static UWORD r_w[2][FA_BOBS_MAX], r_h[2][FA_BOBS_MAX];
static UWORD r_n[2];

static void lancer(UWORD lignes, UWORD mots)
{
    FA_REG(BLTSIZV) = lignes;
    FA_REG(BLTSIZH) = mots;
}

void fa_blit_clear_rect(fa_bitmap *bm, const fa_rect *r)
{
    if (!r->words || !r->height) return;
    fa_blit_wait();
    FA_REG(BLTCON0) = 0x0100;                       /* D seul, des zéros */
    FA_REG(BLTCON1) = 0;
    FA_REG32(BLTDPT) = (ULONG)(bm->planes + (ULONG)r->y * bm->modulo + (ULONG)(r->x >> 4) * 2);
    FA_REG(BLTDMOD) = (UWORD)(bm->rowbytes - r->words * 2);
    lancer((UWORD)(r->height * bm->depth), r->words);
}

void fa_bobs_clip(WORD x0, WORD y0, WORD x1, WORD y1) { cx0 = x0; cy0 = y0; cx1 = x1; cy1 = y1; }

void fa_bobs_forget(void) { r_n[0] = r_n[1] = 0; }

void fa_bobs_begin(fa_bitmap *bm, UWORD tampon)
{
    UWORD i, n;
    fa_rect r;
    tampon &= 1;
    bm_cour = bm; tampon_cour = tampon;
    n = r_n[tampon];
    for (i = 0; i < n; i++) {
        r.x = r_x[tampon][i]; r.y = r_y[tampon][i];
        r.words = r_w[tampon][i]; r.height = r_h[tampon][i];
        fa_blit_clear_rect(bm, &r);
    }
    r_n[tampon] = 0;
}

int fa_bobs_draw(const fa_bob *b, WORD x, WORD y)
{
    fa_bitmap *d = bm_cour;
    WORD gauche = (WORD)(x - b->ax), haut = (WORD)(y - b->ay);
    WORD h = (WORD)b->height, saut = 0, dmots;
    UWORD mots = (UWORD)(b->words + 1), coupe = 0, srcg = 0, decalage, depth, n;
    UWORD ligne_src = (UWORD)(b->words * 2);
    ULONG o, s;

    if (!d || r_n[tampon_cour] >= FA_BOBS_MAX) return 0;
    depth = d->depth;
    /* haut et bas */
    if (haut < cy0) { saut = (WORD)(cy0 - haut); h = (WORD)(h - saut); haut = cy0; }
    if (haut + h > cy1) h = (WORD)(cy1 - haut);
    if (h <= 0 || gauche >= cx1 || gauche + (WORD)b->width <= cx0) return 0;
    /* gauche : on saute les mots de la source qui tomberaient avant x = 0 ; le décalage
       ne change pas, on perd au plus 15 pixels (cachés dans la marge) */
    decalage = (UWORD)(gauche & 15);
    if (gauche < 0) {
        srcg = (UWORD)((-gauche + 15) >> 4);
        if (srcg >= mots) return 0;
        mots = (UWORD)(mots - srcg);
        gauche = (WORD)(gauche + srcg * 16);
    }
    /* droite */
    dmots = (WORD)(d->rowbytes >> 1);
    if ((WORD)((gauche >> 4) + mots) > dmots) {
        coupe = (UWORD)((gauche >> 4) + mots - dmots);
        if (coupe >= mots) return 0;
        mots = (UWORD)(mots - coupe);
    }
    o = (ULONG)haut * d->modulo + (ULONG)(gauche >> 4) * 2;
    s = (ULONG)saut * ligne_src * depth + (ULONG)srcg * 2;

    fa_blit_wait();
    FA_REG(BLTCON0) = (UWORD)((decalage << 12) | 0x0FCA);   /* A masque, B image, C fond, D */
    FA_REG(BLTCON1) = (UWORD)(decalage << 12);
    FA_REG(BLTAFWM) = 0xFFFF;
    FA_REG(BLTALWM) = coupe ? 0xFFFF : 0x0000;               /* le mot de plus est masqué */
    FA_REG32(BLTAPT) = (ULONG)(b->mask + s);
    FA_REG32(BLTBPT) = (ULONG)(b->data + s);
    FA_REG32(BLTCPT) = (ULONG)(d->planes + o);
    FA_REG32(BLTDPT) = (ULONG)(d->planes + o);
    FA_REG(BLTAMOD) = (UWORD)(ligne_src - mots * 2);
    FA_REG(BLTBMOD) = (UWORD)(ligne_src - mots * 2);
    FA_REG(BLTCMOD) = (UWORD)(d->rowbytes - mots * 2);
    FA_REG(BLTDMOD) = (UWORD)(d->rowbytes - mots * 2);
    lancer((UWORD)(h * depth), mots);

    n = r_n[tampon_cour];
    r_x[tampon_cour][n] = (WORD)(gauche & ~15);
    r_y[tampon_cour][n] = haut;
    r_w[tampon_cour][n] = mots;
    r_h[tampon_cour][n] = (UWORD)h;
    r_n[tampon_cour] = (UWORD)(n + 1);
    return 1;
}
