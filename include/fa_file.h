/*
 * FanouAGA - fa_file.h : chargement des fichiers.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Passe par dos.library : à utiliser AVANT fa_init() (le système doit tourner).
 * Les chemins sont relatifs au répertoire courant (celui du Shell, ou celui du
 * programme quand il est lancé depuis le Workbench).
 */
#ifndef FA_FILE_H
#define FA_FILE_H

#include <exec/types.h>

#define FA_MEM_ANY  0      /* n'importe quelle mémoire (fast si possible) */
#define FA_MEM_CHIP 1      /* mémoire chip : ce que voient blitter, copper, Paula */

void *fa_load(const char *nom, int memoire, ULONG *taille);   /* NULL en cas d'erreur (message affiché) */
int   fa_wb_close(void);    /* ferme le Workbench pour libérer de la chip ; 1 si c'est fait */
ULONG fa_chip_free(void);   /* mémoire chip libre, en octets */

#endif
