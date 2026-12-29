/*
 * FanouAGA - fa_sys.h : prise de contrôle de la machine et retour au système.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * fa_init() coupe le système (multitâche, interruptions, DMA) et installe les
 * interruptions de FanouAGA : la trame (VBL, 50 fois par seconde en PAL) et le
 * clavier. fa_quit() remet tout comme avant : le Workbench réapparaît intact.
 *
 * Règles :
 *  - tout ce qui passe par le système (charger un fichier, printf, allouer de la
 *    mémoire) se fait AVANT fa_init() ou APRÈS fa_quit() ;
 *  - toujours appeler fa_quit() avant de quitter, même en cas d'erreur
 *    (fa_quit() ne fait rien si fa_init() a échoué).
 */
#ifndef FA_SYS_H
#define FA_SYS_H

#include <exec/types.h>

/* options de fa_init() */
#define FA_NEED_AGA 0x0001   /* refuser de démarrer sans chipset AGA      */
#define FA_NEED_PAL 0x0002   /* refuser de démarrer sur une machine NTSC  */

/* Prend le contrôle de la machine. Renvoie 1 si c'est fait, 0 sinon (le message
   d'erreur a déjà été affiché dans la fenêtre Shell). */
int  fa_init(UWORD options);

/* Rend la machine au système. Sans effet si fa_init() n'a pas réussi. */
void fa_quit(void);

/* 0.17.0 : une PAUSE du jeu pour passer par le système (écrire un fichier : fopen,
   fwrite...), sans rien fermer. Écran vide (gris) et son coupé pendant la pause. Après
   fa_sys_resume() : remontrer l'écran (fa_dpf_show, fa_screen_show...) et relancer la
   musique (fa_mod_play). */
void fa_sys_pause(void);
void fa_sys_resume(void);   /* rend la main au système un instant (après fa_sys_pause) */

/* Ce que fa_init() a trouvé (valables aussi avant, après un fa_detect()). */
void fa_detect(void);
int  fa_has_aga(void);     /* 1 si le chipset est AGA (Lisa)      */
int  fa_is_pal(void);      /* 1 si la machine est réglée en PAL   */

/* Fonction appelée à chaque trame, pendant l'interruption VBL. Elle doit être
   courte (quelques lignes de C) : la musique, un compteur, une palette...
   NULL pour n'en avoir aucune. */
void fa_on_vbl(void (*fonction)(void));

/* Installe une liste copper (en mémoire chip) et met le copper en marche. */
void fa_set_copper(const UWORD *liste);

#endif
