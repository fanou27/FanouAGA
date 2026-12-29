/*
 * FanouAGA - fa_audio.h : musique ProTracker et bruitages (Paula).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Le moteur est ptplayer de Frank Wille (domaine public, asm/ptplayer.s) : il joue un module
 * ProTracker (.mod, 4 voies) sous l'interruption du timer A du CIA-B, et sait glisser des
 * bruitages dans la musique sur la voie la moins occupée.
 *
 * Ordre d'appel :
 *   avant fa_init()   fa_mod_load(), fa_sons_load()      (chargement : le système tourne encore)
 *   après fa_init()   fa_audio_init(), puis fa_mod_play(), fa_son_play()...
 *   fa_quit()         arrête tout seul le son et rend l'interruption au système.
 *
 * Banque de sons (.fsb, produite par tools/fa_sons.py) : plusieurs bruitages 8 bits dans un
 * seul fichier, chargé en mémoire chip ; chacun garde sa période (vitesse) et son volume.
 */
#ifndef FA_AUDIO_H
#define FA_AUDIO_H

#include <exec/types.h>

typedef struct {
    void  *data;        /* le module complet, en mémoire chip */
    ULONG  size;
} fa_module;

typedef struct {
    void  *ptr;         /* échantillon en mémoire chip (le premier mot vaut 0) */
    UWORD  len;         /* longueur en mots */
    UWORD  period;      /* période Paula : 3546895 / fréquence (PAL) */
    UWORD  volume;      /* 0..64 */
    BYTE   channel;     /* voie 0..3, ou -1 : la moins occupée */
    BYTE   priority;    /* 1..127 */
} fa_son;

typedef struct {
    UWORD   count;
    fa_son *sons;       /* count sons */
    void   *data;       /* le fichier, en chip */
} fa_sonbank;

int  fa_audio_init(void);                     /* installe ptplayer (après fa_init) ; 1 si ok */
void fa_audio_quit(void);                     /* appelé aussi par fa_quit() */

fa_module *fa_mod_load(const char *nom);      /* charge un .mod en chip (avant fa_init) */
void fa_mod_play(fa_module *m, UWORD position);  /* joue depuis la position (0 = début) */
void fa_mod_stop(void);   /* arrête la musique */
void fa_mod_volume(UWORD volume);             /* volume général de la musique 0..64 */
void fa_mod_pause(int pause);                 /* 1 : silence, 0 : reprend là où elle était */
UBYTE fa_mod_trigger(void);                   /* dernier paramètre E8x rencontré (synchronisation) */

fa_sonbank *fa_sons_load(const char *nom);    /* charge une banque .fsb en chip (avant fa_init) */
void fa_son_play(fa_sonbank *b, UWORD n, UWORD volume);   /* volume 0 : celui de la banque */
void fa_son_play_ex(const fa_son *s);         /* voie et priorité choisies dans *s */

#endif
