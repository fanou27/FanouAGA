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

/* ---- la file (0.15) : fa_bobs_draw ne fait qu'ajouter le blit ; l'interruption de fin de
   blit lance le suivant. Le processeur continue donc son travail (tirs, collisions, balles)
   pendant que le blitter dessine. fa_blit_wait() attend que la file soit vide. */
typedef struct {
    UWORD con0, con1, alwm, amod, cmod, sizv, sizh;
    UBYTE *apt, *bpt, *cdpt;
} blit_t;
#define FILE_MAX 128
static blit_t file[FILE_MAX];
static volatile UWORD tete, fin_file, actif;
extern void (*volatile fa_blit_cb)(void);
void fa__blit_attente(void);

static void demarrer(const blit_t *b)
{
    FA_REG(BLTCON0) = b->con0;
    FA_REG(BLTCON1) = b->con1;
    FA_REG(BLTAFWM) = 0xFFFF;
    FA_REG(BLTALWM) = b->alwm;
    FA_REG32(BLTAPT) = (ULONG)b->apt;
    FA_REG32(BLTBPT) = (ULONG)b->bpt;
    FA_REG32(BLTCPT) = (ULONG)b->cdpt;
    FA_REG32(BLTDPT) = (ULONG)b->cdpt;
    FA_REG(BLTAMOD) = b->amod;
    FA_REG(BLTBMOD) = b->amod;
    FA_REG(BLTCMOD) = b->cmod;
    FA_REG(BLTDMOD) = b->cmod;
    lancer(b->sizv, b->sizh);
}

static void fin_de_blit(void)        /* appelée par l'interruption (niveau 3, BLIT) */
{
    if (!actif) return;              /* un blit hors file : rien à faire */
    if (tete != fin_file) { demarrer(&file[tete]); tete = (UWORD)((tete + 1) % FILE_MAX); }
    else actif = 0;
}

void fa__bobs_drain(void) { while (actif) ; }

static void ajouter(const blit_t *b)
{
    FA_REG(FA_INTENA) = 0x0040;      /* pas d'interruption BLIT pendant qu'on touche la file */
    fa_blit_cb = fin_de_blit;
    if (!actif) {
        fa__blit_attente();          /* un blit hors file peut encore tourner */
        FA_REG(FA_INTREQ) = 0x0040;  /* sa fin ne doit pas lancer le nôtre une 2e fois */
        FA_REG(FA_INTREQ) = 0x0040;
        actif = 1;
        demarrer(b);
    } else {
        while ((UWORD)((fin_file + 1) % FILE_MAX) == tete) {   /* pleine : on attend */
            FA_REG(FA_INTENA) = 0x8040;
            while (actif && (UWORD)((fin_file + 1) % FILE_MAX) == tete) ;
            FA_REG(FA_INTENA) = 0x0040;
            if (!actif) { fa__blit_attente(); FA_REG(FA_INTREQ) = 0x0040; actif = 1; demarrer(b); FA_REG(FA_INTENA) = 0x8040; return; }
        }
        file[fin_file] = *b;
        fin_file = (UWORD)((fin_file + 1) % FILE_MAX);
    }
    FA_REG(FA_INTENA) = 0x8040;
}

void fa_bobs_pump(void) { }          /* (rien : c'est l'interruption qui avance la file) */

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

    {
        blit_t bl;
        bl.con0 = (UWORD)((decalage << 12) | 0x0FCA);       /* A masque, B image, C fond, D */
        bl.con1 = (UWORD)(decalage << 12);
        bl.alwm = coupe ? 0xFFFF : 0x0000;                  /* le mot de plus est masqué */
        bl.apt = (UBYTE *)(b->mask + s);
        bl.bpt = (UBYTE *)(b->data + s);
        bl.cdpt = d->planes + o;
        bl.amod = (UWORD)(ligne_src - mots * 2);
        bl.cmod = (UWORD)(d->rowbytes - mots * 2);
        bl.sizv = (UWORD)(h * depth); bl.sizh = mots;
        ajouter(&bl);
    }

    n = r_n[tampon_cour];
    r_x[tampon_cour][n] = (WORD)(gauche & ~15);
    r_y[tampon_cour][n] = haut;
    r_w[tampon_cour][n] = mots;
    r_h[tampon_cour][n] = (UWORD)h;
    r_n[tampon_cour] = (UWORD)(n + 1);
    return 1;
}
