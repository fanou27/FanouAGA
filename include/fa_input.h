/*
 * FanouAGA - fa_input.h : clavier, souris et manette.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
<<<<<<< HEAD
 * Clavier (interruption du CIA-A), bouton gauche de la souris, joystick classique
 * (directions, deux boutons) et manette CD32 (THEGAMEPAD de la THEA1200 : 7 boutons).
=======
 * Étape 0 : clavier (interruption du CIA-A) et bouton gauche de la souris.
 * La manette CD32 arrive à l'étape 2.
>>>>>>> origin/main
 */
#ifndef FA_INPUT_H
#define FA_INPUT_H

#include <exec/types.h>

/* quelques codes clavier bruts de l'Amiga */
#define FA_KEY_ESC    0x45
#define FA_KEY_SPACE  0x40
#define FA_KEY_RETURN 0x44
#define FA_KEY_UP     0x4C
#define FA_KEY_DOWN   0x4D
#define FA_KEY_RIGHT  0x4E
#define FA_KEY_LEFT   0x4F
#define FA_KEY_F1     0x50
<<<<<<< HEAD
#define FA_KEY_F2     0x51
=======
>>>>>>> origin/main
#define FA_KEY_F10    0x59

int  fa_key_down(UBYTE code);     /* 1 tant que la touche est enfoncée             */
int  fa_key_pressed(UBYTE code);  /* 1 une seule fois par appui (puis 0)           */
void fa_key_flush(void);          /* oublier les appuis pas encore lus             */
int  fa_mouse_left(void);         /* 1 tant que le bouton gauche est enfoncé       */

<<<<<<< HEAD
/* Joystick : port 1 = celui du joystick (le second port de l'Amiga), 0 = souris. */
#define FA_JOY_UP    0x01
#define FA_JOY_DOWN  0x02
#define FA_JOY_LEFT  0x04
#define FA_JOY_RIGHT 0x08
#define FA_JOY_FIRE  0x10
UWORD fa_joy_read(UWORD port);    /* combinaison des FA_JOY_* tenus en ce moment    */

/* Manette CD32 : les directions (FA_JOY_UP...) et 7 boutons. Sur un joystick
   ordinaire, ROUGE = le bouton de tir et BLEU = le second bouton (broche 9). */
#define FA_PAD_RED     0x0010     /* = FA_JOY_FIRE */
#define FA_PAD_BLUE    0x0020
#define FA_PAD_YELLOW  0x0040
#define FA_PAD_GREEN   0x0080
#define FA_PAD_FORWARD 0x0100     /* gâchette droite */
#define FA_PAD_REVERSE 0x0200     /* gâchette gauche */
#define FA_PAD_PLAY    0x0400
#define FA_PAD_CD32    0x8000     /* indique qu'une manette CD32 a répondu */
UWORD fa_pad_read(UWORD port);

=======
>>>>>>> origin/main
#endif
