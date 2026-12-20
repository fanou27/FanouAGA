/*
 * FanouAGA - fa_input.c : clavier et souris.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include "fanouaga.h"

/* remplis par l'interruption du clavier (fa_input_asm.s) */
volatile UBYTE fa_keys[128];   /* 1 = touche enfoncée               */
volatile UBYTE fa_hits[128];   /* 1 = appui pas encore lu           */

int fa_key_down(UBYTE code) { return fa_keys[code & 0x7f]; }

int fa_key_pressed(UBYTE code)
{
    code &= 0x7f;
    if (!fa_hits[code]) return 0;
    fa_hits[code] = 0;
    return 1;
}

void fa_key_flush(void)
{
    int i;
    for (i = 0; i < 128; i++) fa_keys[i] = fa_hits[i] = 0;
}

int fa_mouse_left(void) { return !(FA_CIAA_PRA & 0x40); }
