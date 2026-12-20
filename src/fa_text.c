/*
 * FanouAGA - fa_text.c : texte en police bitmap proportionnelle.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Format FAFT (gros-boutiste) : 'FAFT', version 1, premier caractère, nombre,
 * hauteur, ligne de base (5 mots), les largeurs (un octet par caractère, complété
 * à un nombre pair), puis hauteur mots par caractère.
 */
#include <stdio.h>
#include <string.h>
#include "fanouaga.h"

static UWORD mot(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

fa_font *fa_font_load(const char *nom)
{
    ULONG taille, pos;
    UBYTE *d = (UBYTE *)fa_load(nom, FA_MEM_ANY, &taille);
    fa_font *f;
    if (!d) return NULL;
    if (taille < 14 || memcmp(d, "FAFT", 4) || mot(d + 4) != 1) {
        printf("FanouAGA : %s n'est pas une police FAFT\n", nom);
        return NULL;
    }
    f = (fa_font *)fa_alloc(sizeof(fa_font));
    if (!f) return NULL;
    f->first = mot(d + 6);
    f->count = mot(d + 8);
    f->height = mot(d + 10);
    f->base = mot(d + 12);
    f->widths = d + 14;
    pos = 14 + ((f->count + 1) & ~1UL);
    f->rows = (UWORD *)(d + pos);
    if (pos + (ULONG)f->count * f->height * 2 > taille) {
        printf("FanouAGA : %s : police tronquee\n", nom);
        return NULL;
    }
    return f;
}

/* caractère suivant d'une chaîne UTF-8, ramené au jeu latin-1 */
static UWORD suivant(const char **s)
{
    const UBYTE *p = (const UBYTE *)*s;
    UWORD c = *p++;
    if (c >= 0xC0 && c < 0xE0 && (*p & 0xC0) == 0x80) { c = (UWORD)(((c & 0x1F) << 6) | (*p & 0x3F)); p++; }
    else if (c >= 0x80) { while ((*p & 0xC0) == 0x80) p++; c = '?'; }
    *s = (const char *)p;
    return c > 255 ? '?' : c;
}

static int glyphe(const fa_font *f, UWORD c)
{
    if (c < f->first || c >= f->first + f->count) c = '?';
    return c - f->first;
}

UWORD fa_text_width(const fa_font *f, const char *s)
{
    UWORD l = 0;
    while (*s) l = (UWORD)(l + f->widths[glyphe(f, suivant(&s))]);
    return l;
}

/* dessine avec une fonction « point », dans un bitmap ou une paire de sprites */
typedef void (*point_fn)(void *cible, UWORD x, UWORD y, UBYTE c);
static void point_bm(void *b, UWORD x, UWORD y, UBYTE c) { fa_bm_plot((fa_bitmap *)b, x, y, c); }
static void point_pair(void *p, UWORD x, UWORD y, UBYTE c) { fa_pair_plot((fa_sprpair *)p, x, y, c); }

static void dessiner(void *cible, point_fn point, const fa_font *f, WORD x, WORD y, const char *s, UBYTE c)
{
    while (*s) {
        int g = glyphe(f, suivant(&s));
        UWORD l = f->widths[g], j, i;
        const UWORD *r = f->rows + (ULONG)g * f->height;
        for (j = 0; j < f->height; j++)
            if (r[j])
                for (i = 0; i < l; i++)
                    if ((r[j] << i) & 0x8000 && x + (WORD)i >= 0 && y + (WORD)j >= 0)
                        point(cible, (UWORD)(x + i), (UWORD)(y + j), c);
        x = (WORD)(x + l);
    }
}

void fa_text_draw(fa_bitmap *bm, const fa_font *f, WORD x, WORD y, const char *s, UBYTE c)
{
    dessiner(bm, point_bm, f, x, y, s, c);
}

void fa_text_pair(fa_sprpair *p, const fa_font *f, WORD x, WORD y, const char *s, UBYTE c)
{
    dessiner(p, point_pair, f, x, y, s, c);
}
