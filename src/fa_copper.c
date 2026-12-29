/*
 * FanouAGA - fa_copper.c : construction des listes du copper.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include "fanouaga.h"

UWORD *fa_cop_alloc(UWORD nmots) { return (UWORD *)fa_alloc_chip((ULONG)nmots * 2); }

void fa_cop_begin(fa_cop_t *c, UWORD *tampon, UWORD nmots)
{
    c->debut = c->pos = tampon;
    c->fin = tampon + nmots;
    c->apres255 = 0;
    c->deborde = 0;
}

static int place(fa_cop_t *c, UWORD mots)
{
    if (c->pos + mots > c->fin) { c->deborde = 1; return 0; }
    return 1;
}

UWORD *fa_cop_move_ref(fa_cop_t *c, UWORD registre, UWORD valeur)
{
    if (!place(c, 2)) return NULL;
    *c->pos++ = registre & 0x1fe;
    *c->pos = valeur;
    return c->pos++;
}

void fa_cop_move(fa_cop_t *c, UWORD registre, UWORD valeur) { fa_cop_move_ref(c, registre, valeur); }

/* 0.14.0 : attendre une position horizontale précise (x en cycles couleur, pair, <= $E2) */
void fa_cop_wait_x(fa_cop_t *c, UWORD ligne, UWORD x)
{
    if (ligne > 255 && !c->apres255) {
        if (!place(c, 2)) return;
        *c->pos++ = 0xFFDF;
        *c->pos++ = 0xFFFE;
        c->apres255 = 1;
    }
    if (!place(c, 2)) return;
    *c->pos++ = (UWORD)(((ligne & 0xff) << 8) | (x & 0xFE) | 1);
    *c->pos++ = 0xFFFE;
}

void fa_cop_wait(fa_cop_t *c, UWORD ligne)
{
    if (ligne > 255 && !c->apres255) {
        /* Un WAIT ne garde que 8 bits de la ligne : on attend d'abord la fin de la
           ligne 255 (position horizontale $DF), puis la ligne voulue moins 256. */
        if (!place(c, 2)) return;
        *c->pos++ = 0xFFDF;
        *c->pos++ = 0xFFFE;
        c->apres255 = 1;
    }
    if (!place(c, 2)) return;
    *c->pos++ = (UWORD)(((ligne & 0xff) << 8) | 0x07);
    *c->pos++ = 0xFFFE;
}

void fa_cop_end(fa_cop_t *c)
{
    if (!place(c, 2)) return;
    *c->pos++ = 0xFFFF;
    *c->pos++ = 0xFFFE;
}

UWORD fa_cop_used(const fa_cop_t *c) { return (UWORD)(c->pos - c->debut); }
