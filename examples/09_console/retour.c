/*
 * FanouAGA - La Console de Fanou : « La Console », l'icône du Workbench qui ramène au carrousel.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT. by Fanou & Claude.
 * Elle écrit sur les disques ce qui attend encore, puis redémarre l'Amiga : la Startup-Sequence
 * relance le carrousel avant le Workbench (sur un Amiga neuf, comme après Système > Redémarrer).
 */
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>

static void vider(const char *vol)
{
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR avant = moi->pr_WindowPtr;
    BPTR l;
    moi->pr_WindowPtr = (APTR)-1;               /* un volume absent : pas de requête */
    l = Lock((STRPTR)vol, ACCESS_READ);
    moi->pr_WindowPtr = avant;
    if (l) {
        struct MsgPort *port = ((struct FileLock *)BADDR(l))->fl_Task;
        UnLock(l);
        DoPkt(port, ACTION_FLUSH, 0, 0, 0, 0, 0);
    }
}

int main(void)
{
    vider("SYS:");
    vider("JEUX:");
    Delay(50);                                  /* une seconde : les disques finissent d'écrire */
    ColdReboot();
    return 0;
}
