/*
 * FanouAGA - exemple 04 : la musique et les bruitages (fa_audio, ptplayer).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Un petit module ProTracker (demo.mod, calculé par tools/demo_son.py) tourne en boucle ;
 * trois bruitages (demo.fsb) se glissent dedans sur la voie la moins occupée.
 *   1 / 2 / 3, ou les boutons rouge / bleu / jaune du pad : un bruitage
 *   haut / bas : volume de la musique        M ou Play : musique en pause / reprise
 *   Échap : quitter
 * La barre orange montre le volume de la musique (les bruitages gardent le leur).
 */
#include <stdio.h>
#include "fanouaga.h"

static ULONG pal[16];
static fa_font *police;
static fa_module *musique;
static fa_sonbank *sons;

static void ecrire(fa_bitmap *b, WORD y, const char *t, UBYTE c) { fa_text_draw(b, police, 16, y, t, c); }

static void effacer(fa_bitmap *b, UWORD x0, UWORD y0, UWORD l, UWORD h)
{
    UWORD x, y;
    for (y = y0; y < y0 + h; y++) for (x = x0; x < x0 + l; x++) fa_bm_plot(b, x, y, 0);
}

static void barre(fa_bitmap *b, UWORD volume)
{
    UWORD x;
    for (x = 0; x < 256; x++) fa_bm_plot(b, (UWORD)(32 + x), 200, (UBYTE)(x < volume * 4 ? 3 : 1));
    for (x = 0; x < 256; x++) fa_bm_plot(b, (UWORD)(32 + x), 201, (UBYTE)(x < volume * 4 ? 3 : 1));
}

int main(void)
{
    int i, pause = 0, a_redessiner = 2;
    UWORD volume = 48, avant;
    char ligne[64];
    printf("FanouAGA %s - exemple 04 : musique et bruitages. Echap : quitter.\n", FA_VERSION);
    pal[0] = FA_RGB(16, 10, 40); pal[1] = FA_RGB(60, 50, 110); pal[2] = 0xffffff; pal[3] = FA_RGB(255, 170, 40);
    if (!(police = fa_font_load("police.faf"))) { fa_quit(); return 20; }
    if (!(musique = fa_mod_load("demo.mod"))) { fa_quit(); return 20; }
    if (!(sons = fa_sons_load("demo.fsb"))) { printf("demo.fsb illisible\n"); fa_quit(); return 20; }
    if (!fa_screen_open(320, 256, 2)) { fa_quit(); return 20; }
    if (!fa_init(0)) { fa_quit(); return 20; }
    fa_audio_init();

    for (i = 0; i < 2; i++) {
        fa_bitmap *b = i ? fa_screen_front() : fa_screen_back();
        ecrire(b, 20, "FanouAGA : la musique et les bruitages", 2);
        ecrire(b, 50, "1 / 2 / 3 ou rouge / bleu / jaune : un bruitage", 2);
        ecrire(b, 66, "haut / bas : volume de la musique", 2);
        ecrire(b, 82, "M ou Play : pause de la musique", 2);
        ecrire(b, 98, "Echap : quitter", 2);
        ecrire(b, 140, "Son : ptplayer, de Frank Wille", 3);
    }
    fa_pal_set(pal, 4);
    fa_screen_show();
    fa_mod_volume(volume);
    fa_mod_play(musique, 0);
    avant = fa_pad_read(1);

    while (!fa_key_pressed(FA_KEY_ESC)) {
        UWORD pad = fa_pad_read(1), nouveau = (UWORD)(pad & ~avant);
        fa_bitmap *b = fa_screen_back();
        avant = pad;
        if (fa_key_pressed(0x01) || (nouveau & FA_PAD_RED))    fa_son_play(sons, 0, 0);
        if (fa_key_pressed(0x02) || (nouveau & FA_PAD_BLUE))   fa_son_play(sons, 1, 0);
        if (fa_key_pressed(0x03) || (nouveau & FA_PAD_YELLOW)) fa_son_play(sons, 2, 0);
        if ((fa_key_down(FA_KEY_UP) || (pad & FA_JOY_UP)) && volume < 64) { fa_mod_volume(++volume); a_redessiner = 2; }
        if ((fa_key_down(FA_KEY_DOWN) || (pad & FA_JOY_DOWN)) && volume > 0) { fa_mod_volume(--volume); a_redessiner = 2; }
        if (fa_key_pressed(0x37) || (nouveau & FA_PAD_PLAY)) { pause = !pause; fa_mod_pause(pause); a_redessiner = 2; }
        if (a_redessiner) {                       /* chacun des deux écrans, une fois */
            a_redessiner--;
            barre(b, volume);
            sprintf(ligne, "Volume musique : %u / 64 %s", volume, pause ? "(pause)" : "");
            effacer(b, 16, 174, 290, 16);
            ecrire(b, 176, ligne, 3);
        }
        fa_screen_swap();
    }
    fa_quit();                                   /* arrête aussi la musique (fa_audio_quit) */
    printf("Retour au systeme.\n");
    return 0;
}
