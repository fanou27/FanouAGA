/*
 * FanouAGA - exemple 02 : le blitter et les BOB.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Des balles de 32 x 32 pixels en 256 couleurs rebondissent sur un fond dégradé.
 * À chaque image, pour chaque balle : le blitter recopie le fond là où elle était
 * dans ce tampon (il y a deux images), puis la dessine avec son masque.
 * La barre blanche en bas mesure le temps pris (toute la largeur = une trame : au-delà,
 * le jeu passe à 25 images par seconde).
 * Haut/bas (clavier ou joystick) : plus ou moins de balles. Échap : quitter.
 */
#include <stdio.h>
#include "fanouaga.h"

#define MAXB 40
#define TAILLE 32
#define BLANC 255

static ULONG pal[256];
static fa_bob balle;
static fa_bitmap *fond;
static WORD bx[MAXB], by[MAXB], vx[MAXB], vy[MAXB];
static fa_rect efface[2][MAXB];

/* Une balle dessinée au processeur : 32 x 32, ombrage radial avec les couleurs 128-191. */
static int faire_balle(void)
{
    UWORD mots = TAILLE / 16, plans = 8, x, y, p;
    ULONG octets = (ULONG)mots * 2 * TAILLE * plans;
    balle.data = (UBYTE *)fa_alloc_chip(octets + 2);   /* +2 : lecture d'un mot de plus */
    balle.mask = (UBYTE *)fa_alloc_chip(octets + 2);
    if (!balle.data || !balle.mask) return 0;
    balle.width = balle.height = TAILLE;
    balle.words = mots;
    balle.ax = balle.ay = TAILLE / 2;
    for (y = 0; y < TAILLE; y++)
        for (x = 0; x < TAILLE; x++) {
            int dx = x - 15, dy = y - 15, d2 = dx * dx + dy * dy;
            if (d2 < 15 * 15) {
                int lx = x - 10, ly = y - 10, l = lx * lx + ly * ly;   /* reflet en haut à gauche */
                UBYTE c = (UBYTE)(128 + (l > 63 * 16 ? 63 : l / 16));
                for (p = 0; p < plans; p++) {
                    ULONG o = ((ULONG)y * plans + p) * mots * 2 + (x >> 3);
                    UBYTE bit = (UBYTE)(0x80 >> (x & 7));
                    balle.mask[o] |= bit;
                    if (c & (1 << p)) balle.data[o] |= bit;
                }
            }
        }
    return 1;
}

static void faire_palette(void)
{
    UWORD i;
    for (i = 0; i < 128; i++)                    /* fond : du bleu nuit au violet */
        pal[i] = FA_RGB(10 + i / 3, 8 + i / 8, 40 + i);
    for (i = 0; i < 64; i++)                     /* balle : du blanc à l'orange foncé */
        pal[128 + i] = FA_RGB(255 - i * 2, 230 - i * 3, 180 - i * 2 - (i > 40 ? 40 : i));
    pal[BLANC] = 0xffffff;
}

/* barre : 40 octets = une trame ; au-delà, elle est pleine (l'image a pris plus d'une trame) */
static void barre(fa_bitmap *bm, ULONG lignes)
{
    UWORD y, p, i, n = (UWORD)(lignes >= 313 ? 40 : lignes * 40 / 313);
    for (y = 252; y < 255; y++) {
        UBYTE *o = bm->planes + (ULONG)y * bm->modulo;
        for (p = 0; p < bm->depth; p++, o += bm->rowbytes)
            for (i = 0; i < 40; i++) o[i] = (UBYTE)(i < n ? 0xff : 0);
    }
}

int main(void)
{
    int n = 8, i, t = 0;
    UWORD avant = 0;
    ULONG lignes = 0, debut;
    printf("FanouAGA %s - exemple 02 : le blitter et les BOB\n", FA_VERSION);
    printf("Haut/bas : nombre de balles (1 a %d), Echap : quitter.\n", MAXB);
    faire_palette();
    if (!fa_screen_open(320, 256, 8) || !(fond = fa_bitmap_alloc()) || !faire_balle()) {
        printf("Pas assez de memoire chip.\n");
        fa_quit();
        return 20;
    }
    for (i = 0; i < MAXB; i++) {                 /* positions et vitesses pseudo-aléatoires */
        bx[i] = (WORD)(20 + (i * 73) % 280);
        by[i] = (WORD)(20 + (i * 41) % 200);
        vx[i] = (WORD)((i % 5) - 2 ? (i % 5) - 2 : 1);
        vy[i] = (WORD)((i % 3) + 1);
    }
    if (!fa_init(FA_NEED_AGA)) { fa_quit(); return 20; }

    for (i = 0; i < 248; i++) fa_bm_hline(fond, (UWORD)i, (UBYTE)(i / 2));
    fa_pal_level(0);
    fa_pal_set(pal, 256);
    fa_blit_copy(fa_screen_back(), fond);
    fa_blit_copy(fa_screen_front(), fond);
    fa_screen_show();
    fa_pal_fade_in(30);

    debut = fa_frame();
    while (!fa_key_pressed(FA_KEY_ESC) && !fa_mouse_left()) {
        fa_bitmap *b = fa_screen_back();
        UWORD pad = fa_pad_read(1), nouveau = (UWORD)(pad & ~avant);
        avant = pad;
        if ((fa_key_pressed(FA_KEY_UP) || (nouveau & FA_JOY_UP)) && n < MAXB) n++;
        if ((fa_key_pressed(FA_KEY_DOWN) || (nouveau & FA_JOY_DOWN)) && n > 1) {
            n--;
            fa_blit_copy_rect(b, fond, &efface[t][n]);          /* la balle retirée */
            fa_blit_copy_rect(fa_screen_front(), fond, &efface[t ^ 1][n]);
            efface[0][n].words = efface[1][n].words = 0;
        }
        for (i = 0; i < n; i++) fa_blit_copy_rect(b, fond, &efface[t][i]);   /* effacer */
        for (i = 0; i < n; i++) {                                           /* bouger, dessiner */
            bx[i] = (WORD)(bx[i] + vx[i]);
            by[i] = (WORD)(by[i] + vy[i]);
            if (bx[i] < 16 || bx[i] > 304) vx[i] = (WORD)-vx[i];
            if (by[i] < 16 || by[i] > 230) vy[i] = (WORD)-vy[i];
            fa_bob_draw(b, &balle, bx[i], by[i], &efface[t][i]);
        }
        barre(b, lignes);
        fa_blit_wait();
        lignes = fa_lines_since(debut);
        fa_screen_swap();
        debut = fa_frame();
        t ^= 1;
    }
    fa_pal_fade_out(25);
    fa_quit();
    printf("Fin : %d balles a la sortie.\n", n);
    return 0;
}
