/*
 * FanouAGA - fa_splash.h : l'écran de démarrage des jeux faits avec AmigaStudio (0.21.0).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Trois secondes : le coyote dans son badge bleu nuit et orange, « Jeu développé avec
 * AmigaStudio By Fanou ». Le bouton de la manette, Espace ou Entrée l'abrègent.
 * À appeler une fois, après fa_screen_open() et fa_init() (écran d'au moins 4 plans).
 * Au retour, les deux tampons sont effacés et la palette est au noir (fa_pal_level(0)) :
 * le jeu pose sa palette avec fa_pal_set() puis fa_pal_fade_in().
 */
#ifndef FA_SPLASH_H
#define FA_SPLASH_H
void fa_splash(void);   /* l'écran de démarrage « Jeu développé avec AmigaStudio By Fanou », 3 s (A ou Espace pour passer) */
#endif
