/*
 * FanouAGA - fa_dpf.c : double champ de jeu, défilement matériel en bandes, dégradé.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Comme fa_screen : une petite liste copper par tampon de PF1 (les 4 pointeurs des
 * plans impairs, puis un saut dans la liste commune), et une liste commune.
 *
 * La liste commune :
 *   - réglages : BPLCON0 en 8 plans + DPF, plans lus en 32 bits, sprites en 64 ;
 *   - DDFSTRT = $28 au lieu de $38 : le matériel lit un bloc de 32 pixels de plus,
 *     à GAUCHE de la fenêtre (caché). C'est ce bloc que le décalage fin fait entrer
 *     dans l'écran ; sans lui, défiler laisserait une bande vide à gauche.
 *     Essayé : en lecture 64 bits, il faut DDFSTRT = $18, et seuls les sprites 0 et 1
 *     restent ; en 32 bits avec $28, les sprites 0 à 5 restent (3 paires) ;
 *   - la palette (ligne $10) ;
 *   - ligne $28 : pointeurs des plans pairs (PF2), décalage de la bande 0 ;
 *   - puis, ligne par ligne : la couleur du fond (dégradé) et les changements de bande.
 *
 * Changer de bande sans réécrire les 4 pointeurs de PF2 : au début de la DERNIÈRE ligne
 * de la bande précédente, BPL2MOD reçoit le modulo normal + l'écart de position entre
 * les deux bandes ; le matériel l'ajoute aux 4 pointeurs à la fin de cette ligne. À la
 * ligne suivante, on remet le modulo normal et on change BPLCON1 (décalage fin).
 *
 * Position d'une bande : x quarts de pixel (0 <= x < 4L). En lecture 32 bits, un
 * pointeur doit être multiple de 4 octets (32 pixels) : on prend le bloc
 * c = ceil(x / 128) et le décalage d = 128 c - x (0 à 127, en quarts de pixel), qui
 * pousse l'image vers la droite. Le premier pixel visible est alors le pixel x/4 + 32.
 */
#include <string.h>
#include "fanouaga.h"
#include "fa_interne.h"

/* 0.17.0 : DEUX MODES dans la même partie (fa_dpf_open2) : par exemple décor fixe pour
 * un secteur, décor qui défile pour un autre. Chaque mode a ses listes copper ; PF1 est
 * commun (384 pixels, marge cachée de 64 dans les deux modes), PF2 aussi (assez grand
 * pour le plus gourmand des deux). fa_dpf_mode() passe de l'un à l'autre à la trame.
 * Les bandes de palette (pal_lignes) marchent maintenant aussi en mode défilement. */

#define FA_COP2LC   0x084
#define FA_COPJMP2  0x08A
#define FA_BPL1PTH  0x0E0
#define FA_SPR0PTH  0x120
#define LIGNE_HAUT  0x2C
#define COLONNE_GAUCHE 0x81
#define LIGNE_PALETTE  0x10
#define LIGNE_PF2      0x28
#define PF1_LARGEUR    352
#define PF1_LARGEUR2   384           /* fa_dpf_open2 : PF1 commun aux deux modes */
#define FETCH          44            /* octets lus par ligne et par plan (352 pixels) */
#define BPLCON3_DPF    0x1020        /* PF2OF = 4 (couleurs 16 à 31), BRDRBLNK */
#define MAX_BPAL 32
#define DDFSTOP_FIXE 0x00B8

typedef struct {
    fa_dpf_conf conf;
    UWORD *liste[2], *commune;
    fa_bitmap pf2;
    UWORD mod2;                          /* modulo normal de PF2 */
    UWORD *ref_ptr2;                     /* les 8 MOVE des pointeurs de PF2 (valeurs) */
    UWORD *ref_con1[FA_DPF_BANDES];      /* valeur de BPLCON1 au début de chaque bande */
    UWORD *ref_mod[FA_DPF_BANDES];       /* BPL2MOD sur la dernière ligne avant la bande b (b >= 1) */
    UWORD *ref_ligne[320];               /* adresse de la valeur COLOR00 de chaque ligne */
    UWORD *ref_bpal[MAX_BPAL];           /* 15 valeurs COLORxx (17 à 31) par bande de palette */
    UWORD nbpal;
    UWORD fetch;                         /* octets lus par ligne et par plan */
    UWORD marge;                         /* décalage du pointeur de PF1 (octets) */
    ULONG periode;                       /* 4 x L, en quarts de pixel */
    UWORD *zpal, *zspr, *zbank;          /* palette, pointeurs des sprites, BPLCON4 dans la liste */
} mode_t;

static fa_bitmap pf1[2];
static mode_t modes[2], *M = &modes[0];
static UWORD nmodes;
static int devant, ouvert;
static ULONG pos[FA_DPF_BANDES];

static UWORD con1_pf2(UWORD d)            /* décalage fin de PF2 (0..255 quarts) dans BPLCON1, PF1 = 0 */
{
    return (UWORD)((((d >> 6) & 3) << 14) | ((d & 3) << 12) | (((d >> 2) & 15) << 4));
}

static int conf_ok(const fa_dpf_conf *cf)
{
    if (!cf || cf->hauteur < 8 || cf->hauteur > 300 || cf->nbandes < 1 || cf->nbandes > FA_DPF_BANDES) return 0;
    if (cf->pf2_largeur < 32 || (cf->pf2_largeur & 31)) return 0;
    return 1;
}

/* 0.24.0 : en mode fixe, PF2 peut être plus haut que l'écran (pf2_hauteur) : il défile alors VERTICALEMENT */
static UWORD haut_pf2(const fa_dpf_conf *cf)
{
    return (UWORD)(cf->fixe && cf->pf2_hauteur > cf->hauteur ? cf->pf2_hauteur : cf->hauteur);
}

static ULONG taille_pf2(const fa_dpf_conf *cf)
{
    return (ULONG)((cf->pf2_largeur + (cf->fixe ? 0 : PF1_LARGEUR)) / 8) * 4 * haut_pf2(cf);
}

/* les listes copper d'un mode ; PF1 doit être prêt (largeur l1), pf2mem alloué */
static int construire(mode_t *m, const fa_dpf_conf *cf, UBYTE *pf2mem, UWORD l1)
{
    UWORD rb2, mots, i, p, y, b, ligne;
    fa_cop_t c;

    memset(m, 0, sizeof(*m));
    m->conf = *cf;
    m->conf.bande[0] = 0;
    if (m->conf.fixe) m->conf.nbandes = 1;
    m->fetch = m->conf.fixe ? FA_DPF_LARGEUR / 8 : FETCH;
    /* le premier pixel visible de PF1 : à x = l1 - 320 ; le matériel lit 32 pixels de plus à
       gauche en mode défilement */
    m->marge = (UWORD)((l1 - FA_DPF_LARGEUR - (m->conf.fixe ? 0 : 32)) / 8);

    rb2 = (UWORD)((m->conf.pf2_largeur + (m->conf.fixe ? 0 : PF1_LARGEUR)) / 8);
    m->pf2.planes = pf2mem;
    m->pf2.width = (UWORD)(rb2 * 8);
    m->pf2.height = haut_pf2(&m->conf);
    m->pf2.depth = 4;
    m->pf2.rowbytes = rb2;
    m->pf2.modulo = (UWORD)(rb2 * 4);
    m->mod2 = (UWORD)(rb2 * 4 - m->fetch);
    m->periode = (ULONG)m->conf.pf2_largeur * 4;

    /* listes des tampons : 4 pointeurs (plans 1, 3, 5, 7) + le saut */
    for (i = 0; i < 2; i++) {
        m->liste[i] = fa_cop_alloc(4 * 4 + 4 + 2);
        if (!m->liste[i]) return 0;
        fa_cop_begin(&c, m->liste[i], 4 * 4 + 4 + 2);
        for (p = 0; p < 4; p++) {
            ULONG a = (ULONG)(pf1[i].planes + m->marge + p * pf1[i].rowbytes);
            fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 8), (UWORD)(a >> 16));
            fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 8 + 2), (UWORD)(a & 0xffff));
        }
        fa_cop_move(&c, FA_COPJMP2, 0);
        fa_cop_end(&c);
    }

    /* liste commune */
    m->nbpal = (UWORD)(m->conf.pal_lignes ? (m->conf.hauteur + m->conf.pal_lignes - 1) / m->conf.pal_lignes : 1);
    if (m->nbpal > MAX_BPAL) m->nbpal = MAX_BPAL;
    mots = (UWORD)(120 + fa__pal_words(256) + m->conf.hauteur * 4 + m->conf.nbandes * 12 + m->nbpal * 34);
    m->commune = fa_cop_alloc(mots);
    if (!m->commune) return 0;
    fa_cop_begin(&c, m->commune, mots);
    {
        UWORD *ps = c.pos;
        for (i = 0; i < 16; i++) fa_cop_move(&c, (UWORD)(FA_SPR0PTH + i * 2), 0);
        fa__spr_pointers_at(ps);
        m->zspr = ps;
    }
    fa_cop_move(&c, FA_FMODE, m->conf.fixe ? 0x000F : 0x000D);   /* plans en 64 (fixe) ou 32 bits, sprites en 64 */
    fa_cop_move(&c, FA_BPLCON0, 0x0611);           /* 8 plans (BPU3), DPF, COLOR, ECSENA */
    fa_cop_move(&c, FA_BPLCON1, 0x0000);
    fa_cop_move(&c, FA_BPLCON2, 0x0224);           /* PF1 devant PF2, sprites devant tout ; KILLEHB */
    m->zbank = fa_cop_move_ref(&c, FA_BPLCON4, 0x00FF);
    fa__spr_bank_at(m->zbank);
    fa_cop_move(&c, FA_DIWSTRT, (UWORD)((LIGNE_HAUT << 8) | COLONNE_GAUCHE));
    fa_cop_move(&c, FA_DIWSTOP, (UWORD)((((LIGNE_HAUT + m->conf.hauteur) & 0xff) << 8) | ((COLONNE_GAUCHE + FA_DPF_LARGEUR) & 0xff)));
    fa_cop_move(&c, FA_DDFSTRT, m->conf.fixe ? 0x0038 : 0x0028);
    fa_cop_move(&c, FA_DDFSTOP, m->conf.fixe ? DDFSTOP_FIXE : 0x00C8);
    fa_cop_move(&c, FA_BPL1MOD, (UWORD)(pf1[0].modulo - m->fetch));
    fa_cop_move(&c, FA_BPL2MOD, m->mod2);
    fa_cop_wait(&c, LIGNE_PALETTE);
    fa__pal_build(c.pos, 256);
    m->zpal = c.pos;
    c.pos += fa__pal_words(256);
    fa_cop_move(&c, FA_BPLCON3, BPLCON3_DPF);
    fa_cop_wait(&c, LIGNE_PF2);
    m->ref_ptr2 = c.pos;
    for (p = 0; p < 4; p++) {
        fa_cop_move(&c, (UWORD)(FA_BPL1PTH + 4 + p * 8), 0);
        fa_cop_move(&c, (UWORD)(FA_BPL1PTH + 4 + p * 8 + 2), 0);
    }
    m->ref_con1[0] = fa_cop_move_ref(&c, FA_BPLCON1, 0);

    /* ligne par ligne : seulement là où il se passe quelque chose */
    for (y = 0; y < m->conf.hauteur; y++) {
        int attendu = 0;
        ligne = (UWORD)(LIGNE_HAUT + y);
        /* bande de palette de PF2 : ses 15 couleurs, écrites à la fin de la ligne d'avant
           (pendant le retour du faisceau, hors de l'image) */
        if (m->nbpal > 1 && y > 0 && y % m->conf.pal_lignes == 0 && y / m->conf.pal_lignes < m->nbpal) {
            fa_cop_wait_x(&c, (UWORD)(ligne - 1), 0xDE);
            m->ref_bpal[y / m->conf.pal_lignes] = c.pos + 1;
            for (i = 1; i < 16; i++) fa_cop_move(&c, (UWORD)(FA_COLOR00 + (FA_DPF_PF2 + i) * 2), 0);
        }
        if (m->conf.degrade) {
            fa_cop_wait(&c, ligne); attendu = 1;
            m->ref_ligne[y] = fa_cop_move_ref(&c, FA_COLOR00, 0);
        }
        for (b = 1; b < m->conf.nbandes; b++) {
            if (m->conf.bande[b] == y + 1) {          /* dernière ligne de la bande précédente */
                if (!attendu) { fa_cop_wait(&c, ligne); attendu = 1; }
                m->ref_mod[b] = fa_cop_move_ref(&c, FA_BPL2MOD, m->mod2);
            }
            if (m->conf.bande[b] == y) {              /* première ligne de la bande b */
                if (!attendu) { fa_cop_wait(&c, ligne); attendu = 1; }
                fa_cop_move(&c, FA_BPL2MOD, m->mod2);
                m->ref_con1[b] = fa_cop_move_ref(&c, FA_BPLCON1, 0);
            }
        }
    }
    fa_cop_end(&c);
    return !c.deborde;
}

static int alloc_pf1(UWORD l1, UWORD hauteur)
{
    UWORD i;
    ULONG t1 = (ULONG)(l1 / 8) * 4 * hauteur;
    UBYTE *mem = (UBYTE *)fa_alloc_chip(t1 * 2);
    if (!mem) return 0;
    for (i = 0; i < 2; i++) {
        pf1[i].planes = mem + t1 * i;
        pf1[i].width = l1;
        pf1[i].height = hauteur;
        pf1[i].depth = 4;
        pf1[i].rowbytes = (UWORD)(l1 / 8);
        pf1[i].modulo = (UWORD)((l1 / 8) * 4);
    }
    return 1;
}

/* les zones partagées avec fa_palette et fa_screen (palette, sprites) : celles du mode k ;
   les couleurs, les sprites et la banque des sprites y sont recopiés */
static void utiliser(UWORD k, UWORD *ancien_bank)
{
    M = &modes[k];
    if (ancien_bank && M->zbank != ancien_bank) *M->zbank = *ancien_bank;
    fa__spr_bank_at(M->zbank);
    fa__spr_pointers_at(M->zspr);
    fa__pal_use(M->zpal, 256);
}

int fa_dpf_open(const fa_dpf_conf *cf)
{
    UBYTE *mem;
    UWORD l1;
    if (!conf_ok(cf)) return 0;
    /* comme avant 0.17 : PF1 de 384 (fixe, marge 64) ou 352 (défilement, marge 32) */
    l1 = cf->fixe ? FA_DPF_LARGEUR + FA_DPF_MARGE_FIXE : PF1_LARGEUR;
    if (!alloc_pf1(l1, cf->hauteur)) return 0;
    mem = (UBYTE *)fa_alloc_chip(taille_pf2(cf));
    if (!mem || !construire(&modes[0], cf, mem, l1)) return 0;
    nmodes = 1; M = &modes[0];
    memset(pos, 0, sizeof(pos));
    devant = 0;
    ouvert = 1;
    return 1;
}

int fa_dpf_open2(const fa_dpf_conf *a, const fa_dpf_conf *b)
{
    UBYTE *mem;
    ULONG ta, tb;
    if (!conf_ok(a) || !conf_ok(b) || a->hauteur != b->hauteur) return 0;
    if (!alloc_pf1(PF1_LARGEUR2, a->hauteur)) return 0;
    ta = taille_pf2(a); tb = taille_pf2(b);
    mem = (UBYTE *)fa_alloc_chip(ta > tb ? ta : tb);
    if (!mem || !construire(&modes[0], a, mem, PF1_LARGEUR2) || !construire(&modes[1], b, mem, PF1_LARGEUR2)) return 0;
    nmodes = 2;
    utiliser(0, NULL);
    memset(pos, 0, sizeof(pos));
    devant = 0;
    ouvert = 1;
    return 1;
}

/* écrit dans la liste commune du mode courant les pointeurs de PF2, les modulos et les décalages */
static void appliquer(void)
{
    UWORD b, p, d, cprec = 0;
    if (M->conf.fixe) {
        /* défilement vertical : on montre PF2 à partir de la ligne y (pos[0], en lignes) */
        ULONG y = pos[0], ymax = (ULONG)(M->pf2.height - M->conf.hauteur);
        if (y > ymax) y = ymax;
        for (p = 0; p < 4; p++) {
            ULONG a = (ULONG)(M->pf2.planes + y * M->pf2.modulo + p * M->pf2.rowbytes);
            M->ref_ptr2[p * 4 + 1] = (UWORD)(a >> 16);
            M->ref_ptr2[p * 4 + 3] = (UWORD)(a & 0xffff);
        }
        return;
    }
    for (b = 0; b < M->conf.nbandes; b++) {
        ULONG x = pos[b] % M->periode;
        UWORD cb = (UWORD)((x + 127) >> 7);        /* bloc de 32 pixels */
        d = (UWORD)(((ULONG)cb << 7) - x);         /* 0..127 quarts de pixel */
        if (b == 0) {
            for (p = 0; p < 4; p++) {
                ULONG a = (ULONG)(M->pf2.planes + (ULONG)cb * 4 + p * M->pf2.rowbytes);
                M->ref_ptr2[p * 4 + 1] = (UWORD)(a >> 16);
                M->ref_ptr2[p * 4 + 3] = (UWORD)(a & 0xffff);
            }
        } else if (M->ref_mod[b]) {
            *M->ref_mod[b] = (UWORD)(M->mod2 + ((WORD)cb - (WORD)cprec) * 4);
        }
        if (M->ref_con1[b]) *M->ref_con1[b] = con1_pf2(d);
        cprec = cb;
    }
}

void fa_dpf_show(void)
{
    if (!ouvert) return;
    fa_wait_vbl();                                 /* 0.16.2 : on change de liste à la trame */
    appliquer();
    FA_REG32(FA_COP2LC) = (ULONG)M->commune;
    fa_set_copper(M->liste[devant]);
    FA_REG(FA_DMACON) = FA_DMA_SET | FA_DMA_MASTER | FA_DMA_RASTER | FA_DMA_COPPER | FA_DMA_SPRITE;
}

void fa_dpf_swap(void)
{
    devant ^= 1;
    FA_REG32(FA_COP1LC) = (ULONG)M->liste[devant];   /* pris en compte à la prochaine trame */
    fa_wait_vbl();
    appliquer();                                   /* avant la ligne $28, où le copper les lit */
}

void fa_dpf_mode(UWORD k)
{
    if (!ouvert || k >= nmodes || M == &modes[k]) return;
    fa_wait_vbl();
    utiliser(k, M->zbank);
    memset(pos, 0, sizeof(pos));
    appliquer();
    FA_REG32(FA_COP2LC) = (ULONG)M->commune;
    FA_REG32(FA_COP1LC) = (ULONG)M->liste[devant];   /* la trame suivante est dans le nouveau mode */
}

UWORD fa_dpf_current(void) { return (UWORD)(M - modes); }

fa_bitmap *fa_dpf_back(void)  { return &pf1[devant ^ 1]; }
fa_bitmap *fa_dpf_front(void) { return &pf1[devant]; }
fa_bitmap *fa_dpf_pf2(void)   { return &M->pf2; }
UWORD      fa_dpf_buffer(void) { return (UWORD)(devant ^ 1); }

void fa_scroll_set(UWORD bande, ULONG x)
{
    if (bande < FA_DPF_BANDES) pos[bande] = x;
}

ULONG fa_scroll_get(UWORD bande) { return bande < FA_DPF_BANDES ? pos[bande] : 0; }

static UWORD rgb12(ULONG rgb)
{
    return (UWORD)((((rgb >> 20) & 15) << 8) | (((rgb >> 12) & 15) << 4) | ((rgb >> 4) & 15));
}

void fa_raster_color(UWORD ligne, ULONG rgb)
{
    UWORD k;
    if (ligne >= 320) return;
    /* les deux modes : le dégradé suit quel que soit le mode montré ensuite */
    for (k = 0; k < nmodes; k++)
        if (modes[k].ref_ligne[ligne]) *modes[k].ref_ligne[ligne] = rgb12(rgb);
}

void fa_dpf_band_color(UWORD b, UWORD i, ULONG rgb)
{
    if (b >= M->nbpal || !M->ref_bpal[b] || i < 1 || i > 15) return;
    M->ref_bpal[b][(i - 1) * 2] = rgb12(rgb);
}

UWORD fa_dpf_bands(void) { return M->nbpal; }

void fa__dpf_oublier(void)
{
    ouvert = 0;
    devant = 0;
    nmodes = 0;
    memset(modes, 0, sizeof(modes));
    M = &modes[0];
}
