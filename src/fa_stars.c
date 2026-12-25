/*
 * FanouAGA - fa_stars.c : champs d'étoiles en couches, au processeur.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Écrit pour être court dans la boucle : un 68020 à 14 MHz n'a qu'environ 900 cycles par
 * ligne d'écran. Par étoile : une soustraction, un décalage, puis un OU par plan allumé
 * par sa couleur (et un ET pour l'effacer). Une couleur d'UN seul plan (1, 2, 4 ou 8)
 * coûte donc le moins. La vitesse de chaque couche est calculée une fois par image.
 *
 * Tableaux séparés plutôt qu'une structure : vbcc 0.9 (-O2) se trompait d'adresse en
 * lisant un champ ULONG juste après un champ UBYTE de la même structure dans une boucle.
 */
#include <string.h>
#include "fanouaga.h"

static ULONG ex[FA_STARS_MAX];          /* abscisse en 1/256 de pixel, par rapport à x0 */
static ULONG eoff[FA_STARS_MAX];        /* décalage de la ligne (y x modulo) dans le bitmap */
static UWORD ey[FA_STARS_MAX];          /* ligne (sert seulement quand le modulo change) */
static UBYTE eattr[FA_STARS_MAX];       /* couche x 16 + couleur */
static UWORD nb;
static UWORD facteur[FA_STARS_COUCHES];
static UWORD zx0 = 64, zx1 = 384, zy0 = 0, zy1 = 199;
static UWORD modulo_vu;                 /* modulo du bitmap pour lequel eoff a été calculé */
/* là où chaque tampon a dessiné : adresse de l'octet (plan 0), puis masque x 256 + couleur */
static UBYTE *trace_o[2][FA_STARS_MAX];
static UWORD  trace_mc[2][FA_STARS_MAX];
static UWORD  ntrace[2];
static ULONG  graine = 0x1972C64UL;
static UWORD  trou0 = 1, trou1 = 0;     /* bande sans étoiles (vide par défaut) */
static const UBYTE masque_bit[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };

static UWORD hasard(void)
{
    graine ^= graine << 13;
    graine ^= graine >> 17;
    graine ^= graine << 5;
    return (UWORD)(graine >> 8);
}

void fa_stars_zone(UWORD x0, UWORD x1, UWORD y0, UWORD y1)
{
    zx0 = x0; zx1 = x1; zy0 = y0; zy1 = y1;
}

void fa_stars_layer(UWORD n, UWORD nombre, UWORD fact, const UBYTE *couleurs, UWORD ncoul)
{
    UWORD i, larg = (UWORD)(zx1 - zx0), haut = (UWORD)(zy1 - zy0 + 1);
    if (n >= FA_STARS_COUCHES || !ncoul) return;
    facteur[n] = fact;
    for (i = 0; i < nombre && nb < FA_STARS_MAX; i++, nb++) {
        ex[nb] = ((ULONG)(hasard() % larg)) << 8;
        ey[nb] = (UWORD)(zy0 + hasard() % haut);
        eattr[nb] = (UBYTE)((n << 4) | (couleurs[hasard() % ncoul] & 15));
    }
    modulo_vu = 0;
}

void fa_stars_hole(UWORD y0, UWORD y1) { trou0 = y0; trou1 = y1; }

void fa_stars_forget(void) { ntrace[0] = ntrace[1] = 0; }

void fa_stars_draw(fa_bitmap *bm, UWORD tampon, UWORD vitesse)
{
    UWORD i, n, rb = bm->rowbytes, mod = bm->modulo;
    ULONG rb2 = (ULONG)rb * 2, rb3 = (ULONG)rb * 3;
    ULONG larg = (ULONG)(zx1 - zx0) << 8, pas[FA_STARS_COUCHES];
    ULONG t0 = 1, t1 = 0, *px, *po;
    UBYTE *base = bm->planes + (zx0 >> 3), *pa, **to;
    UWORD *tmc, sh = (UWORD)(zx0 & 7);
    tampon &= 1;
    to = trace_o[tampon]; tmc = trace_mc[tampon];

    /* effacer ce que ce tampon montrait : seulement les plans de la couleur */
    for (n = ntrace[tampon]; n; n--) {
        UBYTE *o = *to++;
        UWORD v = *tmc++;
        UBYTE m = (UBYTE)~(v >> 8);
        if (v & 1) o[0] &= m;
        if (v & 2) o[rb] &= m;
        if (v & 4) o[rb2] &= m;
        if (v & 8) o[rb3] &= m;
    }
    if (mod != modulo_vu) {                       /* décalages des lignes, une fois */
        for (i = 0; i < nb; i++) eoff[i] = (ULONG)ey[i] * mod;
        modulo_vu = mod;
    }
    for (i = 0; i < FA_STARS_COUCHES; i++) pas[i] = ((ULONG)vitesse * facteur[i]) >> 8;
    if (trou0 <= trou1) { t0 = (ULONG)trou0 * mod; t1 = (ULONG)trou1 * mod; }

    to = trace_o[tampon]; tmc = trace_mc[tampon];
    px = ex; po = eoff; pa = eattr;
    for (i = nb; i; i--) {
        ULONG xx = *px, dx = pas[*pa >> 4], off;
        UWORD x, c;
        UBYTE *o, m;
        if (xx >= dx) xx -= dx;
        else {                                    /* sortie à gauche : revient à droite */
            UWORD y = (UWORD)(zy0 + hasard() % (zy1 - zy0 + 1));
            xx = xx + larg - dx;
            ey[px - ex] = y;
            *po = (ULONG)y * mod;
        }
        *px++ = xx;
        off = *po++;
        c = *pa++ & 15;
        if (off >= t0 && off <= t1) continue;     /* bande réservée (message) */
        x = (UWORD)((xx >> 8) + sh);
        o = base + off + (x >> 3);
        m = masque_bit[x & 7];
        if (c & 1) o[0] |= m;
        if (c & 2) o[rb] |= m;
        if (c & 4) o[rb2] |= m;
        if (c & 8) o[rb3] |= m;
        *to++ = o;
        *tmc++ = (UWORD)((m << 8) | c);
    }
    ntrace[tampon] = (UWORD)(to - trace_o[tampon]);
}
