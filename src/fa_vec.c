/*
 * FanouAGA - fa_vec.c : personnages vectoriels remplis au blitter, dans les sprites.
 * (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT, voir LICENSE.
 *
 * Fichier FAV1 (gros-boutiste) :
 *   'FAV1' version(2)=1 nposes(2) ncouleurs(2) nanims(2)
 *   palette : ncouleurs x (R V B), complétée à un nombre pair d'octets
 *   animations : nom(12) n(2) mode(2), puis n mots (bit 15 : le coup frappe ; 0-14 : pose)
 *   table : nposes x décalage(4) depuis le début du bloc des poses
 *   pose : nparties(1) drapeaux(1) corps(4) coup(4), puis pour chaque partie :
 *          couleur(1) nsommets(1) nsommets x (x signé(1), y vers le haut(1)) ; couleur + 0x80 = un pli
 *          posé sur la partie d'avant (seuls les plans où les deux couleurs diffèrent sont touchés)
 *
 * Le dessin d'une partie (polygone convexe) :
 *   1. le processeur trace ses arêtes dans un tampon d'un plan (128 pixels de large),
 *      un seul point par ligne, en OU exclusif (le sommet du bas de chaque arête n'est
 *      pas tracé : chaque ligne du polygone a exactement deux points) ;
 *   2. le blitter remplit le rectangle englobant, de droite à gauche (mode descendant,
 *      remplissage inclusif) ;
 *   3. pour chacun des 4 plans de la figure, le blitter pose la partie : là où elle est
 *      pleine, le plan prend le bit de sa couleur (D = A OU C, ou D = NON A ET C) ;
 *   4. le blitter efface le rectangle du tampon.
 * Les parties vont par lots de 8 (8 tampons d'un plan) : le processeur trace toutes les arêtes du
 * lot, puis le blitter fait tous ses blits. Les arêtes (fa__vec_poly) et les
 * blits d'une partie (fa__vec_partie) sont en assembleur (fa_vec_asm.s) : sur un A1200 sans
 * mémoire fast, le code C lu en mémoire chip coûtait plus cher que le dessin lui-même.
 * Le plan 3 d'une figure en couleurs 8 à 14 est sa silhouette : un seul blit à la fin (OU).
 *
 * Mesures (FS-UAE, A1200 de base, 2 Mo chip, écran 8 plans) : Kenji et Bruno, ~16 parties par pose,
 * environ 260 lignes d'écran par figure. Les deux à chaque trame : 25 images/s ; une figure par
 * trame à tour de rôle : le jeu tourne à 50 Hz, chaque combattant s'anime à 25 images/s.
 *
 * Les 4 plans de la figure SONT les données des sprites : paire gauche (pixels 0-63),
 * paire droite (64-127) ; sprite pair = plans 0 et 1, impair = plans 2 et 3. Une ligne
 * de sprite en lecture 64 bits = 8 mots (4 du plan bas, 4 du plan haut) : 16 octets,
 * comme une ligne du tampon de 128 pixels. Deux jeux de données : on dessine dans
 * l'un pendant que l'autre est affiché (fa_vec_show échange les pointeurs).
 */
#include <string.h>
#include "fanouaga.h"
#include "fa_interne.h"

#define BLTCON0  0x040
#define BLTCON1  0x042
#define BLTAFWM  0x044
#define BLTALWM  0x046
#define BLTCPT   0x048
#define BLTAPT   0x050
#define BLTDPT   0x054
#define BLTSIZV  0x05C
#define BLTSIZH  0x05E
#define BLTCMOD  0x060
#define BLTAMOD  0x064
#define BLTDMOD  0x066

#define LIGNE    16                 /* octets d'une ligne : tampon 128 px = ligne de sprite */
#define LOT      8                  /* parties préparées d'un coup (un tampon d'un plan chacune) */

void fa__blit_attente(void);
extern void fa__vec_partie(__reg("a0") void *ctx);
extern int  fa__vec_poly(__reg("a0") void *ctx);
extern void fa__vec_zero(__reg("a0") void *adresse, __reg("d0") ULONG octets);
typedef struct {                    /* lu et rempli par fa__vec_poly (fa_vec_asm.s) */
    const UBYTE *sommets;
    UWORD  n, miroir, h;
    UBYTE *tampon;
    ULONG *inverses;
    UWORD  x0, x1, y0, y1;
} ctx_poly;
static ULONG inverses[256];
int fa_vec_plis = 1;                /* 0 : les plis (ombres des vêtements) ne sont pas dessinés */         /* 65536 / dy : la pente d'une arête sans division */
typedef struct {                    /* lu par fa__vec_partie (fa_vec_asm.s) */
    UBYTE *tampon;
    UWORD *plans[4];
    UWORD  aposer, couleur, x0, x1, y0, y1;
} ctx_partie;             /* 1 : le blitter passe avant le processeur pendant le dessin */

struct fa_vecfig {
    UWORD       paire, h;
    UBYTE       premiere;
    fa_sprpair *pg, *pd;            /* paires gauche et droite (enregistrées dans la liste copper) */
    UWORD      *jeu[2][4];          /* deux jeux de données des 4 sprites */
    UWORD       dessin;             /* le jeu où l'on dessine */
    UBYTE      *tampon[LOT];        /* tampons d'un plan, h x 16 octets, en chip */
    WORD        x, y;
    int         miroir[2];          /* le sens de la pose dessinée dans chaque jeu */
    WORD        haut[2], bas[2];    /* lignes touchées dans chaque jeu (à effacer la fois suivante) */
    WORD        gauche[2], droite[2];   /* mots touchés (0 à 7) */
};

/* ---------------------------------------------------------------- fichier */

static UWORD mot(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }
static ULONG long_(const UBYTE *p) { return ((ULONG)mot(p) << 16) | mot(p + 2); }

fa_vecset *fa_vec_load(const char *nom)
{
    ULONG taille, i;
    UBYTE *d = (UBYTE *)fa_load(nom, FA_MEM_ANY, &taille), *p, *bloc;
    fa_vecset *s;
    if (!d) return NULL;
    if (taille < 12 || memcmp(d, "FAV1", 4) || mot(d + 4) != 1) return NULL;
    s = (fa_vecset *)fa_alloc(sizeof(fa_vecset));
    if (!s) return NULL;
    s->nposes = mot(d + 6); s->ncouleurs = mot(d + 8); s->nanims = mot(d + 10);
    if (s->ncouleurs > 15) s->ncouleurs = 15;
    p = d + 12;
    for (i = 0; i < s->ncouleurs; i++, p += 3)
        s->rgb[i] = ((ULONG)p[0] << 16) | ((ULONG)p[1] << 8) | p[2];
    p = d + 12 + ((mot(d + 8) * 3 + 1) & ~1UL);
    s->anims = (fa_vecanim *)fa_alloc(sizeof(fa_vecanim) * (s->nanims ? s->nanims : 1));
    s->poses = (UBYTE **)fa_alloc(sizeof(UBYTE *) * (s->nposes ? s->nposes : 1));
    if (!s->anims || !s->poses) return NULL;
    for (i = 0; i < s->nanims; i++) {
        fa_vecanim *a = &s->anims[i];
        memcpy(a->nom, p, 12); a->nom[11] = 0;
        a->n = mot(p + 12); a->mode = mot(p + 14);
        a->trames = (UWORD *)(p + 16);
        p += 16 + 2 * (ULONG)a->n;
    }
    bloc = p + 4 * (ULONG)s->nposes;
    for (i = 0; i < s->nposes; i++) s->poses[i] = bloc + long_(p + 4 * i);
    return s;
}

int fa_vec_anim(const fa_vecset *s, const char *nom)
{
    UWORD i;
    for (i = 0; i < s->nanims; i++)
        if (!strcmp(s->anims[i].nom, nom)) return (int)i;
    return -1;
}

void fa_vec_boxes(const fa_vecset *s, UWORD pose, fa_vecbox *corps, fa_vecbox *coup)
{
    const UBYTE *p = s->poses[pose];
    if (corps) memcpy(corps, p + 2, 4);
    if (coup) memcpy(coup, p + 6, 4);
}

/* ---------------------------------------------------------------- figures */

fa_vecfig *fa_vec_fig_alloc(UWORD paire, UWORD hauteur, UBYTE premiere)
{
    fa_vecfig *f;
    UWORD k;
    if (paire > 2 || !hauteur) return NULL;
    f = (fa_vecfig *)fa_alloc(sizeof(fa_vecfig));
    if (!f) return NULL;
    f->paire = paire; f->h = hauteur; f->premiere = premiere;
    f->pg = fa_pair_alloc(paire, hauteur);
    f->pd = fa_pair_alloc((UWORD)(paire + 1), hauteur);
    if (!f->pg || !f->pd) return NULL;
    f->jeu[0][0] = f->pg->spr[0]; f->jeu[0][1] = f->pg->spr[1];
    f->jeu[0][2] = f->pd->spr[0]; f->jeu[0][3] = f->pd->spr[1];
    for (k = 0; k < 4; k++) {
        f->jeu[1][k] = (UWORD *)fa_alloc_chip(((ULONG)hauteur * 8 + 16) * 2);
        if (!f->jeu[1][k]) return NULL;
    }
    for (k = 0; k < LOT; k++) {
        f->tampon[k] = (UBYTE *)fa_alloc_chip((ULONG)hauteur * LIGNE + LIGNE);
        if (!f->tampon[k]) return NULL;
    }
    if (!inverses[1]) for (k = 1; k < 256; k++) inverses[k] = 65536UL / k;
    f->dessin = 1;
    f->haut[0] = f->haut[1] = 0; f->bas[0] = f->bas[1] = (WORD)(hauteur - 1);
    f->gauche[0] = f->gauche[1] = 0; f->droite[0] = f->droite[1] = 7;
    fa_pair_hide(f->pg); fa_pair_hide(f->pd);
    return f;
}

void fa_vec_palette(const fa_vecfig *f, const fa_vecset *s, UWORD banque)
{
    UWORD i;
    for (i = 0; i < s->ncouleurs; i++)
        fa_pal_color((UWORD)(banque * 16 + f->premiere + i), s->rgb[i]);
}

/* -------------------------------------------------------------- le dessin */

typedef struct { WORD x0, x1, y0, y1; } boite;

/* Arêtes d'un polygone dans le tampon (un point par ligne, OU exclusif) et sa boîte englobante :
   fa__vec_poly, en assembleur. */
static int aretes(UBYTE *t, const UBYTE *sommets, UWORD n, int miroir, UWORD h, boite *b)
{
    ctx_poly c;
    c.sommets = sommets; c.n = n; c.miroir = (UWORD)(miroir != 0); c.h = h;
    c.tampon = t; c.inverses = inverses;
    if (!fa__vec_poly(&c)) return 0;
    b->x0 = (WORD)c.x0; b->x1 = (WORD)c.x1; b->y0 = (WORD)c.y0; b->y1 = (WORD)c.y1;
    return 1;
}

static void lancer(UWORD lignes, UWORD mots)
{
    FA_REG(BLTSIZV) = lignes;
    FA_REG(BLTSIZH) = mots;
}

void fa_vec_draw(fa_vecfig *f, const fa_vecset *s, UWORD pose, int miroir)
{
    const UBYTE *p, *part[64];
    UWORD n, i, k, d = f->dessin;
    UBYTE plans = 0;
    UWORD silhouette, precedente = 0;
    ctx_partie ctx;
    WORD haut = (WORD)f->h, bas = -1, gauche = 7, droite = 0;
    boite b[LOT];
    int ok[LOT];
    fa_blit_wait();
    FA_REG(FA_INTENA) = 0x0040;                     /* pas d'interruption à chaque petit blit */
    FA_REG(FA_DMACON) = 0x8400;                     /* le blitter passe d'abord (BLTPRI) */
    f->miroir[d] = miroir;
    /* effacer, dans les 4 sprites du jeu de derrière, les lignes que la pose d'avant avait touchées */
    /* effacer, dans les 4 sprites du jeu de derrière, les lignes que la pose d'avant avait touchées :
       au processeur (32 bits par accès), plus vite que le blitter */
    if (f->bas[d] >= f->haut[d])
        for (k = 0; k < 4; k++) {
            WORD w0 = (WORD)(f->gauche[d] - (k >> 1) * 4), w1 = (WORD)(f->droite[d] - (k >> 1) * 4);
            if (w1 < 0 || w0 > 3) continue;            /* rien dans cette moitié */
            fa__vec_zero(f->jeu[d][k] + 8 + (ULONG)f->haut[d] * 8, (ULONG)(f->bas[d] - f->haut[d] + 1) * LIGNE);
        }
    n = 0;
    if (pose < s->nposes) {
        p = s->poses[pose];
        n = p[0];
        if (n > 64) n = 64;
        p += 10;
        for (i = k = 0; i < n; i++) {
            if (fa_vec_plis || !(p[0] & 0x80)) part[k++] = p;
            p += 2 + 2 * (ULONG)p[1];
        }
        n = k;
    }
    {   /* les plans à poser ; un plan à 1 dans toutes les couleurs, qui ont aussi toutes un bit plus bas
           (couleurs 8 à 15), est la silhouette : calculé une fois à la fin (OU des 3 autres) */
        UBYTE et = 0xFF, bas3 = 1;
        for (i = 1; i <= s->ncouleurs; i++) {
            UBYTE c = (UBYTE)(f->premiere + i - 1);
            if (!s->rgb[i - 1] && i > 1) continue;      /* couleur locale inutilisée (noir pur) */
            plans |= c; et &= c;
            if (!(c & 7)) bas3 = 0;
        }
        silhouette = (UWORD)((et & 8) && bas3);
        if (silhouette) plans &= 7;
    }
    ctx.aposer = plans;
    for (k = 0; k < 4; k++) ctx.plans[k] = f->jeu[d][k] + 8;
    /* par lots de LOT parties : d'abord toutes les arêtes (le processeur), puis tous les blits. Chaque
       boucle tient mieux dans le petit cache d'instructions du 68020 (sans mémoire fast, chaque
       instruction relue en mémoire chip coûte cher). */
    for (i = 0; i < n; i += LOT) {
        UWORD j, m = (UWORD)(n - i < LOT ? n - i : LOT);
        fa__blit_attente();                         /* les tampons du lot d'avant sont effacés */
        for (j = 0; j < m; j++)
            ok[j] = aretes(f->tampon[j], part[i + j] + 2, part[i + j][1], miroir, f->h, &b[j]);
        for (j = 0; j < m; j++) {
            UBYTE cb;
            UWORD g;
            if (!ok[j]) continue;
            cb = part[i + j][0];
            g = (UWORD)(f->premiere + (cb & 0x7F) - 1);
            if (cb & 0x80) ctx.aposer = (UWORD)(plans & (g ^ precedente));   /* un pli : les plans qui changent */
            else { ctx.aposer = plans; precedente = g; }
            ctx.tampon = f->tampon[j];
            ctx.couleur = g;
            ctx.x0 = (UWORD)b[j].x0; ctx.x1 = (UWORD)b[j].x1; ctx.y0 = (UWORD)b[j].y0; ctx.y1 = (UWORD)b[j].y1;
            fa__vec_partie(&ctx);
            if (b[j].y0 < haut) haut = b[j].y0;
            if (b[j].y1 > bas) bas = b[j].y1;
            if (b[j].x0 < gauche) gauche = b[j].x0;
            if (b[j].x1 > droite) droite = b[j].x1;
        }
    }
    if (silhouette && bas >= haut)
        for (k = 0; k < 2; k++) {                   /* plan 3 = plan 0 OU plan 1 OU plan 2 */
            UBYTE *pair = (UBYTE *)(f->jeu[d][2 * k] + 8) + (ULONG)haut * LIGNE;
            UBYTE *impair = (UBYTE *)(f->jeu[d][2 * k + 1] + 8) + (ULONG)haut * LIGNE;
            fa__blit_attente();
            FA_REG(BLTCON0) = 0x0FFE; FA_REG(BLTCON1) = 0;
            FA_REG32(BLTAPT) = (ULONG)pair; FA_REG32(0x04C) = (ULONG)(pair + 8);
            FA_REG32(BLTCPT) = (ULONG)impair; FA_REG32(BLTDPT) = (ULONG)(impair + 8);
            FA_REG(BLTAMOD) = 8; FA_REG(0x062) = 8; FA_REG(BLTCMOD) = 8; FA_REG(BLTDMOD) = 8;
            lancer((UWORD)(bas - haut + 1), 4);
        }
    f->haut[d] = haut; f->bas[d] = bas; f->gauche[d] = gauche; f->droite[d] = droite;
    FA_REG(FA_DMACON) = 0x0400;
    fa__blit_attente();
    FA_REG(FA_INTREQ) = 0x0040; FA_REG(FA_INTREQ) = 0x0040;
    FA_REG(FA_INTENA) = 0x8040;
}

void fa_vec_place(fa_vecfig *f, WORD x, WORD y) { f->x = x; f->y = y; }

void fa_vec_show(fa_vecfig *f)
{
    UWORD d = f->dessin;
    /* pixel x de la pose : ancre + x ; en miroir : ancre - 1 - x */
    WORD gx = (WORD)(f->miroir[d] ? f->x - FA_VEC_LARGEUR + FA_VEC_ANCRE : f->x - FA_VEC_ANCRE), hy = (WORD)(f->y - (WORD)f->h + 1);
    f->pg->spr[0] = f->jeu[d][0]; f->pg->spr[1] = f->jeu[d][1];
    f->pd->spr[0] = f->jeu[d][2]; f->pd->spr[1] = f->jeu[d][3];
    fa_pair_move(f->pg, gx, hy);
    fa_pair_move(f->pd, (WORD)(gx + 64), hy);
    fa__spr_pointers();                              /* pris en compte à la trame suivante */
    f->dessin = (UWORD)(d ^ 1);
}

void fa_vec_move(fa_vecfig *f, WORD x, WORD y)
{
    UWORD d = (UWORD)(f->dessin ^ 1);               /* le jeu affiché */
    WORD gx = (WORD)(f->miroir[d] ? x - FA_VEC_LARGEUR + FA_VEC_ANCRE : x - FA_VEC_ANCRE), hy = (WORD)(y - (WORD)f->h + 1);
    f->x = x; f->y = y;
    if (f->pg->spr[0] != f->jeu[d][0]) return;      /* rien n'est encore affiché */
    fa_pair_move(f->pg, gx, hy);
    fa_pair_move(f->pd, (WORD)(gx + 64), hy);
}

void fa_vec_hide(fa_vecfig *f)
{
    fa_pair_hide(f->pg); fa_pair_hide(f->pd);
}
