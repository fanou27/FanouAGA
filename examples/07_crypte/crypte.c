/*
 * FanouAGA - exemple 07 : La Crypte, une petite démo d'exploration en AGA.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Six salles d'une crypte de château, vues de face (images 320 x 176 en 128 couleurs,
 * couleurs 0 à 127, palette chargée à chaque salle), un panneau en bas (couleurs 128 à 143)
 * avec le nom de la salle, sa description, une boussole des sorties et l'inventaire.
 * On va d'une salle à l'autre à la manette (haut = nord, bas = sud, gauche = ouest,
 * droite = est), Tir pour agir (prendre, lire), Échap pour quitter. Une ambiance sonore
 * (crypte.mod, fabriqué par tools/ambiance_mod.py) tourne en boucle.
 *
 * Le plan :                        [6 Chapelle]
 *                                       | porte fermée à clé
 *                 [3 Ossuaire] --- [5 Sarcophage]
 *                       |               |
 *                 [2 Couloir]  ---  [4 Cachot]  (la clé)
 *                       |
 *                 [1 Escalier]
 *
 * Fichiers à côté du programme : salle1.fai ... salle6.fai, salle5o.fai (la porte ouverte),
 * crypte.mod, police.faf. Les images viennent de images/*.png (make crypte les convertit) :
 * on peut les redessiner, il suffit de garder 320 x 176.
 */
#include <stdio.h>
#include <string.h>
#include "fanouaga.h"

enum { NORD, SUD, EST, OUEST };

typedef struct {
    const char *nom;
    const char *texte[3];
    signed char sortie[4];          /* salle (0 à 5) ou -1, dans l'ordre N, S, E, O */
} salle;

static const salle salles[6] = {
    { "Bas de l'escalier",
      { "Les marches humides s'arrêtent.",
        "Une torche fume contre le mur ;",
        "au nord, une grille entrouverte." },          {  1, -1, -1, -1 } },
    { "Couloir des torches",
      { "Deux torches, un long couloir.",
        "Arche au nord, passage à l'est.",
        "Quelque chose gratte au loin..." }, {  2,  0,  3, -1 } },
    { "Ossuaire",
      { "Des crânes vous fixent depuis",
        "leurs niches. Des os au sol.",
        "Un passage s'ouvre à l'est." },                          { -1,  1,  4, -1 } },
    { "Cachot",
      { "Des chaînes pendent au mur.",
        "De la paille pourrie au sol.",
        "Une herse levée mène au nord." },                      {  4, -1, -1,  1 } },
    { "Salle du sarcophage",
      { "Un sarcophage de pierre. Au",
        "nord, une porte cloutée ; à",
        "l'ouest, l'ossuaire." },              {  5,  3, -1,  2 } },
    { "Chapelle oubliée",
      { "Un vitrail filtre une lueur.",
        "Sur l'autel, entre deux cierges,",
        "un vieux manuscrit ouvert." },                     { -1,  4, -1, -1 } },
};

/* couleurs du panneau (128 à 143) */
#define C_FOND   128
#define C_CADRE  129
#define C_OMBRE  130
#define C_BLANC  131
#define C_JAUNE  132
#define C_ORANGE 133
#define C_ETEINT 134
#define C_OR     135
#define C_OR2    136
#define C_LIGNE  137

#define PANNEAU_Y 176

static fa_image  *img[7];            /* 0..5 : les salles, 6 : la porte ouverte */
static fa_font   *police;
static fa_module *musique;
static ULONG      pal[256];
static int        ici, cle, cle_au_sol = 1, porte_ouverte, lu;
static char       message[64];

/* petits traits (fa_bm_hline trace une ligne entière) */
static void trait_h(fa_bitmap *bm, UWORD x0, UWORD x1, UWORD y, UBYTE c) { for (; x0 <= x1; x0++) fa_bm_plot(bm, x0, y, c); }
static void trait_v(fa_bitmap *bm, UWORD x, UWORD y0, UWORD y1, UBYTE c) { for (; y0 <= y1; y0++) fa_bm_plot(bm, x, y0, c); }

static fa_image *image_salle(int n) { return (n == 4 && porte_ouverte) ? img[6] : img[n]; }

static void texte(fa_bitmap *bm, WORD x, WORD y, const char *t, UBYTE c)
{
    fa_text_draw(bm, police, (WORD)(x + 1), (WORD)(y + 1), t, C_OMBRE);
    fa_text_draw(bm, police, x, y, t, c);
}

/* La clé posée sur la paille du cachot : 14 x 6 pixels, dessinés à la main. */
static void dessiner_cle(fa_bitmap *bm, UWORD x0, UWORD y0)
{
    static const char *motif[6] = {
        " ###          ",
        "#   #########.",
        "#   #  #  #  .",
        "#   #  #  #   ",
        " ###          ",
        "              " };
    UWORD x, y;
    for (y = 0; y < 6; y++)
        for (x = 0; x < 14; x++) {
            char m = motif[y][x];
            if (m == '#') fa_bm_plot(bm, (UWORD)(x0 + x), (UWORD)(y0 + y), C_OR);
            else if (m == '.') fa_bm_plot(bm, (UWORD)(x0 + x), (UWORD)(y0 + y), C_OR2);
        }
}

static void boussole(fa_bitmap *bm)
{
    const signed char *s = salles[ici].sortie;
    UWORD x = 286, y = 196;
    trait_h(bm, (UWORD)(x - 12), (UWORD)(x + 12), (UWORD)(y + 6), C_CADRE);
    trait_v(bm, (UWORD)(x), (UWORD)(y - 6), (UWORD)(y + 18), C_CADRE);
    texte(bm, (WORD)(x - 3), (WORD)(y - 19), "N", s[NORD]  >= 0 ? C_JAUNE : C_ETEINT);
    texte(bm, (WORD)(x - 3), (WORD)(y + 19), "S", s[SUD]   >= 0 ? C_JAUNE : C_ETEINT);
    texte(bm, (WORD)(x + 16), (WORD)(y),     "E", s[EST]   >= 0 ? C_JAUNE : C_ETEINT);
    texte(bm, (WORD)(x - 25), (WORD)(y),     "O", s[OUEST] >= 0 ? C_JAUNE : C_ETEINT);
}

static void dessiner(fa_bitmap *bm)
{
    UWORD y;
    int i;
    fa_image_draw(bm, image_salle(ici), 0, 0);
    if (ici == 3 && cle_au_sol) dessiner_cle(bm, 118, 150);
    for (y = PANNEAU_Y; y < 256; y++) fa_bm_hline(bm, y, C_FOND);
    fa_bm_hline(bm, PANNEAU_Y, C_CADRE);
    fa_bm_hline(bm, (UWORD)(PANNEAU_Y + 1), C_LIGNE);
    fa_bm_hline(bm, 255, C_CADRE);
    trait_v(bm, 258, (UWORD)(PANNEAU_Y + 6), 250, C_LIGNE);
    texte(bm, 6, (WORD)(PANNEAU_Y + 4), salles[ici].nom, C_JAUNE);
    for (i = 0; i < 3; i++)
        texte(bm, 6, (WORD)(PANNEAU_Y + 19 + i * 13), salles[ici].texte[i], C_BLANC);
    if (message[0]) texte(bm, 6, (WORD)(PANNEAU_Y + 60), message, C_ORANGE);
    boussole(bm);
    if (cle) dessiner_cle(bm, 296, 243);
}

static void montrer(void)
{
    dessiner(fa_screen_back());
    fa_screen_swap();
}

/* Changer de salle : fondu au noir, nouvelle image et nouvelle palette, fondu. */
static void aller(int n)
{
    fa_image *im;
    UWORD i;
    fa_pal_fade_out(12);
    ici = n;
    im = image_salle(ici);
    for (i = 0; i < 128; i++) pal[i] = i < im->ncolors ? im->rgb[i] : 0;
    fa_pal_set(pal, 256);
    fa_pal_level(0);
    montrer();
    fa_pal_fade_in(12);
}

static void dire(const char *m)
{
    strncpy(message, m, sizeof message - 1);
    montrer();
}

static void bouger(int dir)
{
    int n = salles[ici].sortie[dir];
    message[0] = 0;
    if (n < 0) { dire("Un mur vous barre la route."); return; }
    if (ici == 4 && dir == NORD && !porte_ouverte) {
        if (!cle) { dire("La porte est fermée à clé."); return; }
        porte_ouverte = 1;
        dire("La clé tourne... la porte s'ouvre.");
        for (n = 0; n < 75; n++) fa_wait_vbl();
        message[0] = 0;
        aller(4);                       /* la même salle, porte ouverte */
        return;
    }
    aller(n);
}

static void agir(void)
{
    if (ici == 3 && cle_au_sol) { cle_au_sol = 0; cle = 1; dire("Vous prenez une vieille clé."); }
    else if (ici == 5 && !lu)   { lu = 1; dire("Le manuscrit ! Fin de la démo."); }
    else if (ici == 4)          dire("Le couvercle est trop lourd.");
    else                        dire("Rien d'intéressant ici.");
}

int main(void)
{
    static const char *noms[7] = { "salle1.fai", "salle2.fai", "salle3.fai", "salle4.fai",
                                   "salle5.fai", "salle6.fai", "salle5o.fai" };
    UWORD avant = 0xFFFF, j, now, i;
    printf("FanouAGA %s - exemple 07 : La Crypte\n", FA_VERSION);
    if (!(police = fa_font_load("police.faf"))) { printf("police.faf introuvable.\n"); fa_quit(); return 20; }
    for (i = 0; i < 7; i++)
        if (!(img[i] = fa_image_load(noms[i], FA_MEM_ANY))) { printf("%s introuvable.\n", noms[i]); fa_quit(); return 20; }
    musique = fa_mod_load("crypte.mod");                 /* facultative */
    if (!fa_screen_open(320, 256, 8)) { printf("Pas assez de memoire chip.\n"); fa_quit(); return 20; }
    if (!fa_init(FA_NEED_AGA)) { fa_quit(); return 20; }
    if (musique && fa_audio_init()) { fa_mod_volume(52); fa_mod_play(musique, 0); }

    pal[C_FOND] = 0x15110E;  pal[C_CADRE] = 0x8A6A3A;  pal[C_OMBRE] = 0x050304;
    pal[C_BLANC] = 0xD8D0C0; pal[C_JAUNE] = 0xF0C860;  pal[C_ORANGE] = 0xF08A3A;
    pal[C_ETEINT] = 0x4A4038; pal[C_OR] = 0xD8A838;    pal[C_OR2] = 0x8A6420;
    pal[C_LIGNE] = 0x3A2E22;
    fa_pal_level(0);
    dessiner(fa_screen_back());
    fa_screen_swap();
    fa_screen_show();
    aller(0);
    fa_key_flush();

    for (;;) {
        fa_wait_vbl();
        j = fa_pad_read(1) | fa_joy_read(1);
        now = j & ~avant;
        avant = j;
        if (fa_key_pressed(FA_KEY_ESC)) break;
        if ((now & FA_JOY_UP)    || fa_key_pressed(FA_KEY_UP))    bouger(NORD);
        else if ((now & FA_JOY_DOWN)  || fa_key_pressed(FA_KEY_DOWN))  bouger(SUD);
        else if ((now & FA_JOY_RIGHT) || fa_key_pressed(FA_KEY_RIGHT)) bouger(EST);
        else if ((now & FA_JOY_LEFT)  || fa_key_pressed(FA_KEY_LEFT))  bouger(OUEST);
        else if ((now & FA_JOY_FIRE)  || fa_key_pressed(FA_KEY_SPACE) || fa_key_pressed(FA_KEY_RETURN)) agir();
    }
    fa_pal_fade_out(30);
    fa_quit();
    printf("Au revoir.\n");
    return 0;
}
