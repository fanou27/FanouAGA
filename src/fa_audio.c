/*
 * FanouAGA - fa_audio.c : musique ProTracker et bruitages, avec ptplayer (Frank Wille).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 * ptplayer (asm/ptplayer.s) est dans le domaine public, voir asm/ptplayer.LICENSE.
 */
#include <string.h>
#include <exec/types.h>
#include "fa_hw.h"
#include "fa_sys.h"
#include "fa_mem.h"
#include "fa_file.h"
#include "fa_audio.h"
#include "fa_interne.h"

/* --- ptplayer : registres imposés, d'où les __reg de vbcc --- */
extern void mt_install(__reg("a6") void *custom, __reg("a0") void *vbr, __reg("d0") UBYTE pal);
extern void mt_remove(__reg("a6") void *custom);
extern void mt_init(__reg("a6") void *custom, __reg("a0") void *module, __reg("a1") void *samples,
                    __reg("d0") UBYTE position);
extern void mt_end(__reg("a6") void *custom);
extern void *mt_playfx(__reg("a6") void *custom, __reg("a0") void *sfx);
extern void mt_mastervol(__reg("a6") void *custom, __reg("d0") UWORD volume);
extern UBYTE mt_Enable;
extern UBYTE mt_E8Trigger;

#define CUSTOM ((void *)0xdff000)

static int installe;
static fa_module *courant;
static UWORD volume_musique = 64;
static int en_pause;

int fa_audio_init(void)
{
    if (installe) return 1;
    mt_install(CUSTOM, fa__vbr(), (UBYTE)(fa_is_pal() ? 1 : 0));
    installe = 1;
    fa__audio_fin = fa_audio_quit;
    return 1;
}

void fa_audio_quit(void)
{
    if (!installe) return;
    mt_Enable = 0;
    mt_end(CUSTOM);
    mt_remove(CUSTOM);
    FA_REG(FA_DMACON) = 0x000f;                   /* les 4 voies audio coupées */
    installe = 0;
    courant = NULL;
    fa__audio_fin = NULL;
}

fa_module *fa_mod_load(const char *nom)
{
    ULONG taille;
    fa_module *m;
    void *d = fa_load(nom, FA_MEM_CHIP, &taille);
    if (!d) return NULL;
    m = (fa_module *)fa_alloc(sizeof *m);
    if (!m) return NULL;
    m->data = d;
    m->size = taille;
    return m;
}

void fa_mod_play(fa_module *m, UWORD position)
{
    if (!installe || !m) return;
    mt_Enable = 0;
    mt_init(CUSTOM, m->data, NULL, (UBYTE)position);
    mt_mastervol(CUSTOM, volume_musique);         /* mt_init remet le volume à 64 */
    courant = m;
    en_pause = 0;
    mt_Enable = 1;
}

void fa_mod_stop(void)
{
    if (!installe) return;
    mt_Enable = 0;
    mt_end(CUSTOM);
    courant = NULL;
}

void fa_mod_volume(UWORD volume)
{
    volume_musique = (UWORD)(volume > 64 ? 64 : volume);
    if (installe && !en_pause) mt_mastervol(CUSTOM, volume_musique);
}

void fa_mod_pause(int pause)
{
    if (!installe || !courant) return;
    en_pause = pause;
    if (pause) {                                  /* muette, et arrêtée là où elle en est ; */
        mt_mastervol(CUSTOM, 0);                  /* les bruitages, eux, continuent */
        mt_Enable = 0;
    } else {
        mt_Enable = 1;
        mt_mastervol(CUSTOM, volume_musique);
    }
}

UBYTE fa_mod_trigger(void) { return mt_E8Trigger; }

/* Banque .fsb : "FASB", nombre (mot), puis pour chaque son : période (mot), volume (mot),
   longueur en octets (long, paire), données 8 bits signées (les 2 premiers octets à 0). */
static ULONG lit32(const UBYTE *p) { return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | ((ULONG)p[2] << 8) | p[3]; }
static UWORD lit16(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

fa_sonbank *fa_sons_load(const char *nom)
{
    ULONG taille, pos = 6;
    UWORD i, n;
    fa_sonbank *b;
    UBYTE *d = (UBYTE *)fa_load(nom, FA_MEM_CHIP, &taille);
    if (!d) return NULL;
    if (taille < 6 || memcmp(d, "FASB", 4)) return NULL;
    n = lit16(d + 4);
    b = (fa_sonbank *)fa_alloc(sizeof *b);
    if (!b) return NULL;
    b->sons = (fa_son *)fa_alloc(sizeof(fa_son) * (n ? n : 1));
    if (!b->sons) return NULL;
    b->count = n;
    b->data = d;
    for (i = 0; i < n; i++) {
        ULONG lg;
        if (pos + 8 > taille) return NULL;
        b->sons[i].period = lit16(d + pos);
        b->sons[i].volume = lit16(d + pos + 2);
        lg = lit32(d + pos + 4);
        pos += 8;
        if (pos + lg > taille) return NULL;
        b->sons[i].ptr = d + pos;
        b->sons[i].len = (UWORD)(lg / 2);
        b->sons[i].channel = -1;
        b->sons[i].priority = 50;
        pos += lg;
    }
    return b;
}

void fa_son_play_ex(const fa_son *s)
{
    fa_son tmp;
    if (!installe || !s || !s->len) return;
    tmp = *s;                                     /* ptplayer lit la structure plus tard */
    {
        static fa_son file[8];                    /* un petit anneau : la structure doit survivre */
        static UWORD k;
        file[k] = tmp;
        mt_playfx(CUSTOM, &file[k]);
        k = (UWORD)((k + 1) & 7);
    }
}

void fa_son_play(fa_sonbank *b, UWORD n, UWORD volume)
{
    fa_son s;
    if (!b || n >= b->count) return;
    s = b->sons[n];
    if (volume) s.volume = (UWORD)(volume > 64 ? 64 : volume);
    fa_son_play_ex(&s);
}
