/*
 * FanouAGA - fa_map.c : décors en tuiles (FAMP) et images de sprites matériels (FASP).
 * (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT, voir LICENSE.
 */
#include <stdio.h>
#include <string.h>
#include "fanouaga.h"

#define BLTCON0  0x040
#define BLTCON1  0x042
#define BLTAFWM  0x044
#define BLTALWM  0x046
#define BLTAPT   0x050
#define BLTDPT   0x054
#define BLTSIZV  0x05C
#define BLTSIZH  0x05E
#define BLTAMOD  0x064
#define BLTDMOD  0x066

static UWORD mot(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

fa_map *fa_map_load(const char *nom)
{
    ULONG taille, pos, octets, i;
    UBYTE *f = (UBYTE *)fa_load(nom, FA_MEM_CHIP, &taille);
    fa_map *m;
    if (!f) return NULL;
    if (taille < 18 || memcmp(f, "FAMP", 4) != 0 || mot(f + 4) != 1) {
        printf("FanouAGA : %s n'est pas un décor FAMP version 1\n", nom);
        return NULL;
    }
    m = (fa_map *)fa_alloc(sizeof(fa_map));
    if (!m) return NULL;
    m->tw = mot(f + 6); m->th = mot(f + 8); m->depth = mot(f + 10); m->count = mot(f + 12);
    m->w = mot(f + 14); m->h = mot(f + 16); m->ncolors = mot(f + 18);
    pos = 20;
    for (i = 0; i < m->ncolors && i < 256; i++, pos += 3)
        m->rgb[i] = ((ULONG)f[pos] << 16) | ((ULONG)f[pos + 1] << 8) | f[pos + 2];
    m->flags = f + pos;
    pos += m->count;
    pos = (pos + 1) & ~1UL;
    m->map = (UWORD *)(f + pos);
    pos += (ULONG)m->w * m->h * 2;
    pos = (pos + 7) & ~7UL;
    m->tiles = f + pos;
    octets = (ULONG)(m->tw / 8) * m->th * m->depth * m->count;
    if (pos + octets > taille || (m->tw & 15)) {
        printf("FanouAGA : %s : décor tronqué ou tuiles pas multiples de 16\n", nom);
        return NULL;
    }
    return m;
}

void fa_map_tile(fa_bitmap *bm, const fa_map *m, UWORD n, WORD x, WORD y)
{
    UWORD mots = (UWORD)(m->tw / 16), h = m->th;
    ULONG taille = (ULONG)mots * 2 * m->th * m->depth;
    const UBYTE *src;
    if (n >= m->count || x < 0 || y < 0 || (x & 15)) return;
    if (x + m->tw > (WORD)bm->width || y >= (WORD)bm->height) return;
    if (y + h > bm->height) h = (UWORD)(bm->height - y);
    src = m->tiles + (ULONG)n * taille;
    if (m->depth == bm->depth) {                    /* même nombre de plans : une seule opération */
        fa_blit_wait();
        FA_REG(BLTCON0) = 0x09F0;                   /* A et D, D = A */
        FA_REG(BLTCON1) = 0;
        FA_REG(BLTAFWM) = 0xFFFF;
        FA_REG(BLTALWM) = 0xFFFF;
        FA_REG32(BLTAPT) = (ULONG)src;
        FA_REG32(BLTDPT) = (ULONG)(bm->planes + (ULONG)y * bm->modulo + (ULONG)(x >> 3));
        FA_REG(BLTAMOD) = 0;
        FA_REG(BLTDMOD) = (UWORD)(bm->rowbytes - mots * 2);
        FA_REG(BLTSIZV) = (UWORD)(h * m->depth);    /* plans entrelacés : h * plans lignes */
        FA_REG(BLTSIZH) = mots;
    } else {                                        /* moins de plans que l'écran : ligne par ligne */
        UWORD r, pm = m->depth < bm->depth ? m->depth : bm->depth;
        for (r = 0; r < h; r++) {
            UBYTE *dl = bm->planes + (ULONG)(y + r) * bm->modulo + (ULONG)(x >> 3);
            fa_blit_wait();
            FA_REG(BLTCON0) = 0x09F0;
            FA_REG(BLTCON1) = 0;
            FA_REG(BLTAFWM) = 0xFFFF;
            FA_REG(BLTALWM) = 0xFFFF;
            FA_REG32(BLTAPT) = (ULONG)(src + (ULONG)r * mots * 2 * m->depth);
            FA_REG32(BLTDPT) = (ULONG)dl;
            FA_REG(BLTAMOD) = 0;
            FA_REG(BLTDMOD) = (UWORD)(bm->rowbytes - mots * 2);
            FA_REG(BLTSIZV) = pm;
            FA_REG(BLTSIZH) = mots;
            if (bm->depth > pm) {                   /* les plans du dessus à zéro */
                fa_blit_wait();
                FA_REG(BLTCON0) = 0x0100;
                FA_REG32(BLTDPT) = (ULONG)(dl + (ULONG)pm * bm->rowbytes);
                FA_REG(BLTDMOD) = (UWORD)(bm->rowbytes - mots * 2);
                FA_REG(BLTSIZV) = (UWORD)(bm->depth - pm);
                FA_REG(BLTSIZH) = mots;
            }
        }
    }
}

void fa_map_draw(fa_bitmap *bm, const fa_map *m, WORD tx, WORD ty)
{
    WORD x, y;
    for (y = 0; y * (WORD)m->th < (WORD)bm->height; y++)
        for (x = 0; (x + 1) * (WORD)m->tw <= (WORD)bm->width; x++)
            fa_map_tile(bm, m, fa_map_get(m, (WORD)(tx + x), (WORD)(ty + y)), (WORD)(x * m->tw), (WORD)(y * m->th));
    fa_blit_wait();
}

UWORD fa_map_get(const fa_map *m, WORD tx, WORD ty)
{
    if (tx < 0 || ty < 0 || tx >= (WORD)m->w || ty >= (WORD)m->h) return 0;
    return m->map[(ULONG)ty * m->w + tx];
}

void fa_map_set(fa_map *m, WORD tx, WORD ty, UWORD n)
{
    if (tx < 0 || ty < 0 || tx >= (WORD)m->w || ty >= (WORD)m->h) return;
    m->map[(ULONG)ty * m->w + tx] = n;
}

UBYTE fa_map_flags(const fa_map *m, WORD x, WORD y)
{
    UWORD n;
    if (x < 0 || y < 0) return 0;
    n = fa_map_get(m, (WORD)(x / (WORD)m->tw), (WORD)(y / (WORD)m->th));
    return n < m->count ? m->flags[n] : 0;
}

fa_sprset *fa_sprset_load(const char *nom)
{
    ULONG taille;
    UBYTE *f = (UBYTE *)fa_load(nom, FA_MEM_ANY, &taille);
    fa_sprset *s;
    if (!f) return NULL;
    if (taille < 20 || memcmp(f, "FASP", 4) != 0 || mot(f + 4) != 1) {
        printf("FanouAGA : %s n'est pas un fichier FASP version 1\n", nom);
        return NULL;
    }
    s = (fa_sprset *)fa_alloc(sizeof(fa_sprset));
    if (!s) return NULL;
    s->count = mot(f + 6); s->width = mot(f + 8); s->height = mot(f + 10);
    s->ax = (WORD)mot(f + 12); s->ay = (WORD)mot(f + 14); s->speed = mot(f + 16);
    s->pixels = f + 20;
    s->pretes = NULL;
    s->derniere = 0xFFFF;
    if (20 + (ULONG)s->count * s->width * s->height > taille) {
        printf("FanouAGA : %s : fichier tronqué\n", nom);
        return NULL;
    }
    return s;
}

int fa_sprset_prepare(fa_sprpair *p, fa_sprset *s)
{
    UWORD k;
    if (!p || !s || !s->count) return 0;
    s->pretes = (UWORD **)fa_alloc(sizeof(UWORD *) * s->count);
    for (k = 0; s->pretes && k < s->count; k++) {
        s->pretes[k] = (UWORD *)fa_alloc(fa_pair_size(p));
        if (!s->pretes[k]) { s->pretes = NULL; return 0; }
        fa_pair_clear(p);
        fa_pair_image(p, fa_sprset_frame(s, k), s->width, s->height, 0, 0);
        fa_pair_save(p, s->pretes[k]);
    }
    fa_pair_clear(p);
    s->derniere = 0xFFFF;
    return s->pretes != NULL;
}

void fa_sprset_show(fa_sprpair *p, fa_sprset *s, UWORD i)
{
    if (!p || !s || !s->count) return;
    i = (UWORD)(i % s->count);
    if (i == s->derniere) return;
    s->derniere = i;
    if (s->pretes) fa_pair_load(p, s->pretes[i]);
    else { fa_pair_clear(p); fa_pair_image(p, fa_sprset_frame(s, i), s->width, s->height, 0, 0); }
}
