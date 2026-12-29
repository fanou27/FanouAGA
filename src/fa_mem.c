/*
 * FanouAGA - fa_mem.c : allocation de la mémoire, libérée d'un seul coup.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include <exec/memory.h>
#include <proto/exec.h>
#include "fanouaga.h"

/* Chaque bloc commence par un en-tête de 8 octets (bloc suivant, taille) :
   AllocMem() rend des adresses multiples de 8, la zone utile l'est donc aussi. */
struct bloc { struct bloc *suivant; ULONG taille; };

static struct bloc *blocs;
static ULONG utilise;

static void *allouer(ULONG taille, ULONG genre)
{
    struct bloc *b;
    ULONG total = taille + sizeof(struct bloc);
    b = (struct bloc *)AllocMem(total, genre | MEMF_CLEAR);
    if (!b) return NULL;
    b->suivant = blocs;
    b->taille = total;
    blocs = b;
    utilise += total;
    return b + 1;
}

void *fa_alloc_chip(ULONG taille) { return allouer(taille, MEMF_CHIP); }
void *fa_alloc(ULONG taille)      { return allouer(taille, MEMF_ANY); }
ULONG fa_mem_used(void)           { return utilise; }

void fa_free_all(void)
{
    while (blocs) {
        struct bloc *b = blocs;
        blocs = b->suivant;
        FreeMem(b, b->taille);
    }
    utilise = 0;
}
