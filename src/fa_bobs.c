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

/* ---- la file (0.15) : les blits de l'image sont préparés à la suite dans file[] (en
   assembleur : asm/fa_bobs_asm.s) ; l'interruption de fin de blit lance le suivant. Le
   processeur continue donc son travail (tirs, collisions, balles) pendant que le blitter
   dessine. fa_blit_wait() attend que la file soit vide ; fa_bobs_begin la remet à zéro. */
typedef struct {
    UWORD con0, con1, alwm, amod, cmod, sizv, sizh;
    UBYTE *apt, *bpt, *cdpt;
} blit_t;                            /* 26 octets : même structure que dans l'assembleur */
static blit_t file[FA_BOBS_MAX];
static volatile UWORD tete, actif;
extern void (*volatile fa_blit_cb)(void);
void fa__blit_attente(void);
void fa__bobs_liste(const fa_bobobj *objets, ULONG n, void *ctx);

/* le contexte de l'assembleur (ne pas réordonner) */
static struct {
    WORD cx0, cy0, cx1, cy1;
    UWORD depth, dmots, rowbytes, libre;
    ULONG modulo; UBYTE *planes;
    blit_t *file; volatile UWORD fin; UWORD fmax;
    WORD *rx, *ry; UWORD *rw, *rh;
    UWORD rn, rmax, reste;
} c;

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
    if (tete < c.fin) demarrer(&file[tete++]);
    else actif = 0;
}

void fa__bobs_drain(void) { while (actif) ; }

static void relancer(void)           /* si le blitter attend, il prend le blit suivant */
{
    FA_REG(FA_INTENA) = 0x0040;      /* pas d'interruption BLIT pendant ce temps */
    if (!actif && tete < c.fin) {
        fa__blit_attente();          /* un blit hors file peut encore tourner */
        FA_REG(FA_INTREQ) = 0x0040;  /* sa fin ne doit pas lancer le nôtre une 2e fois */
        FA_REG(FA_INTREQ) = 0x0040;
        actif = 1;
        demarrer(&file[tete++]);
    }
    FA_REG(FA_INTENA) = 0x8040;
}

void fa_bobs_draw_list(const fa_bobobj *objets, UWORD n)
{
    fa_bitmap *d = bm_cour;
    if (!d || !n) return;
    c.cx0 = cx0; c.cy0 = cy0; c.cx1 = cx1; c.cy1 = cy1;
    c.depth = d->depth; c.dmots = (UWORD)(d->rowbytes >> 1); c.rowbytes = d->rowbytes;
    c.modulo = d->modulo; c.planes = d->planes;
    c.file = file; c.fmax = FA_BOBS_MAX;
    c.rx = r_x[tampon_cour]; c.ry = r_y[tampon_cour]; c.rw = r_w[tampon_cour]; c.rh = r_h[tampon_cour];
    c.rn = r_n[tampon_cour]; c.rmax = FA_BOBS_MAX;
    fa_blit_cb = fin_de_blit;
    fa__bobs_liste(objets, n, &c);
    r_n[tampon_cour] = c.rn;
    relancer();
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
    fa_blit_wait();                  /* la file est vide : on la reprend au début */
    tete = 0; c.fin = 0;
}

int fa_bobs_draw(const fa_bob *b, WORD x, WORD y)
{
    fa_bobobj o;
    UWORD avant = r_n[tampon_cour];
    o.b = b; o.x = x; o.y = y;
    fa_bobs_draw_list(&o, 1);
    return r_n[tampon_cour] != avant;
}
