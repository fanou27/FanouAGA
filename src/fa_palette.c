/*
 * FanouAGA - fa_palette.c : palette 24 bits de l'AGA, écrite par le copper.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Sur l'AGA, chaque couleur a 8 bits par composante, mais un registre COLORxx n'en
 * reçoit que 4 à la fois : on écrit d'abord les 4 bits forts (BPLCON3.LOCT = 0),
 * puis les 4 bits faibles (LOCT = 1). Il n'y a que 32 registres COLOR : BPLCON3
 * choisit la banque de 32 couleurs (bits 15 à 13).
 */
#include "fanouaga.h"
#include "fa_interne.h"

#define MOTS_BANQUE (2 + 64 + 2 + 64)

static UWORD *zone;          /* dans la liste copper de l'écran */
static UWORD  ncoul;
static ULONG  palette[256];  /* palette demandée */
static UWORD  niveau = 256;

UWORD fa__pal_words(UWORD n) { return (UWORD)(((n + 31) / 32) * MOTS_BANQUE); }

void fa__pal_build(UWORD *z, UWORD n)
{
    UWORD b, i, nb = (UWORD)((n + 31) / 32);
    UWORD *p = z;
    for (b = 0; b < nb; b++) {
        *p++ = FA_BPLCON3; *p++ = (UWORD)((b << 13) | FA_BPLCON3_BASE);
        for (i = 0; i < 32; i++) { *p++ = (UWORD)(FA_COLOR00 + i * 2); *p++ = 0; }
        *p++ = FA_BPLCON3; *p++ = (UWORD)((b << 13) | FA_BPLCON3_BASE | 0x0200);
        for (i = 0; i < 32; i++) { *p++ = (UWORD)(FA_COLOR00 + i * 2); *p++ = 0; }
    }
    zone = z;
    ncoul = (UWORD)(nb * 32);
}

/* 0.17.0 : une autre zone déjà construite (fa_dpf à deux modes) ; on y réécrit les couleurs */
void fa__pal_use(UWORD *z, UWORD n)
{
    zone = z;
    ncoul = (UWORD)(((n + 31) / 32) * 32);
    fa_pal_level(niveau);
}

/* écrit une couleur (déjà mise au niveau) dans la liste copper */
static void ecrire(UWORD i, ULONG c)
{
    UWORD r = (UWORD)((c >> 16) & 255), v = (UWORD)((c >> 8) & 255), b = (UWORD)(c & 255);
    UWORD *p = zone + (i >> 5) * MOTS_BANQUE + 2 + (i & 31) * 2 + 1;
    p[0]      = (UWORD)(((r >> 4) << 8) | ((v >> 4) << 4) | (b >> 4));   /* bits forts  */
    p[2 + 64] = (UWORD)(((r & 15) << 8) | ((v & 15) << 4) | (b & 15));   /* bits faibles */
}

static ULONG au_niveau(ULONG c)
{
    ULONG r, v, b;
    if (niveau >= 256) return c;
    r = (((c >> 16) & 255) * niveau) >> 8;
    v = (((c >> 8) & 255) * niveau) >> 8;
    b = ((c & 255) * niveau) >> 8;
    return (r << 16) | (v << 8) | b;
}

void fa_pal_color(UWORD i, ULONG rgb)
{
    if (i >= 256) return;
    palette[i] = rgb;
    if (zone && i < ncoul) ecrire(i, au_niveau(rgb));
}

ULONG fa_pal_get(UWORD i) { return i < 256 ? palette[i] : 0; }

void fa_pal_set(const ULONG *rgb, UWORD n)
{
    UWORD i;
    for (i = 0; i < 256; i++) palette[i] = i < n ? rgb[i] : 0;
    fa_pal_level(niveau);
}

void fa_pal_level(UWORD l)
{
    UWORD i;
    niveau = l > 256 ? 256 : l;
    if (!zone) return;
    for (i = 0; i < ncoul; i++) ecrire(i, au_niveau(palette[i]));
}

void fa_pal_fade_in(UWORD trames)
{
    UWORD t;
    if (!trames) trames = 1;
    for (t = 0; t <= trames; t++) {
        fa_wait_vbl();
        fa_pal_level((UWORD)(((ULONG)t * 256) / trames));
    }
}

void fa_pal_fade_out(UWORD trames)
{
    UWORD t;
    if (!trames) trames = 1;
    for (t = 0; t <= trames; t++) {
        fa_wait_vbl();
        fa_pal_level((UWORD)(256 - ((ULONG)t * 256) / trames));
    }
}

void fa_pal_rotate(UWORD premier, UWORD dernier)
{
    UWORD i;
    ULONG garde;
    if (dernier > 255 || premier >= dernier) return;
    garde = palette[dernier];
    for (i = dernier; i > premier; i--) palette[i] = palette[i - 1];
    palette[premier] = garde;
    if (!zone) return;
    for (i = premier; i <= dernier && i < ncoul; i++) ecrire(i, au_niveau(palette[i]));
}
