/*
 * FanouAGA - exemple 08 : double champ de jeu, défilement en bandes de parallaxe.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Le décor (PF2) est calculé au démarrage, sans fichier : trois bandes (montagnes
 * lointaines, collines, sol en damier) qui défilent chacune à sa vitesse, par le
 * matériel seulement. Devant (PF1) : deux couches d'étoiles et un panneau fixe.
 * Le fond du ciel est un dégradé copper (une couleur par ligne).
 *
 * Joystick gauche / droite : vitesse ; Tir ou Échap : quitter.
 * F1 : montre les 4 paires de sprites (contrôle du DMA avec DDFSTRT = $18).
 */
#include <stdio.h>
#include "fanouaga.h"

#define L       384               /* largeur du décor qui se répète */
#define JEU_H   216               /* zone qui défile */
#define HAUT    256

static fa_font *police;
static fa_sprpair *paire[4];

/* hauteur d'une ligne de crête, périodique sur L */
static UWORD crete(UWORD x, UWORD base, UWORD amp, UWORD f1, UWORD f2)
{
    /* somme de deux triangles périodiques (pas de flottants) */
    UWORD a = (UWORD)((x * f1) % L), b = (UWORD)((x * f2) % L);
    UWORD ta = a < L / 2 ? a : (UWORD)(L - a), tb = b < L / 2 ? b : (UWORD)(L - b);
    return (UWORD)(base - (ta * amp) / (L / 2) - (tb * amp / 2) / (L / 2));
}

static void decor(fa_bitmap *bm)
{
    UWORD x, y;
    for (x = 0; x < L; x++) {
        UWORD m = crete(x, 80, 40, 2, 5);           /* montagnes : bande 0, lignes 0-79 */
        UWORD c = crete(x, 150, 30, 3, 7);          /* collines  : bande 1, lignes 80-159 */
        for (y = m; y < 80; y++) fa_bm_plot(bm, x, y, (UBYTE)(y < m + 3 ? 3 : 1));
        for (y = c; y < 160; y++) fa_bm_plot(bm, x, y, (UBYTE)(y < c + 3 ? 4 : 2));
        for (y = 160; y < JEU_H; y++) {             /* sol : bande 2, damier en perspective */
            UWORD case_ = (UWORD)(8 + (y - 160) / 2);
            fa_bm_plot(bm, x, y, (UBYTE)((((x / case_) + (y - 160) / 6) & 1) ? 5 : 6));
        }
    }
    /* colonnes de raccord : copie des premières */
    for (y = 0; y < JEU_H; y++) {
        UBYTE *ligne = bm->planes + (ULONG)y * bm->modulo;
        UWORD p;
        for (p = 0; p < 4; p++) {
            UBYTE *o = ligne + p * bm->rowbytes;
            UWORD k;
            for (k = 0; k < bm->rowbytes - L / 8; k++) o[L / 8 + k] = o[k];
        }
    }
}

static void panneau(fa_bitmap *bm)
{
    fa_bm_hline(bm, JEU_H, 4);
    fa_text_draw(bm, police, FA_DPF_MARGE + 8, JEU_H + 6, "FanouAGA 0.10 : fa_dpf + fa_stars", 13);
    fa_text_draw(bm, police, FA_DPF_MARGE + 8, JEU_H + 21, "joystick : vitesse   F1 : sprites", 12);
}

int main(void)
{
    static const fa_dpf_conf conf = { HAUT, L, 3, { 0, 80, 160 }, 1 };
    static const UBYTE loin[] = { 14, 15 }, pres[] = { 13, 12 };
    ULONG x = 0;
    WORD vitesse = 160;             /* 1/256 de pixel par image */
    UWORD y, k, sprites = 0;

    if (!fa_dpf_open(&conf)) { printf("fa_dpf_open : mémoire chip insuffisante\n"); return 20; }
    for (k = 0; k < 4; k++) paire[k] = fa_pair_alloc(k, 16);
    police = fa_font_load("police.faf");
    if (!police || !paire[3]) return 20;
    if (!fa_init(FA_NEED_AGA)) return 20;

    /* PF1 (0-15) : étoiles, panneau ; PF2 (16-31) : le décor */
    fa_pal_color(12, 0x73eff7); fa_pal_color(13, 0xf4f4f4); fa_pal_color(14, 0x94b0c2);
    fa_pal_color(15, 0x566c86); fa_pal_color(4, 0xf08a00);
    fa_pal_color(FA_DPF_PF2 + 1, 0x29366f); fa_pal_color(FA_DPF_PF2 + 3, 0x5d6fb0);
    fa_pal_color(FA_DPF_PF2 + 2, 0x5d275d); fa_pal_color(FA_DPF_PF2 + 4, 0xb13e53);
    fa_pal_color(FA_DPF_PF2 + 5, 0x38b764); fa_pal_color(FA_DPF_PF2 + 6, 0x257179);
    for (k = 1; k < 16; k++) fa_pal_color(240 + k, k & 1 ? 0xffcd75 : 0xef7d57);
    for (y = 0; y < HAUT; y++)
        fa_raster_color(y, y < JEU_H ? FA_RGB(6 + y / 8, 6 + y / 6, 26 + y / 3) : 0x0b0b14);

    decor(fa_dpf_pf2());
    for (k = 0; k < 2; k++) { fa_dpf_swap(); panneau(fa_dpf_back()); }
    for (k = 0; k < 4; k++) {
        UWORD i;
        for (i = 0; i < 16; i++) { fa_pair_plot(paire[k], i, i, 1); fa_pair_plot(paire[k], 15 - i, i, 2); }
        fa_pair_hide(paire[k]);
    }
    fa_stars_zone(FA_DPF_MARGE, FA_DPF_MARGE + 320, 0, JEU_H - 1);
    fa_stars_layer(0, 40, 64, loin, 2);
    fa_stars_layer(1, 16, 400, pres, 2);
    fa_dpf_show();

    for (;;) {
        UWORD j = fa_joy_read(1);
        if ((j & FA_JOY_FIRE) || fa_key_pressed(FA_KEY_ESC)) break;
        if (fa_key_pressed(FA_KEY_F1)) sprites ^= 1;
        if ((j & FA_JOY_RIGHT) && vitesse < 1024) vitesse += 4;
        if ((j & FA_JOY_LEFT) && vitesse > 0) vitesse -= 4;
        x += (ULONG)vitesse;                        /* 1/256 de pixel */
        fa_scroll_set(0, (x >> 6) / 8);             /* montagnes : 1/8 de la vitesse */
        fa_scroll_set(1, (x >> 6) / 3);             /* collines : 1/3 */
        fa_scroll_set(2, x >> 6);                   /* sol : pleine vitesse */
        fa_stars_draw(fa_dpf_back(), fa_dpf_buffer(), (UWORD)vitesse);
        for (k = 0; k < 4; k++) {
            if (sprites) fa_pair_move(paire[k], (WORD)(40 + k * 70), (WORD)(100 + k * 4));
            else fa_pair_hide(paire[k]);
        }
        fa_dpf_swap();
    }
    fa_pal_fade_out(25);
    fa_quit();
    return 0;
}
