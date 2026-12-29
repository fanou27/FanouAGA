/*
 * FanouAGA - fa_file.c : chargement des fichiers, mémoire chip libre, Workbench.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include <stdio.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/dos.h>
#include "fanouaga.h"

extern struct IntuitionBase *IntuitionBase;   /* ouverte par fa_sys.c */
int fa__wb_ferme;                             /* lu par fa_quit() pour rouvrir le Workbench */

void *fa_load(const char *nom, int memoire, ULONG *taille)
{
    BPTR f;
    LONG t;
    void *buf;
    f = Open((STRPTR)nom, MODE_OLDFILE);
    if (!f) { printf("FanouAGA : fichier introuvable : %s\n", nom); return NULL; }
    Seek(f, 0, OFFSET_END);
    t = Seek(f, 0, OFFSET_BEGINNING);
    if (t <= 0) { Close(f); printf("FanouAGA : fichier vide : %s\n", nom); return NULL; }
    buf = memoire == FA_MEM_CHIP ? fa_alloc_chip((ULONG)t) : fa_alloc((ULONG)t);
    if (!buf) {
        Close(f);
        printf("FanouAGA : pas assez de memoire %s pour %s (%ld octets)\n",
               memoire == FA_MEM_CHIP ? "chip" : "", nom, (long)t);
        return NULL;
    }
    if (Read(f, buf, t) != t) {
        Close(f);
        printf("FanouAGA : erreur de lecture : %s\n", nom);
        return NULL;
    }
    Close(f);
    if (taille) *taille = (ULONG)t;
    return buf;
}

ULONG fa_chip_free(void) { return AvailMem(MEMF_CHIP); }

int fa_wb_close(void)
{
    fa_detect();                       /* ouvre intuition.library */
    if (!IntuitionBase) return 0;
    /* Refusé tant qu'une fenêtre (autre que celles du Workbench) est ouverte,
       par exemple la fenêtre du Shell qui a lancé le programme. On réessaie
       pendant 2 secondes : une fenêtre peut être en train de se fermer (EndCLI). */
    {
        int essai;
        for (essai = 0; essai < 10; essai++) {
            if (CloseWorkBench()) { fa__wb_ferme = 1; return 1; }
            Delay(10);
        }
    }
    return 0;
}
