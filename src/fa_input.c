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

/* 0.24.0 : le déplacement de la souris depuis le dernier appel. JOY0DAT tient deux compteurs de
   8 bits (x en bas, y en haut) que le matériel avance quand la souris bouge : on garde l'ancienne
   valeur et on fait la différence (un octet signé : la souris ne fait jamais 128 pas en une trame). */
static UWORD souris_avant;
static int souris_pret;
void fa_mouse_move(WORD *dx, WORD *dy)
{
    UWORD d = FA_REG(0x00A);
    if (!souris_pret) { souris_avant = d; souris_pret = 1; }
    *dx = (WORD)(BYTE)((d & 0xff) - (souris_avant & 0xff));
    *dy = (WORD)(BYTE)((d >> 8) - (souris_avant >> 8));
    souris_avant = d;
}

UWORD fa_joy_read(UWORD port)
{
    /* JOY0DAT ($00A) ou JOY1DAT ($00C) : droite = bit 1, gauche = bit 9,
       bas = bit 1 XOR bit 0, haut = bit 9 XOR bit 8. Tir : bit 6 (port 0) ou
       bit 7 (port 1) du port A du CIA-A, actif à 0. */
    UWORD d = FA_REG(port ? 0x00C : 0x00A), r = 0;
    if (d & 0x0002) r |= FA_JOY_RIGHT;
    if (d & 0x0200) r |= FA_JOY_LEFT;
    if (((d >> 1) ^ d) & 0x0001) r |= FA_JOY_DOWN;
    if (((d >> 1) ^ d) & 0x0100) r |= FA_JOY_UP;
    if (!(FA_CIAA_PRA & (port ? 0x80 : 0x40))) r |= FA_JOY_FIRE;
    return r;
}

#define FA_POTGO  0x034
#define FA_POTINP 0x016
#define CIAA_DDRA (*(volatile UBYTE *)0xbfe201UL)

/* Attente d'environ 10 µs : un accès au CIA prend à peu près 1,4 µs. */
static void petite_pause(void)
{
    volatile UBYTE x;
    int i;
    for (i = 0; i < 8; i++) x = FA_CIAA_PRA;
    (void)x;
}

UWORD fa_pad_read(UWORD port)
{
    /* Manette CD32 : broche 5 à 0 = le registre à décalage de la manette se charge ;
       broche 6 (le « tir ») devient l'horloge, broche 9 donne un bouton par coup
       d'horloge (0 = appuyé) : bleu, rouge, jaune, vert, droite, gauche, play, puis
       3 bits d'identification (1, 0, 0 lus comme non appuyé, appuyé, appuyé). */
    UBYTE horloge = (UBYTE)(port ? 0x80 : 0x40);
    UWORD donnee = (UWORD)(port ? 0x4000 : 0x0400);
    UWORD r = (UWORD)(fa_joy_read(port) & (FA_JOY_UP | FA_JOY_DOWN | FA_JOY_LEFT | FA_JOY_RIGHT));
    UWORD bits = 0, i;
    static const UWORD ordre[7] = { FA_PAD_BLUE, FA_PAD_RED, FA_PAD_YELLOW, FA_PAD_GREEN,
                                    FA_PAD_FORWARD, FA_PAD_REVERSE, FA_PAD_PLAY };

    FA_CIAA_PRA &= (UBYTE)~horloge;               /* horloge à 0 ...            */
    CIAA_DDRA |= horloge;                         /* ... broche 6 en sortie     */
    FA_REG(FA_POTGO) = (UWORD)(port ? 0x2f00 : 0xf200);   /* broche 5 en sortie, à 0 */
    for (i = 0; i < 10; i++) {
        petite_pause();
        if (!(FA_REG(FA_POTINP) & donnee)) bits |= (UWORD)(1 << i);
        FA_CIAA_PRA |= horloge;                   /* un coup d'horloge */
        FA_CIAA_PRA &= (UBYTE)~horloge;
    }
    FA_REG(FA_POTGO) = 0xff00;                    /* tout en entrée, comme avant */
    CIAA_DDRA &= (UBYTE)~horloge;

    if ((bits & 0x380) == 0x300) {                /* identification : manette CD32 */
        for (i = 0; i < 7; i++) if (bits & (1 << i)) r |= ordre[i];
        return (UWORD)(r | FA_PAD_CD32);
    }
    /* joystick ordinaire : tir sur la broche 6, second bouton sur la broche 9 */
    petite_pause();
    if (!(FA_CIAA_PRA & horloge)) r |= FA_PAD_RED;
    if (!(FA_REG(FA_POTINP) & donnee)) r |= FA_PAD_BLUE;
    return r;
}
