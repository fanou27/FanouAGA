/*
 * FanouAGA - fa_mini.c : petits objets dessinés au processeur, voir fa_mini.h.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Données préparées, pour chaque décalage s (0 à 7), en 5 blocs de h x octets :
 *   le masque, puis les plans 0, 1, 2 et 3.
 * Dessin :     o |= plan     seulement sur les plans dont l'image se sert (m->plans)
 * Effacement : o &= ~masque  sur ces mêmes plans (octets de masque nul sautés)
 * Pas de découpe : deux objets qui se croisent mélangent leurs couleurs le temps d'une
 * image, mais chaque octet coûte 2 accès à la mémoire chip par plan au lieu de 8.
 * Listes d'effacement en tableaux séparés (pas de structure) : voir fa_stars.c.
 */
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "fanouaga.h"

static WORD cx0, cy0, cx1 = 352, cy1 = 256;
static fa_bitmap *bm_cour;
static UWORD tampon_cour;
static UBYTE       *l_o[2][FA_MINI_MAX];      /* où (plan 0, première ligne)     */
static const UBYTE *l_d[2][FA_MINI_MAX];      /* données préparées de la ligne 0 */
static UWORD        l_h[2][FA_MINI_MAX];      /* hauteur x 256 + octets          */
static UBYTE        l_p[2][FA_MINI_MAX];      /* plans utilisés                  */
static UWORD        l_n[2];

static UWORD mot(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

fa_mini *fa_mini_new(const UBYTE *pix, UWORD w, UWORD h, WORD ax, WORD ay)
{
    fa_mini *m = (fa_mini *)fa_alloc(sizeof(fa_mini));
    UWORD s, x, y, p;
    if (!m || w == 0 || w > 64 || h == 0) return NULL;
    m->w = w; m->h = h; m->ax = ax; m->ay = ay;
    m->octets = (UWORD)((w + 7 + 7) >> 3);
    m->pas = (UWORD)(m->octets * 5);
    m->data = (UBYTE *)fa_alloc((ULONG)8 * h * m->pas);
    if (!m->data) return NULL;
    memset(m->data, 0, (ULONG)8 * h * m->pas);
    m->plans = 0;
    for (s = 0; s < 8; s++)
        for (y = 0; y < h; y++) {
            UBYTE *l = m->data + (ULONG)s * h * m->pas + (ULONG)y * m->octets;
            ULONG bloc = (ULONG)h * m->octets;
            for (x = 0; x < w; x++) {
                UBYTE c = pix[(ULONG)y * w + x];
                UWORD xx = (UWORD)(x + s);
                UBYTE bit = (UBYTE)(0x80 >> (xx & 7));
                if (!c) continue;
                l[xx >> 3] |= bit;
                for (p = 0; p < 4; p++)
                    if (c & (1 << p)) { l[bloc * (p + 1) + (xx >> 3)] |= bit; m->plans |= (UBYTE)(1 << p); }
            }
        }
    for (s = 0; s < 8; s++) m->decal[s] = m->data + (ULONG)s * h * m->pas;
    return m;
}

fa_miniset *fa_miniset_load(const char *nom)
{
    ULONG taille, pos = 8;
    UBYTE *f = (UBYTE *)fa_load(nom, FA_MEM_ANY, &taille);
    fa_miniset *set;
    UWORD i;
    if (!f) return NULL;
    if (taille < 8 || memcmp(f, "FAMI", 4) != 0) { printf("FanouAGA : %s n'est pas un fichier FAMI\n", nom); return NULL; }
    set = (fa_miniset *)fa_alloc(sizeof(fa_miniset));
    if (!set) return NULL;
    set->count = mot(f + 6);
    set->images = (fa_mini *)fa_alloc((ULONG)set->count * sizeof(fa_mini));
    if (!set->images) return NULL;
    for (i = 0; i < set->count; i++) {
        UWORD w = mot(f + pos), h = mot(f + pos + 2);
        fa_mini *m;
        if (pos + 8 + (ULONG)w * h > taille) { printf("FanouAGA : %s : fichier tronque\n", nom); return NULL; }
        m = fa_mini_new(f + pos + 8, w, h, (WORD)mot(f + pos + 4), (WORD)mot(f + pos + 6));
        if (!m) return NULL;
        set->images[i] = *m;
        pos += 8 + (ULONG)w * h;
    }
    return set;
}

void fa_mini_clip(WORD x0, WORD y0, WORD x1, WORD y1) { cx0 = x0; cy0 = y0; cx1 = x1; cy1 = y1; }

void fa_mini_forget(void) { l_n[0] = l_n[1] = 0; }

/* les boucles sont en assembleur (asm/fa_mini_asm.s) */
void fa__mini_dessine(UBYTE *o, const UBYTE *d, ULONG h, ULONG oc, ULONG plans, ULONG rb, ULONG mod);
void fa__mini_efface(UBYTE **lo, const UBYTE **ld, UWORD *lh, UBYTE *lp, ULONG n, ULONG rb, ULONG mod);
static ULONG ligne[512];               /* y x modulo, pour éviter une multiplication */
static UWORD modulo_vu, haut;

void fa_mini_begin(fa_bitmap *bm, UWORD tampon)
{
    tampon &= 1;
    bm_cour = bm; tampon_cour = tampon;
    if (bm->modulo != modulo_vu) {
        UWORD y;
        haut = bm->height > 512 ? 512 : bm->height;
        for (y = 0; y < haut; y++) ligne[y] = (ULONG)y * bm->modulo;
        modulo_vu = bm->modulo;
    }
    if (l_n[tampon])
        fa__mini_efface(l_o[tampon], l_d[tampon], l_h[tampon], l_p[tampon], l_n[tampon], bm->rowbytes, bm->modulo);
    l_n[tampon] = 0;
}

void fa__mini_liste(const fa_minobj *o, ULONG n, void *ctx);

void fa_mini_draw_list(const fa_minobj *objets, UWORD n)
{
    /* même structure que dans asm/fa_mini_asm.s : ne pas réordonner */
    static struct {
        WORD cx0, cy0, cx1, cy1;
        UWORD haut, n, max, off_decal;
        ULONG *ligne; UBYTE *planes; ULONG rb, mod;
        UBYTE **lo; const UBYTE **ld; UWORD *lh; UBYTE *lp;
    } c;
    UWORD t = tampon_cour;
    if (!n || !bm_cour) return;
    c.cx0 = cx0; c.cy0 = cy0; c.cx1 = cx1; c.cy1 = cy1;
    c.haut = haut; c.n = l_n[t]; c.max = FA_MINI_MAX;
    c.off_decal = (UWORD)offsetof(fa_mini, decal);
    c.ligne = ligne; c.planes = bm_cour->planes; c.rb = bm_cour->rowbytes; c.mod = bm_cour->modulo;
    c.lo = l_o[t]; c.ld = l_d[t]; c.lh = l_h[t]; c.lp = l_p[t];
    fa__mini_liste(objets, n, &c);
    l_n[t] = c.n;
}

int fa_mini_draw(const fa_mini *m, WORD x, WORD y)
{
    UWORD n = l_n[tampon_cour];
    UBYTE *o;
    const UBYTE *d;
    x = (WORD)(x - m->ax); y = (WORD)(y - m->ay);
    if (x < cx0 || y < cy0 || x + (WORD)m->w > cx1 || y + (WORD)m->h > cy1) return 0;
    if (n >= FA_MINI_MAX || !bm_cour || (UWORD)y >= haut) return 0;
    o = bm_cour->planes + ligne[y] + (x >> 3);
    d = m->decal[x & 7];
    fa__mini_dessine(o, d, m->h, m->octets, m->plans, bm_cour->rowbytes, bm_cour->modulo);
    l_p[tampon_cour][n] = m->plans;
    l_o[tampon_cour][n] = o;
    l_d[tampon_cour][n] = d;
    l_h[tampon_cour][n] = (UWORD)((m->h << 8) | m->octets);
    l_n[tampon_cour] = (UWORD)(n + 1);
    return 1;
}
