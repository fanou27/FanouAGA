/*
 * FanouAGA - fa_splash.c : l'écran de démarrage « Jeu développé avec AmigaStudio By Fanou ».
 * (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT, voir LICENSE.
 * 0.22.0 : sur un écran de 6 plans ou plus, le décor du Terrier (nuit, lune, coyote, badge) en
 * 64 couleurs, compressé en ByteRun1 dans fa_splash_scene.h (tools/splash/fa_splash_scene.py).
 * Sur 4 ou 5 plans : l'ancien badge dessiné (fa_splash_img.h).
 */
#include "fanouaga.h"
#include "fa_splash_img.h"
#include "fa_splash_scene.h"

#define S_FOND   0
#define S_K      1     /* contour du coyote */
#define S_O      2     /* pelage            */
#define S_Y      3     /* ventre            */
#define S_E      4     /* oeil              */
#define S_BLANC  5
#define S_ORANGE 6
#define S_OMBRE  7
#define S_BLEU   8     /* intérieur du badge */
#define ZOOM     3
#define DUREE    150   /* trames : 3 s en PAL */

static const ULONG spl_pal[16] = {
    0x0a1020, 0x28180e, 0xd67828, 0xf0d6a0, 0xffffff, 0xffffff, 0xf28c28, 0x05080f,
    0x14213d, 0, 0, 0, 0, 0, 0, 0 };

static void point(fa_bitmap *bm, WORD x, WORD y, UBYTE c)
{
    if (x >= 0 && y >= 0 && x < (WORD)bm->width && y < (WORD)bm->height) fa_bm_plot(bm, (UWORD)x, (UWORD)y, c);
}

/* le badge : un disque bleu nuit cerclé d'orange (rayons au carré comparés, sans racine) */
static void badge(fa_bitmap *bm, WORD cx, WORD cy, WORD r)
{
    WORD x, y;
    LONG r2 = (LONG)r * r, i2 = (LONG)(r - 4) * (r - 4);
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++) {
            LONG d = (LONG)x * x + (LONG)y * y;
            if (d <= i2) point(bm, (WORD)(cx + x), (WORD)(cy + y), S_BLEU);
            else if (d <= r2) point(bm, (WORD)(cx + x), (WORD)(cy + y), S_ORANGE);
        }
}

static void coyote(fa_bitmap *bm, WORD x0, WORD y0)
{
    static const UBYTE coul[5] = { 0, S_K, S_O, S_Y, S_E };
    WORD x, y, i, j;
    for (y = 0; y < SPL_COY_H; y++)
        for (x = 0; x < SPL_COY_L; x++) {
            UBYTE p = spl_coyote[y * SPL_COY_L + x];
            if (p)
                for (j = 0; j < ZOOM; j++)
                    for (i = 0; i < ZOOM; i++)
                        point(bm, (WORD)(x0 + x * ZOOM + i), (WORD)(y0 + y * ZOOM + j), coul[p]);
        }
}

/* un texte 1 bit, centré, avec une ombre d'un pixel en bas à droite */
static void texte(fa_bitmap *bm, const UBYTE *bits, WORD l, WORD h, WORD y0, UBYTE c)
{
    WORD x0 = (WORD)((bm->width - l) / 2), x, y;
    for (y = 0; y < h; y++)
        for (x = 0; x < l; x++)
            if (bits[y * l + x]) point(bm, (WORD)(x0 + x + 1), (WORD)(y0 + y + 1), S_OMBRE);
    for (y = 0; y < h; y++)
        for (x = 0; x < l; x++)
            if (bits[y * l + x]) point(bm, (WORD)(x0 + x), (WORD)(y0 + y), c);
}

static void dessiner(fa_bitmap *bm)
{
    WORD cx = (WORD)(bm->width / 2), cy = 82;
    fa_bm_clear(bm);
    badge(bm, cx, cy, 70);
    coyote(bm, (WORD)(cx - SPL_COY_L * ZOOM / 2), (WORD)(cy - SPL_COY_H * ZOOM / 2));
    texte(bm, spl_l1, SPL_L1_L, SPL_L1_H, 166, S_BLANC);
    texte(bm, spl_l2, SPL_L2_L, SPL_L2_H, 186, S_BLANC);
    texte(bm, spl_l3, SPL_L3_L, SPL_L3_H, 222, S_ORANGE);
}

/* le décor du Terrier : 6 plans décompressés ligne par ligne (ByteRun1, comme l'IFF), centré */
static void scene(fa_bitmap *bm)
{
    const UBYTE *s = spl_sc;
    WORD x0 = (WORD)((bm->width - SPL_SC_L) / 16), y0 = (WORD)((bm->height - SPL_SC_H) / 2), y, p;
    fa_bm_clear(bm);
    for (y = 0; y < SPL_SC_H; y++)
        for (p = 0; p < SPL_SC_P; p++) {
            WORD ys = (WORD)(y + y0);
            UBYTE *d = (ys >= 0 && ys < (WORD)bm->height)
                ? bm->planes + (ULONG)ys * bm->modulo + (ULONG)p * bm->rowbytes + x0 * 2 : NULL;
            WORD n = 0;
            while (n < SPL_SC_L / 8) {
                BYTE c = (BYTE)*s++;
                if (c >= 0) {                               /* c+1 octets recopiés */
                    WORD k = (WORD)(c + 1);
                    while (k--) { if (d) d[n] = *s; s++; n++; }
                } else if (c != -128) {                     /* -c+1 fois le même octet */
                    WORD k = (WORD)(1 - c); UBYTE v = *s++;
                    while (k--) { if (d) d[n] = v; n++; }
                }
            }
        }
}

void fa_splash(void)
{
    UWORD t;
    fa_bitmap *b = fa_screen_back();
    BOOL grand = b->depth >= SPL_SC_P && b->width >= SPL_SC_L;
    fa_pal_level(0);
    if (grand) fa_pal_set(spl_sc_pal, 64); else fa_pal_set(spl_pal, 16);
    if (grand) scene(fa_screen_back()); else dessiner(fa_screen_back());
    fa_screen_swap();
    if (grand) scene(fa_screen_back()); else dessiner(fa_screen_back());
    fa_screen_show();
    fa_pal_fade_in(20);
    fa_key_flush();
    for (t = 0; t < DUREE; t++) {
        fa_wait_vbl();
        if ((fa_pad_read(1) & FA_PAD_RED) || fa_key_pressed(FA_KEY_SPACE) || fa_key_pressed(FA_KEY_RETURN)) break;
    }
    fa_pal_fade_out(20);
    fa_bm_clear(fa_screen_back());
    fa_screen_swap();
    fa_bm_clear(fa_screen_back());
    fa_key_flush();
}
