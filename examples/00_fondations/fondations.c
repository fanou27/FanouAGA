/*
 * FanouAGA - exemple 00 : les fondations.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Prend le contrôle de la machine, change la couleur du fond à chaque trame et
 * fait monter et descendre une barre dessinée par le copper. Échap (ou le bouton
 * gauche de la souris) rend la main : le Workbench doit réapparaître intact.
 */
#include <stdio.h>
#include "fanouaga.h"

#define LIGNES_BARRE 16
#define HAUT  0x40          /* plus haute ligne de la barre (ligne vidéo PAL) */
#define BAS   0xE8          /* plus basse                                    */

/* Teintes du fond : un tour du cercle des couleurs en 96 pas, en 12 bits (RVB 4-4-4). */
static UWORD teinte(UWORD pas)
{
    UWORD s = pas / 16, f = pas % 16, r, v, b;   /* 6 secteurs de 16 pas */
    UWORD m = 15 - f;
    switch (s) {
    case 0:  r = 15; v = f;  b = 0;  break;
    case 1:  r = m;  v = 15; b = 0;  break;
    case 2:  r = 0;  v = 15; b = f;  break;
    case 3:  r = 0;  v = m;  b = 15; break;
    case 4:  r = f;  v = 0;  b = 15; break;
    default: r = 15; v = 0;  b = m;  break;
    }
    /* un fond sombre, pour reposer les yeux */
    return (UWORD)(((r / 3) << 8) | ((v / 3) << 4) | (b / 3));
}

/* Dégradé métallique de la barre, du bord au centre puis au bord. */
static const UWORD barre[LIGNES_BARRE] = {
    0x420, 0x730, 0xa50, 0xc70, 0xe90, 0xfb3, 0xfd7, 0xffe,
    0xffe, 0xfd7, 0xfb3, 0xe90, 0xc70, 0xa50, 0x730, 0x420
};

static UWORD *cop;          /* liste copper, en mémoire chip */
static UWORD *fond_haut;    /* mot de la couleur du fond en haut de l'écran */
static UWORD *barre_debut;  /* début de la barre dans la liste */

/* Liste copper : réglages de l'écran, couleur du fond, puis la barre ligne à ligne.
   Une ligne de barre = WAIT (2 mots) + MOVE COLOR00 (2 mots). */
static int construire_copper(void)
{
    UWORD *c;
    int i;
<<<<<<< HEAD
    cop = (UWORD *)fa_alloc_chip((14 + LIGNES_BARRE * 4 + 4 + 2) * sizeof(UWORD));
=======
    cop = (UWORD *)fa_alloc_chip((12 + LIGNES_BARRE * 4 + 4 + 2) * sizeof(UWORD));
>>>>>>> origin/main
    if (!cop) return 0;
    c = cop;
    *c++ = FA_FMODE;   *c++ = 0x0000;
    *c++ = FA_BPLCON0; *c++ = 0x0200;
    *c++ = FA_BPLCON3; *c++ = 0x0c00;
<<<<<<< HEAD
    *c++ = 0x1C07;     *c++ = 0xFFFE;          /* WAIT ligne $1C : laisse au processeur le temps
                                                  de mettre la liste à jour après la trame */
=======
>>>>>>> origin/main
    *c++ = FA_COLOR00; fond_haut = c; *c++ = 0x000;
    *c++ = FA_BPLCON4; *c++ = 0x0011;
    *c++ = FA_BPLCON2; *c++ = 0x0000;
    barre_debut = c;
    for (i = 0; i < LIGNES_BARRE; i++) {
        *c++ = 0x0001; *c++ = 0xFFFE;          /* WAIT, ligne remplie plus tard */
        *c++ = FA_COLOR00; *c++ = barre[i];
    }
    *c++ = 0x0001; *c++ = 0xFFFE;              /* WAIT après la barre */
    *c++ = FA_COLOR00; *c++ = 0x000;           /* couleur du fond, remplie plus tard */
    *c++ = 0xFFFF; *c++ = 0xFFFE;              /* fin de la liste */
    return 1;
}

/* Place la barre à la ligne y et règle la couleur du fond. */
static void mettre_a_jour(UWORD y, UWORD fond)
{
    UWORD *c = barre_debut;
    int i;
    *fond_haut = fond;
    for (i = 0; i <= LIGNES_BARRE; i++, c += 4)
        c[0] = (UWORD)(((y + i) << 8) | 0x07);  /* WAIT ligne y+i, colonne 7 */
    c[-1] = fond;                               /* couleur après la barre */
}

int main(void)
{
    ULONG trames;
    UWORD y = HAUT, sens = 1;

    printf("FanouAGA %s - exemple 00 : les fondations\n", FA_VERSION);
    fa_detect();
    printf("Chipset %s, affichage %s.\n", fa_has_aga() ? "AGA" : "OCS/ECS",
           fa_is_pal() ? "PAL" : "NTSC");
    printf("Echap ou bouton gauche de la souris pour revenir.\n");

    if (!construire_copper()) {
        printf("Pas assez de memoire chip.\n");
        fa_quit();
        return 20;
    }
    mettre_a_jour(y, 0);

    if (!fa_init(FA_NEED_AGA)) {
        fa_quit();
        return 20;
    }
    fa_set_copper(cop);

    while (!fa_key_pressed(FA_KEY_ESC) && !fa_mouse_left()) {
        fa_wait_vbl();
        /* La barre monte et descend de 2 lignes par trame. */
        if (sens) { y += 2; if (y >= BAS)  sens = 0; }
        else      { y -= 2; if (y <= HAUT) sens = 1; }
        mettre_a_jour(y, teinte((UWORD)((fa_frame() / 2) % 96)));
    }

    trames = fa_frame();
    fa_quit();
    printf("Retour au systeme apres %lu trames (%lu s).\n", trames, trames / 50);
    return 0;
}
