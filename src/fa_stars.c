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

/* la boucle est en assembleur (asm/fa_stars_asm.s) ; même structure : ne pas réordonner */
void fa__stars(void *ctx);
static struct {
    UBYTE *base; ULONG rb, rb2, rb3;
    ULONG *ex, *eoff; UBYTE *eattr;
    UWORD n, sh; ULONG libre1;
    ULONG t0, t1, larg;
    UBYTE **trace_o; UWORD *trace_mc;
    UWORD ntrace, nsortie;
    UWORD *sorties;
    UWORD n_effacer, libre2;
    ULONG pas[FA_STARS_COUCHES];
} c;
static UWORD sorties[FA_STARS_MAX];

void fa_stars_draw(fa_bitmap *bm, UWORD tampon, UWORD vitesse)
{
    UWORD i, mod = bm->modulo;
    tampon &= 1;
    if (mod != modulo_vu) {                       /* décalages des lignes, une fois */
        for (i = 0; i < nb; i++) eoff[i] = (ULONG)ey[i] * mod;
        modulo_vu = mod;
    }
    c.base = bm->planes + (zx0 >> 3);
    c.rb = bm->rowbytes; c.rb2 = c.rb * 2; c.rb3 = c.rb * 3;
    c.ex = ex; c.eoff = eoff; c.eattr = eattr;
    c.n = nb; c.sh = (UWORD)(zx0 & 7);
    c.t0 = 1; c.t1 = 0;
    if (trou0 <= trou1) { c.t0 = (ULONG)trou0 * mod; c.t1 = (ULONG)trou1 * mod; }
    c.larg = (ULONG)(zx1 - zx0) << 8;
    c.trace_o = trace_o[tampon]; c.trace_mc = trace_mc[tampon];
    c.n_effacer = ntrace[tampon];
    c.sorties = sorties;
    for (i = 0; i < FA_STARS_COUCHES; i++) c.pas[i] = ((ULONG)vitesse * facteur[i]) >> 8;
    fa__stars(&c);
    ntrace[tampon] = c.ntrace;
    for (i = 0; i < c.nsortie; i++) {             /* revenues à droite : une nouvelle ligne */
        UWORD k = sorties[i], y = (UWORD)(zy0 + hasard() % (zy1 - zy0 + 1));
        ey[k] = y;
        eoff[k] = (ULONG)y * mod;
    }
}
