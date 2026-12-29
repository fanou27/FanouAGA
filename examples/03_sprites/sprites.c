/*
 * FanouAGA - exemple 03 : les sprites AGA et le texte.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Quatre paires de sprites attachés (64 pixels de large, 15 couleurs) se promènent
 * au-dessus d'un écran 256 couleurs ; la paire 0 suit le joystick ou les flèches.
 * Le texte vient de la police police.faf (tools/fa_police.py). Les sprites ne
 * coûtent rien au blitter : la barre de temps reste au minimum.
 * Un trait vertical blanc dans l'image à x = 100 et la colonne 0 de la paire 3
 * placée à x = 100 doivent coïncider (contrôle de la position des sprites).
 */
#include <stdio.h>
#include "fanouaga.h"

static ULONG pal[256];
static fa_sprpair *p[4];
static fa_font *police;

/* un anneau de 15 couleurs : la couleur dépend de la distance au centre */
static void anneau(fa_sprpair *s)
{
    UWORD x, y;
    for (y = 0; y < 32; y++)
        for (x = 0; x < 64; x++) {
            int dx = (int)x - 32, dy = ((int)y - 16) * 2, d = dx * dx + dy * dy;
            if (d < 31 * 31 && d > 8 * 8) fa_pair_plot(s, x, y, (UBYTE)(1 + (d / 70) % 15));
        }
}

int main(void)
{
    int i;
    WORD x = 40, y = 60;
    UWORD t = 0;
    printf("FanouAGA %s - exemple 03 : sprites AGA et texte. Echap : quitter.\n", FA_VERSION);
    for (i = 0; i < 240; i++) pal[i] = FA_RGB(10 + i / 6, 12 + i / 5, 40 + i / 2);   /* fond bleu */
    for (i = 0; i < 15; i++) pal[241 + i] = FA_RGB(255 - i * 12, 120 + i * 8, 40 + i * 14);   /* sprites */
    pal[239] = 0xffffff;
    if (!(police = fa_font_load("police.faf"))) { fa_quit(); return 20; }
    if (!fa_screen_open(320, 256, 8)) { fa_quit(); return 20; }
    for (i = 0; i < 4; i++) if (!(p[i] = fa_pair_alloc((UWORD)i, 32))) { fa_quit(); return 20; }
    if (!fa_init(FA_NEED_AGA)) { fa_quit(); return 20; }

    for (i = 0; i < 4; i++) anneau(p[i]);
    fa_pair_clear(p[3]);
    fa_text_pair(p[3], police, 0, 10, "Sprite 3", 1);
    for (i = 0; i < 32; i++) fa_pair_plot(p[3], 0, (UWORD)i, 15);      /* colonne 0 du sprite */
    for (i = 0; i < 2; i++) {
        fa_bitmap *b = i ? fa_screen_front() : fa_screen_back();
        UWORD l;
        for (l = 0; l < 256; l++) fa_bm_hline(b, l, (UBYTE)(l * 239 / 256));
        for (l = 150; l < 230; l++) fa_bm_plot(b, 100, l, 239);       /* repère à x = 100 */
        fa_text_draw(b, police, 10, 8, "FanouAGA : sprites AGA de 64 pixels, 15 couleurs.", 239);
        fa_text_draw(b, police, 10, 22, "Accents : é è à ç ê ô û ï - joystick : la paire 0.", 239);
    }
    fa_pal_level(0);
    fa_pal_set(pal, 256);
    fa_screen_show();
    fa_pal_fade_in(25);

    while (!fa_key_pressed(FA_KEY_ESC) && !fa_mouse_left()) {
        UWORD j = fa_pad_read(1);
        if ((j & FA_JOY_LEFT) || fa_key_down(FA_KEY_LEFT)) x -= 2;
        if ((j & FA_JOY_RIGHT) || fa_key_down(FA_KEY_RIGHT)) x += 2;
        if ((j & FA_JOY_UP) || fa_key_down(FA_KEY_UP)) y -= 2;
        if ((j & FA_JOY_DOWN) || fa_key_down(FA_KEY_DOWN)) y += 2;
        t++;
        fa_pair_move(p[0], x, y);
        fa_pair_move(p[1], (WORD)(130 + ((t * 3) % 200) / 2), (WORD)(70 + (t % 120)));
        fa_pair_move(p[2], (WORD)(220 - (t % 180)), (WORD)(180 - (t % 100)));
        fa_pair_move(p[3], 100, 170);
        fa_wait_vbl();
    }
    fa_pal_fade_out(20);
    fa_quit();
    return 0;
}
