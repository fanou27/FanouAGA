/*
 * FanouAGA - fa_time.c : le temps en trames.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include "fanouaga.h"

extern volatile ULONG fa_frames;      /* augmenté par l'interruption VBL (fa_sys_asm.s) */

ULONG fa_frame(void) { return fa_frames; }

void fa_wait_vbl(void)
{
    ULONG f = fa_frames;
    while (f == fa_frames) ;
}

void fa_wait_frames(UWORD n)
{
    while (n--) fa_wait_vbl();
}

UWORD fa_vpos(void)
{
    /* VPOSR bit 0 = bit 8 de la ligne, VHPOSR octet haut = bits 0 à 7 */
    ULONG v = FA_REG32(FA_VPOSR);
    return (UWORD)((v >> 8) & 0x1ff);
}
<<<<<<< HEAD

ULONG fa_lines_since(ULONG depuis)
{
    ULONG f, v;
    do { f = fa_frames; v = fa_vpos(); } while (f != fa_frames);   /* lecture cohérente */
    return (f - depuis) * 313 + v;
}
=======
>>>>>>> origin/main
