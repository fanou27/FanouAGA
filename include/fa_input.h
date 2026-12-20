/*
 * FanouAGA - fa_input.h : clavier, souris et manette.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Étape 0 : clavier (interruption du CIA-A) et bouton gauche de la souris.
 * La manette CD32 arrive à l'étape 2.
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
#define FA_KEY_F10    0x59

int  fa_key_down(UBYTE code);     /* 1 tant que la touche est enfoncée             */
int  fa_key_pressed(UBYTE code);  /* 1 une seule fois par appui (puis 0)           */
void fa_key_flush(void);          /* oublier les appuis pas encore lus             */
int  fa_mouse_left(void);         /* 1 tant que le bouton gauche est enfoncé       */

#endif
