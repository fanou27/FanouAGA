/*
 * FanouAGA - fa_mem.h : allocation de la mémoire.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Tous les blocs sont mis à zéro et alignés sur 8 octets (ce qu'exige la lecture
 * vidéo 64 bits de l'AGA). fa_free_all() libère tout d'un coup ; fa_quit()
 * l'appelle de lui-même. À n'utiliser qu'avant fa_init() (le système doit tourner).
 */
#ifndef FA_MEM_H
#define FA_MEM_H

#include <exec/types.h>

void *fa_alloc_chip(ULONG taille);   /* mémoire chip : écrans, copper, graphismes, sons */
void *fa_alloc(ULONG taille);        /* n'importe quelle mémoire (fast si elle existe)   */
void  fa_free_all(void);
ULONG fa_mem_used(void);             /* octets alloués par FanouAGA (pour le budget)    */

#endif
