/*
 * FanouAGA - fa_blit.c : le blitter.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Les registres de taille d'Agnus ECS/AGA (BLTSIZV, BLTSIZH) permettent jusqu'à
 * 32 768 lignes par opération : un écran 256 lignes x 8 plans (2 048 lignes
 * entrelacées) passe en une seule opération.
 */
#include <stdio.h>
#include <string.h>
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

void fa__bobs_drain(void);                           /* fa_bobs.c : la file des BOBs */

void fa__blit_attente(void)                         /* le blitter seul, sans la file */
{
    (void)FA_REG(FA_DMACONR);                       /* première lecture : bug d'Agnus */
    while (FA_REG(FA_DMACONR) & FA_DMA_BLTBUSY) ;
}

void fa_blit_wait(void)
{
    fa__bobs_drain();                               /* d'abord les BOBs en attente */
    fa__blit_attente();
}

static void lancer(UWORD lignes, UWORD mots)
{
    FA_REG(BLTSIZV) = lignes;                       /* d'abord la hauteur ...         */
    FA_REG(BLTSIZH) = mots;                         /* ... écrire la largeur démarre  */
}

void fa_blit_clear(fa_bitmap *bm)
{
    fa_blit_wait();
    FA_REG(BLTCON0) = 0x0100;                       /* D seul, minterm 0 : des zéros */
    FA_REG(BLTCON1) = 0;
    FA_REG32(BLTDPT) = (ULONG)bm->planes;
    FA_REG(BLTDMOD) = 0;
    lancer((UWORD)(bm->height * bm->depth), (UWORD)(bm->rowbytes / 2));
}

void fa_blit_copy_rect(fa_bitmap *dest, const fa_bitmap *src, const fa_rect *r)
{
    ULONG decal;
    WORD x = r->x, y = r->y, h = (WORD)r->height, w = (WORD)r->words;
    if (!w || !h) return;
    if (x < 0) { w += (WORD)(x / 16); x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x / 16 + w > dest->rowbytes / 2) w = (WORD)(dest->rowbytes / 2 - x / 16);
    if (y + h > (WORD)dest->height) h = (WORD)(dest->height - y);
    if (w <= 0 || h <= 0) return;
    decal = (ULONG)y * dest->modulo + (ULONG)(x >> 4) * 2;
    fa_blit_wait();
    FA_REG(BLTCON0) = 0x09F0;                       /* A et D, D = A */
    FA_REG(BLTCON1) = 0;
    FA_REG(BLTAFWM) = 0xFFFF;
    FA_REG(BLTALWM) = 0xFFFF;
    FA_REG32(BLTAPT) = (ULONG)(src->planes + decal);
    FA_REG32(BLTDPT) = (ULONG)(dest->planes + decal);
    FA_REG(BLTAMOD) = (UWORD)(src->rowbytes - w * 2);
    FA_REG(BLTDMOD) = (UWORD)(dest->rowbytes - w * 2);
    lancer((UWORD)(h * dest->depth), (UWORD)w);
}

void fa_blit_copy(fa_bitmap *dest, const fa_bitmap *src)
{
    fa_blit_wait();
    FA_REG(BLTCON0) = 0x09F0;
    FA_REG(BLTCON1) = 0;
    FA_REG(BLTAFWM) = 0xFFFF;
    FA_REG(BLTALWM) = 0xFFFF;
    FA_REG32(BLTAPT) = (ULONG)src->planes;
    FA_REG32(BLTDPT) = (ULONG)dest->planes;
    FA_REG(BLTAMOD) = 0;
    FA_REG(BLTDMOD) = 0;
    lancer((UWORD)(dest->height * dest->depth), (UWORD)(dest->rowbytes / 2));
}

void fa_bob_draw(fa_bitmap *dest, const fa_bob *bob, WORD x, WORD y, fa_rect *zone)
{
    WORD gauche = (WORD)(x - bob->ax), haut = (WORD)(y - bob->ay);
    WORD h = (WORD)bob->height, saut = 0;
    UWORD decalage, mots = (UWORD)(bob->words + 1);
    UWORD ligne_src = (UWORD)(bob->words * 2);       /* octets d'une ligne d'un plan */
    UWORD coupe = 0;                                 /* mots coupés à droite */
    ULONG d, s;

    if (zone) zone->words = zone->height = 0;
    /* Écrêtage vertical ; horizontalement, le BOB est seulement gardé dans l'écran. */
    if (haut < 0) { saut = (WORD)-haut; h += haut; haut = 0; }
    if (haut + h > (WORD)dest->height) h = (WORD)(dest->height - haut);
    if (gauche < 0) gauche = 0;
    if (h <= 0 || gauche >= (WORD)dest->width) return;
    /* Écrêtage à droite (0.7.0) : on ne copie que les mots qui sont dans l'écran ; la
       source saute le reste de sa ligne (modulo), et son dernier mot lu n'est plus masqué. */
    if ((WORD)((gauche >> 4) + mots) > (WORD)(dest->width >> 4)) {
        coupe = (UWORD)((gauche >> 4) + mots - (dest->width >> 4));
        mots = (UWORD)(mots - coupe);
    }

    decalage = (UWORD)(gauche & 15);
    d = (ULONG)haut * dest->modulo + (ULONG)(gauche >> 4) * 2;
    s = (ULONG)saut * ligne_src * dest->depth;

    fa_blit_wait();
    /* A = masque, B = image, C = fond (l'écran), D = écran.
       Les deux sources sont décalées du même nombre de pixels ; on lit un mot de
       plus par ligne (modulo -2) et le dernier mot du masque est forcé à 0. */
    FA_REG(BLTCON0) = (UWORD)((decalage << 12) | 0x0FCA);
    FA_REG(BLTCON1) = (UWORD)(decalage << 12);
    FA_REG(BLTAFWM) = 0xFFFF;
    FA_REG(BLTALWM) = coupe ? 0xFFFF : 0x0000;
    FA_REG32(BLTAPT) = (ULONG)(bob->mask + s);
    FA_REG32(BLTBPT) = (ULONG)(bob->data + s);
    FA_REG32(BLTCPT) = (ULONG)(dest->planes + d);
    FA_REG32(BLTDPT) = (ULONG)(dest->planes + d);
    FA_REG(BLTAMOD) = (UWORD)(coupe * 2 - 2);
    FA_REG(BLTBMOD) = (UWORD)(coupe * 2 - 2);
    FA_REG(BLTCMOD) = (UWORD)(dest->rowbytes - mots * 2);
    FA_REG(BLTDMOD) = (UWORD)(dest->rowbytes - mots * 2);
    lancer((UWORD)(h * dest->depth), mots);

    if (zone) {
        zone->x = (WORD)(gauche & ~15);
        zone->y = haut;
        zone->words = mots;
        zone->height = (UWORD)h;
    }
}

/* Fichier FABO (gros-boutiste) : 'FABO', version 1, nombre d'images, plans,
   puis pour chaque image : largeur, hauteur, mots, ax, ay (5 mots), puis les données
   de chaque image à la suite (image puis masque, chacun mots*2*hauteur*plans octets). */
static UWORD mot(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

fa_bobset *fa_bobset_load(const char *nom)
{
    ULONG taille, pos;
    UBYTE *f = (UBYTE *)fa_load(nom, FA_MEM_CHIP, &taille);
    fa_bobset *bs;
    UWORD i;
    if (!f) return NULL;
    if (taille < 10 || memcmp(f, "FABO", 4) != 0 || mot(f + 4) != 1) {
        printf("FanouAGA : %s n'est pas un fichier FABO version 1\n", nom);
        return NULL;
    }
    bs = (fa_bobset *)fa_alloc(sizeof(fa_bobset));
    if (!bs) return NULL;
    bs->count = mot(f + 6);
    bs->depth = mot(f + 8);
    bs->frames = (fa_bob *)fa_alloc(sizeof(fa_bob) * bs->count);
    if (!bs->frames) return NULL;
    pos = 10 + (ULONG)bs->count * 10;
    pos = (pos + 7) & ~7UL;
    for (i = 0; i < bs->count; i++) {
        fa_bob *b = &bs->frames[i];
        const UBYTE *e = f + 10 + i * 10;
        ULONG octets;
        b->width = mot(e);
        b->height = mot(e + 2);
        b->words = mot(e + 4);
        b->ax = (WORD)mot(e + 6);
        b->ay = (WORD)mot(e + 8);
        octets = (ULONG)b->words * 2 * b->height * bs->depth;
        if (pos + octets * 2 > taille) {
            printf("FanouAGA : %s : fichier tronque\n", nom);
            return NULL;
        }
        b->data = f + pos;
        b->mask = f + pos + octets;
        pos += octets * 2;
    }
    return bs;
}

int fa_rect_hits_mask(const fa_rect *r, const fa_mask *m)
{
    if (!r->words || !r->height) return 0;
    return r->x < m->x + (WORD)m->words * 16 && m->x < r->x + (WORD)r->words * 16
        && r->y < m->y + (WORD)m->height && m->y < r->y + (WORD)r->height;
}

void fa_blit_mask_copy(fa_bitmap *dest, const fa_bitmap *src, const fa_mask *m, const fa_rect *dans)
{
    WORD x0, x1, y0, y1, n, h;
    UWORD p;
    ULONG decal_m, decal_e;
    if (!fa_rect_hits_mask(dans, m)) return;
    /* intersection, en mots et en lignes ; les deux sont alignés sur 16 pixels */
    x0 = (WORD)((dans->x > m->x ? dans->x : m->x) >> 4);
    x1 = (WORD)(((dans->x + dans->words * 16 < m->x + m->words * 16) ? dans->x + dans->words * 16 : m->x + m->words * 16) >> 4);
    y0 = dans->y > m->y ? dans->y : m->y;
    y1 = (dans->y + (WORD)dans->height < m->y + (WORD)m->height) ? dans->y + (WORD)dans->height : m->y + (WORD)m->height;
    if (x1 > (WORD)(dest->rowbytes / 2)) x1 = (WORD)(dest->rowbytes / 2);
    if (y1 > (WORD)dest->height) y1 = (WORD)dest->height;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    n = (WORD)(x1 - x0);
    h = (WORD)(y1 - y0);
    if (n <= 0 || h <= 0) return;
    decal_m = (ULONG)(y0 - m->y) * m->words * 2 + (ULONG)(x0 - (m->x >> 4)) * 2;
    decal_e = (ULONG)y0 * dest->modulo + (ULONG)x0 * 2;
    for (p = 0; p < dest->depth; p++) {
        fa_blit_wait();
        if (p == 0) {                               /* réglages communs aux 8 plans */
            FA_REG(BLTCON0) = 0x0FCA;               /* A, B, C, D ; D = A ? B : C, sans décalage */
            FA_REG(BLTCON1) = 0;
            FA_REG(BLTAFWM) = 0xFFFF;
            FA_REG(BLTALWM) = 0xFFFF;
            FA_REG(BLTAMOD) = (UWORD)((m->words - n) * 2);
            FA_REG(BLTBMOD) = (UWORD)(src->modulo - n * 2);
            FA_REG(BLTCMOD) = (UWORD)(dest->modulo - n * 2);
            FA_REG(BLTDMOD) = (UWORD)(dest->modulo - n * 2);
        }
        FA_REG32(BLTAPT) = (ULONG)(m->bits + decal_m);
        FA_REG32(BLTBPT) = (ULONG)(src->planes + decal_e + p * src->rowbytes);
        FA_REG32(BLTCPT) = (ULONG)(dest->planes + decal_e + p * dest->rowbytes);
        FA_REG32(BLTDPT) = (ULONG)(dest->planes + decal_e + p * dest->rowbytes);
        lancer((UWORD)h, (UWORD)n);
    }
}

/* 0.7.0 : la silhouette (plan 0 du masque) d'un BOB posé en (x, y), recalée sur les mots de
   l'écran : de quoi redessiner un élément du décor devant un personnage. bits : en chip,
   fa_mask_size(bob) octets au moins. Au processeur. */
ULONG fa_mask_size(const fa_bob *bob)
{
    return (ULONG)(bob->words + 1) * 2 * bob->height;
}

void fa_mask_from_bob(fa_mask *m, UBYTE *bits, const fa_bob *bob, UWORD depth, WORD x, WORD y)
{
    WORD gauche = (WORD)(x - bob->ax);
    UWORD dec = (UWORD)(gauche & 15), r, k;
    UWORD *dst = (UWORD *)bits;
    m->x = (WORD)(gauche & ~15);
    m->y = (WORD)(y - bob->ay);
    m->words = (UWORD)(bob->words + 1);
    m->height = bob->height;
    m->bits = bits;
    for (r = 0; r < bob->height; r++) {
        const UWORD *src = (const UWORD *)(bob->mask + (ULONG)r * bob->words * 2 * depth);
        UWORD avant = 0;
        for (k = 0; k < bob->words; k++) {
            *dst++ = (UWORD)((avant << (16 - dec)) | (src[k] >> dec));
            avant = src[k];
        }
        *dst++ = (UWORD)(dec ? avant << (16 - dec) : 0);
    }
}
