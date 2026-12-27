/* FanouAGA - fa_interne.h : liens entre modules, pas pour le jeu.
   (c) 2026 ALONSO Stéphane [Fanou] - licence MIT. */
#ifndef FA_INTERNE_H
#define FA_INTERNE_H
#include <exec/types.h>

#define FA_BPLCON3_BASE 0x0C20   /* PF2OF = 3 (défaut), BRDRBLNK : bord noir */

/* Zone de la palette dans la liste copper de l'écran : par banque de 32 couleurs,
   [BPLCON3, banque][32 x COLOR, bits forts][BPLCON3, banque|LOCT][32 x COLOR, bits faibles]. */
UWORD fa__pal_words(UWORD ncouleurs);                 /* mots nécessaires        */
void  fa__pal_build(UWORD *zone, UWORD ncouleurs);    /* écrit les MOVE, en noir */
void  fa__pal_use(UWORD *zone, UWORD ncouleurs);      /* 0.17 : zone déjà construite, couleurs réécrites */
/* sprites (fa_sprite.c) et liste copper de l'écran (fa_screen.c) */
UWORD *fa__spr_data(UWORD sprite);        /* données DMA du sprite 0..7 (ou un sprite vide) */
UWORD *fa__spr_vide(void);

void *fa__vbr(void);                       /* table des vecteurs (0 sur 68000) */
extern void (*fa__audio_fin)(void);        /* fa_audio_quit, appelé par fa_quit() */
void   fa__spr_pointers(void);            /* réécrit les pointeurs de sprites dans la liste */
void fa__spr_oublier(void);
void fa__screen_oublier(void);
void fa__spr_pointers_at(UWORD *zone);   /* 0.10.0 : pour fa_dpf */
void fa__spr_bank_at(UWORD *valeur);
void fa__dpf_oublier(void);
#endif
