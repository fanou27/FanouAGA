/*
 * FanouAGA - fa_hw.h : adresses des registres du matériel (custom chips et CIA).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Usage interne et pour les curieux : le jeu n'a normalement pas besoin d'écrire
 * dans les registres lui-même, les modules de FanouAGA le font pour lui.
 */
#ifndef FA_HW_H
#define FA_HW_H

#include <exec/types.h>

#define FA_CUSTOM_BASE 0xdff000UL

/* lecture / écriture d'un registre 16 bits ou 32 bits des custom chips */
#define FA_REG(off)    (*(volatile UWORD *)(FA_CUSTOM_BASE + (off)))
#define FA_REG32(off)  (*(volatile ULONG *)(FA_CUSTOM_BASE + (off)))   /* un registre 32 bits du matériel (à l'adresse $DFF000 + off) */

/* registres utilisés (décalages depuis $DFF000) */
#define FA_DMACONR  0x002
#define FA_VPOSR    0x004
#define FA_VHPOSR   0x006
#define FA_ADKCONR  0x010
#define FA_INTENAR  0x01C
#define FA_INTREQR  0x01E
#define FA_COP1LC   0x080
#define FA_COPJMP1  0x088
#define FA_DIWSTRT  0x08E
#define FA_DIWSTOP  0x090
#define FA_DDFSTRT  0x092
#define FA_DDFSTOP  0x094
#define FA_DMACON   0x096
#define FA_INTENA   0x09A
#define FA_INTREQ   0x09C
#define FA_ADKCON   0x09E
#define FA_BPLCON0  0x100
#define FA_BPLCON1  0x102
#define FA_BPLCON2  0x104
#define FA_BPLCON3  0x106
#define FA_BPL1MOD  0x108
#define FA_BPL2MOD  0x10A
#define FA_BPLCON4  0x10C
#define FA_COLOR00  0x180
#define FA_SPR0CTL  0x142
#define FA_DENISEID 0x07C
#define FA_FMODE    0x1FC

/* bits de DMACON */
#define FA_DMA_SET     0x8000
#define FA_DMA_BLTPRI  0x0400
#define FA_DMA_MASTER  0x0200
#define FA_DMA_RASTER  0x0100
#define FA_DMA_COPPER  0x0080
#define FA_DMA_BLITTER 0x0040
#define FA_DMA_SPRITE  0x0020
#define FA_DMA_BLTBUSY 0x4000

/* bits de INTENA / INTREQ */
#define FA_INT_SET     0x8000
#define FA_INT_MASTER  0x4000
#define FA_INT_VERTB   0x0020
#define FA_INT_PORTS   0x0008

/* CIA-A : port du joystick et de la souris, clavier */
#define FA_CIAA_PRA  (*(volatile UBYTE *)0xbfe001UL)

#endif
