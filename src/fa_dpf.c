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

#define FA_COP2LC   0x084
#define FA_COPJMP2  0x08A
#define FA_BPL1PTH  0x0E0
#define FA_SPR0PTH  0x120
#define LIGNE_HAUT  0x2C
#define COLONNE_GAUCHE 0x81
#define LIGNE_PALETTE  0x10
#define LIGNE_PF2      0x28
#define PF1_LARGEUR    352
#define FETCH          44            /* octets lus par ligne et par plan (352 pixels) */
#define BPLCON3_DPF    0x1020        /* PF2OF = 4 (couleurs 16 à 31), BRDRBLNK */

static fa_bitmap pf1[2], pf2;
static UWORD *liste[2], *commune;
static int devant, ouvert;
static fa_dpf_conf conf;
static UWORD mod2;                       /* modulo normal de PF2 */
static UWORD *ref_ptr2;                  /* les 8 MOVE des pointeurs de PF2 (valeurs) */
static UWORD *ref_con1[FA_DPF_BANDES];   /* valeur de BPLCON1 au début de chaque bande */
static UWORD *ref_mod[FA_DPF_BANDES];    /* BPL2MOD sur la dernière ligne avant la bande b (b >= 1) */
static UWORD *ref_coul;                  /* 1re valeur COLOR00 du dégradé ; ref_coul_pas mots plus loin la suivante */
static UWORD *ref_ligne[320];            /* adresse de la valeur COLOR00 de chaque ligne */
static ULONG pos[FA_DPF_BANDES];
#define MAX_BPAL 32
static UWORD *ref_bpal[MAX_BPAL];         /* 15 valeurs COLORxx (17 à 31) par bande de palette */
static UWORD nbpal;
static UWORD fetch, marge;                /* octets lus par ligne et par plan, marge cachée de PF1 (octets) */
#define DDFSTOP_FIXE 0x00B8
static ULONG periode;                    /* 4 x L, en quarts de pixel */

static UWORD con1_pf2(UWORD d)            /* décalage fin de PF2 (0..255 quarts) dans BPLCON1, PF1 = 0 */
{
    return (UWORD)((((d >> 6) & 3) << 14) | ((d & 3) << 12) | (((d >> 2) & 15) << 4));
}

int fa_dpf_open(const fa_dpf_conf *cf)
{
    UWORD rb2, mots, i, p, y, b, ligne;
    ULONG t1, t2;
    UBYTE *mem;
    fa_cop_t c;

    if (!cf || cf->hauteur < 8 || cf->hauteur > 300 || cf->nbandes < 1 || cf->nbandes > FA_DPF_BANDES) return 0;
    if (cf->pf2_largeur < 32 || (cf->pf2_largeur & 31)) return 0;
    conf = *cf;
    conf.bande[0] = 0;
    {
        UWORD l1 = conf.fixe ? FA_DPF_LARGEUR + FA_DPF_MARGE_FIXE : PF1_LARGEUR;
        fetch = conf.fixe ? FA_DPF_LARGEUR / 8 : FETCH;
        marge = conf.fixe ? FA_DPF_MARGE_FIXE / 8 : 0;
        if (conf.fixe) conf.nbandes = 1;
        /* PF1 : deux tampons, 4 plans entrelacés */
        t1 = (ULONG)(l1 / 8) * 4 * conf.hauteur;
        mem = (UBYTE *)fa_alloc_chip(t1 * 2);
        if (!mem) return 0;
        for (i = 0; i < 2; i++) {
            pf1[i].planes = mem + t1 * i;
            pf1[i].width = l1;
            pf1[i].height = conf.hauteur;
            pf1[i].depth = 4;
            pf1[i].rowbytes = (UWORD)(l1 / 8);
            pf1[i].modulo = (UWORD)((l1 / 8) * 4);
        }
    }
    /* PF2 : L + 352 pixels (défilement), ou L (fixe) */
    rb2 = (UWORD)((conf.pf2_largeur + (conf.fixe ? 0 : PF1_LARGEUR)) / 8);
    t2 = (ULONG)rb2 * 4 * conf.hauteur;
    pf2.planes = (UBYTE *)fa_alloc_chip(t2);
    if (!pf2.planes) return 0;
    pf2.width = (UWORD)(rb2 * 8);
    pf2.height = conf.hauteur;
    pf2.depth = 4;
    pf2.rowbytes = rb2;
    pf2.modulo = (UWORD)(rb2 * 4);
    mod2 = (UWORD)(rb2 * 4 - fetch);
    periode = (ULONG)conf.pf2_largeur * 4;

    /* listes des tampons : 4 pointeurs (plans 1, 3, 5, 7) + le saut */
    for (i = 0; i < 2; i++) {
        liste[i] = fa_cop_alloc(4 * 4 + 4 + 2);
        if (!liste[i]) return 0;
        fa_cop_begin(&c, liste[i], 4 * 4 + 4 + 2);
        for (p = 0; p < 4; p++) {
            ULONG a = (ULONG)(pf1[i].planes + marge + p * pf1[i].rowbytes);
            fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 8), (UWORD)(a >> 16));
            fa_cop_move(&c, (UWORD)(FA_BPL1PTH + p * 8 + 2), (UWORD)(a & 0xffff));
        }
        fa_cop_move(&c, FA_COPJMP2, 0);
        fa_cop_end(&c);
    }

    /* liste commune */
    nbpal = (UWORD)(conf.fixe && conf.pal_lignes ? (conf.hauteur + conf.pal_lignes - 1) / conf.pal_lignes : 1);
    if (nbpal > MAX_BPAL) nbpal = MAX_BPAL;
    mots = (UWORD)(120 + fa__pal_words(256) + conf.hauteur * 4 + conf.nbandes * 12 + nbpal * 34);
    commune = fa_cop_alloc(mots);
    if (!commune) return 0;
    fa_cop_begin(&c, commune, mots);
    {
        UWORD *ps = c.pos;
        for (i = 0; i < 16; i++) fa_cop_move(&c, (UWORD)(FA_SPR0PTH + i * 2), 0);
        fa__spr_pointers_at(ps);
    }
    fa_cop_move(&c, FA_FMODE, conf.fixe ? 0x000F : 0x000D);   /* plans en 64 (fixe) ou 32 bits, sprites en 64 */
    fa_cop_move(&c, FA_BPLCON0, 0x0611);           /* 8 plans (BPU3), DPF, COLOR, ECSENA */
    fa_cop_move(&c, FA_BPLCON1, 0x0000);
    fa_cop_move(&c, FA_BPLCON2, 0x0224);           /* PF1 devant PF2, sprites devant tout ; KILLEHB */
    fa__spr_bank_at(fa_cop_move_ref(&c, FA_BPLCON4, 0x00FF));
    fa_cop_move(&c, FA_DIWSTRT, (UWORD)((LIGNE_HAUT << 8) | COLONNE_GAUCHE));
    fa_cop_move(&c, FA_DIWSTOP, (UWORD)((((LIGNE_HAUT + conf.hauteur) & 0xff) << 8) | ((COLONNE_GAUCHE + FA_DPF_LARGEUR) & 0xff)));
    fa_cop_move(&c, FA_DDFSTRT, conf.fixe ? 0x0038 : 0x0028);
    fa_cop_move(&c, FA_DDFSTOP, conf.fixe ? DDFSTOP_FIXE : 0x00C8);
    fa_cop_move(&c, FA_BPL1MOD, (UWORD)(pf1[0].modulo - fetch));
    fa_cop_move(&c, FA_BPL2MOD, mod2);
    fa_cop_wait(&c, LIGNE_PALETTE);
    fa__pal_build(c.pos, 256);
    c.pos += fa__pal_words(256);
    fa_cop_move(&c, FA_BPLCON3, BPLCON3_DPF);
    fa_cop_wait(&c, LIGNE_PF2);
    ref_ptr2 = c.pos;
    for (p = 0; p < 4; p++) {
        fa_cop_move(&c, (UWORD)(FA_BPL1PTH + 4 + p * 8), 0);
        fa_cop_move(&c, (UWORD)(FA_BPL1PTH + 4 + p * 8 + 2), 0);
    }
    ref_con1[0] = fa_cop_move_ref(&c, FA_BPLCON1, 0);
    for (b = 1; b < FA_DPF_BANDES; b++) ref_con1[b] = ref_mod[b] = NULL;
    ref_coul = NULL;
    memset(ref_ligne, 0, sizeof(ref_ligne));

    /* ligne par ligne : seulement là où il se passe quelque chose */
    for (b = 0; b < MAX_BPAL; b++) ref_bpal[b] = NULL;
    for (y = 0; y < conf.hauteur; y++) {
        int attendu = 0;
        ligne = (UWORD)(LIGNE_HAUT + y);
        /* bande de palette de PF2 : ses 15 couleurs, écrites à la fin de la ligne d'avant
           (pendant le retour du faisceau, hors de l'image) */
        if (nbpal > 1 && y > 0 && y % conf.pal_lignes == 0 && y / conf.pal_lignes < nbpal) {
            fa_cop_wait_x(&c, (UWORD)(ligne - 1), 0xDE);
            ref_bpal[y / conf.pal_lignes] = c.pos + 1;
            for (i = 1; i < 16; i++) fa_cop_move(&c, (UWORD)(FA_COLOR00 + (FA_DPF_PF2 + i) * 2), 0);
        }
        if (conf.degrade) {
            fa_cop_wait(&c, ligne); attendu = 1;
            ref_ligne[y] = fa_cop_move_ref(&c, FA_COLOR00, 0);
        }
        for (b = 1; b < conf.nbandes; b++) {
            if (conf.bande[b] == y + 1) {          /* dernière ligne de la bande précédente */
                if (!attendu) { fa_cop_wait(&c, ligne); attendu = 1; }
                ref_mod[b] = fa_cop_move_ref(&c, FA_BPL2MOD, mod2);
            }
            if (conf.bande[b] == y) {              /* première ligne de la bande b */
                if (!attendu) { fa_cop_wait(&c, ligne); attendu = 1; }
                fa_cop_move(&c, FA_BPL2MOD, mod2);
                ref_con1[b] = fa_cop_move_ref(&c, FA_BPLCON1, 0);
            }
        }
    }
    fa_cop_end(&c);
    if (c.deborde) return 0;
    for (b = 0; b < FA_DPF_BANDES; b++) pos[b] = 0;
    devant = 0;
    ouvert = 1;
    return 1;
}

/* écrit dans la liste commune les pointeurs de PF2, les modulos et les décalages */
static void appliquer(void)
{
    UWORD b, p, d, cprec = 0;
    if (conf.fixe) {
        for (p = 0; p < 4; p++) {
            ULONG a = (ULONG)(pf2.planes + p * pf2.rowbytes);
            ref_ptr2[p * 4 + 1] = (UWORD)(a >> 16);
            ref_ptr2[p * 4 + 3] = (UWORD)(a & 0xffff);
        }
        return;
    }
    for (b = 0; b < conf.nbandes; b++) {
        ULONG x = pos[b] % periode;
        UWORD cb = (UWORD)((x + 127) >> 7);        /* bloc de 32 pixels */
        d = (UWORD)(((ULONG)cb << 7) - x);         /* 0..127 quarts de pixel */
        if (b == 0) {
            for (p = 0; p < 4; p++) {
                ULONG a = (ULONG)(pf2.planes + (ULONG)cb * 4 + p * pf2.rowbytes);
                ref_ptr2[p * 4 + 1] = (UWORD)(a >> 16);
                ref_ptr2[p * 4 + 3] = (UWORD)(a & 0xffff);
            }
        } else if (ref_mod[b]) {
            *ref_mod[b] = (UWORD)(mod2 + ((WORD)cb - (WORD)cprec) * 4);
        }
        if (ref_con1[b]) *ref_con1[b] = con1_pf2(d);
        cprec = cb;
    }
}

void fa_dpf_show(void)
{
    if (!ouvert) return;
    appliquer();
    FA_REG32(FA_COP2LC) = (ULONG)commune;
    fa_set_copper(liste[devant]);
    FA_REG(FA_DMACON) = FA_DMA_SET | FA_DMA_MASTER | FA_DMA_RASTER | FA_DMA_COPPER | FA_DMA_SPRITE;
}

void fa_dpf_swap(void)
{
    devant ^= 1;
    FA_REG32(FA_COP1LC) = (ULONG)liste[devant];   /* pris en compte à la prochaine trame */
    fa_wait_vbl();
    appliquer();                                   /* avant la ligne $28, où le copper les lit */
}

fa_bitmap *fa_dpf_back(void)  { return &pf1[devant ^ 1]; }
fa_bitmap *fa_dpf_front(void) { return &pf1[devant]; }
fa_bitmap *fa_dpf_pf2(void)   { return &pf2; }
UWORD      fa_dpf_buffer(void) { return (UWORD)(devant ^ 1); }

void fa_scroll_set(UWORD bande, ULONG x)
{
    if (bande < FA_DPF_BANDES) pos[bande] = x;
}

ULONG fa_scroll_get(UWORD bande) { return bande < FA_DPF_BANDES ? pos[bande] : 0; }

void fa_raster_color(UWORD ligne, ULONG rgb)
{
    if (ligne >= 320 || !ref_ligne[ligne]) return;
    *ref_ligne[ligne] = (UWORD)((((rgb >> 20) & 15) << 8) | (((rgb >> 12) & 15) << 4) | ((rgb >> 4) & 15));
}

void fa_dpf_band_color(UWORD b, UWORD i, ULONG rgb)
{
    if (b >= nbpal || !ref_bpal[b] || i < 1 || i > 15) return;
    ref_bpal[b][(i - 1) * 2] = (UWORD)((((rgb >> 20) & 15) << 8) | (((rgb >> 12) & 15) << 4) | ((rgb >> 4) & 15));
}

UWORD fa_dpf_bands(void) { return nbpal; }

void fa__dpf_oublier(void)
{
    ouvert = 0;
    devant = 0;
    liste[0] = liste[1] = commune = NULL;
    ref_ptr2 = ref_coul = NULL;
    memset(ref_ligne, 0, sizeof(ref_ligne));
}
