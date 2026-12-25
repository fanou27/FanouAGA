/*
 * FanouAGA - fa_copper.h : construction des listes du copper.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Une liste copper est une suite d'instructions de deux mots, en mémoire chip :
 *   MOVE registre, valeur     écrit dans un registre des custom chips
 *   WAIT ligne                attend que le faisceau atteigne la ligne
 * fa_cop_* écrit ces mots pour vous et s'occupe du passage de la ligne 255.
 *
 *   fa_cop_t c;
 *   UWORD *buf = fa_cop_alloc(100);          avant fa_init()
 *   fa_cop_begin(&c, buf, 100);
 *   fa_cop_move(&c, FA_COLOR00, 0x000);
 *   fa_cop_wait(&c, 0x80);
 *   fa_cop_move(&c, FA_COLOR00, 0xF00);      rouge à partir de la ligne $80
 *   fa_cop_end(&c);
 */
#ifndef FA_COPPER_H
#define FA_COPPER_H

#include <exec/types.h>

typedef struct {
    UWORD *debut;       /* première instruction           */
    UWORD *pos;         /* prochaine instruction à écrire */
    UWORD *fin;         /* fin du tampon                  */
    UWORD  apres255;    /* 1 quand on a passé la ligne 255 */
    UWORD  deborde;     /* 1 si le tampon était trop petit */
} fa_cop_t;

UWORD *fa_cop_alloc(UWORD nmots);                     /* tampon en mémoire chip */
void   fa_cop_begin(fa_cop_t *c, UWORD *tampon, UWORD nmots);
void   fa_cop_move(fa_cop_t *c, UWORD registre, UWORD valeur);
UWORD *fa_cop_move_ref(fa_cop_t *c, UWORD registre, UWORD valeur); /* rend l'adresse de la valeur, pour la changer plus tard */
void   fa_cop_wait(fa_cop_t *c, UWORD ligne);         /* ligne vidéo, de 0 à 311 en PAL */
void   fa_cop_wait_x(fa_cop_t *c, UWORD ligne, UWORD x);  /* 0.14.0 : et position horizontale x (pair, <= $E2) */
void   fa_cop_end(fa_cop_t *c);
UWORD  fa_cop_used(const fa_cop_t *c);                /* mots écrits */

#endif
