/*
 * FanouAGA - exemple 05 : « Fanou Say Hello Amiga ».
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Un petit programme de test, à envoyer dans Games/ de la clé par le câble :
 * un ciel dégradé de 192 couleurs qui défile (cycle de palette), le coyote en
 * pixel art (agrandi 3 fois) et le titre, dessinés point par point avec un
 * contour sombre. Échap, Tir ou le bouton de la souris : fondu et retour.
 * Les dessins viennent de hello_dessins.h (produit par dessins.py).
 */
#include <stdio.h>
#include "fanouaga.h"
#include "hello_dessins.h"

#define NCIEL   192                /* couleurs 0 à 191 : le ciel          */
#define C_K     192                /* contour du coyote                   */
#define C_O     193                /* pelage                              */
#define C_Y     194                /* ventre                              */
#define C_E     195                /* oeil                                */
#define C_TITRE 196
#define C_OMBRE 197
#define C_TEXTE 198

#define ZOOM 3

static ULONG pal[256];
static fa_font *police;

static ULONG melange(ULONG a, ULONG b, UWORD t, UWORD n)
{
    ULONG r = (((a >> 16) & 255) * (n - t) + ((b >> 16) & 255) * t) / n;
    ULONG v = (((a >> 8) & 255) * (n - t) + ((b >> 8) & 255) * t) / n;
    ULONG c = ((a & 255) * (n - t) + (b & 255) * t) / n;
    return (r << 16) | (v << 8) | c;
}

static void faire_palette(void)
{
    /* nuit bleue -> violet -> orange -> sable -> nuit : la boucle permet le cycle */
    static const ULONG etapes[5] = { 0x101a48, 0x6a2c70, 0xe8783a, 0xf0c890, 0x101a48 };
    UWORD i;
    for (i = 0; i < NCIEL; i++) {
        UWORD seg = (UWORD)(i * 4 / NCIEL), deb = (UWORD)(seg * NCIEL / 4);
        UWORD lon = (UWORD)((seg + 1) * NCIEL / 4 - deb);
        pal[i] = melange(etapes[seg], etapes[seg + 1], (UWORD)(i - deb), lon);
    }
    pal[C_K] = 0x28180e;  pal[C_O] = 0xd67828;  pal[C_Y] = 0xf0d6a0;  pal[C_E] = 0xffffff;
    pal[C_TITRE] = 0xffe070;  pal[C_OMBRE] = 0x100c20;  pal[C_TEXTE] = 0xffffff;
}

/* un pavé de ZOOM x ZOOM pixels */
static void pave(fa_bitmap *bm, WORD x, WORD y, UBYTE c)
{
    WORD i, j;
    for (j = 0; j < ZOOM; j++)
        for (i = 0; i < ZOOM; i++)
            if (x + i >= 0 && x + i < (WORD)bm->width && y + j >= 0 && y + j < (WORD)bm->height)
                fa_bm_plot(bm, (UWORD)(x + i), (UWORD)(y + j), c);
}

static void dessiner_coyote(fa_bitmap *bm, WORD x0, WORD y0)
{
    static const UBYTE couleur[5] = { 0, C_K, C_O, C_Y, C_E };
    WORD x, y;
    for (y = 0; y < COYOTE_H; y++)
        for (x = 0; x < COYOTE_L; x++) {
            UBYTE p = coyote[y * COYOTE_L + x];
            if (p) pave(bm, (WORD)(x0 + x * ZOOM), (WORD)(y0 + y * ZOOM), couleur[p]);
        }
}

static int bit_titre(WORD x, WORD y)
{
    if (x < 0 || y < 0 || x >= TITRE_L || y >= TITRE_H) return 0;
    return titre[y * TITRE_L + x];
}

/* le titre : d'abord un contour sombre (les 8 voisins), puis le texte */
static void dessiner_titre(fa_bitmap *bm, WORD x0, WORD y0)
{
    WORD x, y;
    for (y = -1; y <= TITRE_H; y++)
        for (x = -1; x <= TITRE_L; x++) {
            if (bit_titre(x, y))
                fa_bm_plot(bm, (UWORD)(x0 + x), (UWORD)(y0 + y), C_TITRE);
            else if (bit_titre(x - 1, y) || bit_titre(x + 1, y) || bit_titre(x, y - 1) || bit_titre(x, y + 1) ||
                     bit_titre(x - 1, y - 1) || bit_titre(x + 1, y + 1) || bit_titre(x - 1, y + 1) || bit_titre(x + 1, y - 1))
                fa_bm_plot(bm, (UWORD)(x0 + x), (UWORD)(y0 + y), C_OMBRE);
        }
}

static void texte_centre(fa_bitmap *bm, WORD y, const char *t)
{
    WORD x = (WORD)((bm->width - fa_text_width(police, t)) / 2);
    fa_text_draw(bm, police, (WORD)(x + 1), (WORD)(y + 1), t, C_OMBRE);
    fa_text_draw(bm, police, x, y, t, C_TEXTE);
}

static void dessiner(fa_bitmap *bm)
{
    UWORD y;
    for (y = 0; y < bm->height; y++)
        fa_bm_hline(bm, y, (UBYTE)((ULONG)y * NCIEL / bm->height));
    dessiner_coyote(bm, (WORD)((bm->width - COYOTE_L * ZOOM) / 2), 46);
    dessiner_titre(bm, (WORD)((bm->width - TITRE_L) / 2), 136);
    texte_centre(bm, 176, "Test FanouAGA - AGA 256 couleurs");
    texte_centre(bm, 190, "envoyé du PC par le câble série");
    texte_centre(bm, 232, "Échap ou Tir : quitter");
}

int main(void)
{
    printf("FanouAGA %s - exemple 05 : Fanou Say Hello Amiga\n", FA_VERSION);
    faire_palette();
    if (!(police = fa_font_load("police.faf"))) { printf("police.faf introuvable.\n"); fa_quit(); return 20; }
    if (!fa_screen_open(320, 256, 8)) {
        printf("Pas assez de memoire chip (%lu octets libres).\n", fa_chip_free());
        fa_quit();
        return 20;
    }
    if (!fa_init(FA_NEED_AGA)) { fa_quit(); return 20; }

    fa_pal_level(0);
    fa_pal_set(pal, 256);
    dessiner(fa_screen_back());
    fa_screen_swap();
    dessiner(fa_screen_back());
    fa_screen_show();
    fa_pal_fade_in(50);

    while (!fa_key_pressed(FA_KEY_ESC) && !fa_mouse_left() && !(fa_pad_read(1) & FA_PAD_RED)) {
        fa_wait_vbl();
        if ((fa_frame() & 3) == 0) fa_pal_rotate(0, NCIEL - 1);
    }
    fa_pal_fade_out(25);
    fa_quit();
    printf("Fin.\n");
    return 0;
}
