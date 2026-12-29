/*
 * FanouAGA - fa_time.h : le temps, compté en trames (1/50 s en PAL).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 * Fonctionne seulement entre fa_init() et fa_quit().
 */
#ifndef FA_TIME_H
#define FA_TIME_H

#include <exec/types.h>

ULONG fa_frame(void);       /* nombre de trames depuis fa_init()          */
void  fa_wait_vbl(void);    /* attendre le début de la trame suivante     */
void  fa_wait_frames(UWORD n);   /* attend n trames (50 par seconde en PAL) */
UWORD fa_vpos(void);        /* ligne que le faisceau est en train de tracer */
/* Lignes balayées depuis la trame « depuis » (fa_frame()), trames sautées comprises :
   313 lignes = une trame PAL. Pour mesurer le temps pris par une image. */
ULONG fa_lines_since(ULONG depuis);

#endif
