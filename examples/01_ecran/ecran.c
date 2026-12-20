/*
 * FanouAGA - exemple 01 : l'écran AGA.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Écran 320 x 256 en 256 couleurs, lecture vidéo 64 bits. Chaque ligne a sa
 * couleur : un dégradé 24 bits du ciel de nuit au sable, sans les bandes de
 * l'exemple 00 (12 bits). Un cadre blanc d'un pixel vérifie que l'image est
 * entière et bien alignée. Fondu d'entrée, puis les couleurs défilent (cycle de
 * palette) : Espace met en pause, Échap fait un fondu de sortie et rend la main.
 */
#include <stdio.h>
#include "fanouaga.h"

#define BLANC 255
#define NOIR  254
#define NCIEL 254                  /* couleurs 0 à 253 : le dégradé */

static ULONG pal[256];

/* mélange de deux couleurs 24 bits, t de 0 à n */
static ULONG melange(ULONG a, ULONG b, UWORD t, UWORD n)
{
    ULONG r = (((a >> 16) & 255) * (n - t) + ((b >> 16) & 255) * t) / n;
    ULONG v = (((a >> 8) & 255) * (n - t) + ((b >> 8) & 255) * t) / n;
    ULONG c = ((a & 255) * (n - t) + (b & 255) * t) / n;
    return (r << 16) | (v << 8) | c;
}

static void faire_palette(void)
{
    /* nuit -> pourpre -> orange -> sable -> nuit (boucle, pour le cycle) */
    static const ULONG etapes[5] = { 0x0a1030, 0x5a2a5a, 0xe07030, 0xe8c890, 0x0a1030 };
    UWORD i;
    for (i = 0; i < NCIEL; i++) {
        UWORD seg = (UWORD)(i * 4 / NCIEL), deb = (UWORD)(seg * NCIEL / 4);
        UWORD lon = (UWORD)((seg + 1) * NCIEL / 4 - deb);
        pal[i] = melange(etapes[seg], etapes[seg + 1], (UWORD)(i - deb), lon);
    }
    pal[NOIR] = 0x000000;
    pal[BLANC] = 0xffffff;
}

static void dessiner(fa_bitmap *bm)
{
    UWORD y;
    for (y = 0; y < bm->height; y++) {
        fa_bm_hline(bm, y, (UBYTE)((ULONG)y * NCIEL / bm->height));
        fa_bm_plot(bm, 0, y, BLANC);
        fa_bm_plot(bm, (UWORD)(bm->width - 1), y, BLANC);
    }
    fa_bm_hline(bm, 0, BLANC);
    fa_bm_hline(bm, (UWORD)(bm->height - 1), BLANC);
}

int main(void)
{
    int pause = 0;
    printf("FanouAGA %s - exemple 01 : l'ecran AGA (256 couleurs)\n", FA_VERSION);
    printf("Espace : pause du cycle, Echap : quitter.\n");
    faire_palette();
    if (!fa_screen_open(320, 256, 8)) {
        printf("Pas assez de memoire chip (%lu octets libres).\n", fa_chip_free());
        fa_quit();
        return 20;
    }
    if (!fa_init(FA_NEED_AGA)) { fa_quit(); return 20; }

    fa_pal_level(0);                 /* tout noir avant d'afficher */
    fa_pal_set(pal, 256);
    dessiner(fa_screen_back());
    fa_screen_swap();
    dessiner(fa_screen_back());      /* les deux tampons, pour l'exemple */
    fa_screen_show();
    fa_pal_fade_in(50);              /* une seconde */

    while (!fa_key_pressed(FA_KEY_ESC) && !fa_mouse_left()) {
        fa_wait_vbl();
        if (fa_key_pressed(FA_KEY_SPACE)) pause = !pause;
        if (!pause && (fa_frame() & 1)) fa_pal_rotate(0, NCIEL - 1);
    }
    fa_pal_fade_out(25);
    fa_quit();
    printf("Fin.\n");
    return 0;
}
