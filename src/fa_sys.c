/*
 * FanouAGA - fa_sys.c : prise de contrôle de la machine et retour au système.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 */
#include <stdio.h>
#include <exec/execbase.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include "fanouaga.h"
#include "fa_interne.h"

struct GfxBase       *GfxBase;
struct IntuitionBase *IntuitionBase;

/* partagés avec les routines en assembleur (fa_sys_asm.s, fa_input_asm.s) */
volatile ULONG fa_frames;
void (*volatile fa_vbl_cb)(void);
void (*volatile fa_blit_cb)(void);     /* fin d'un blit : la file de fa_bobs (0.15) */
extern void  fa_l3_handler(void);
extern void  fa_l2_handler(void);
extern ULONG fa_get_vbr(void);
extern int   fa__wb_ferme;                 /* fa_file.c */

static int    pris;                          /* 1 entre fa_init() et fa_quit() */
static int    aga, pal, detecte;
static struct View *ancienne_vue;
static UWORD  anc_dmacon, anc_intena, anc_adkcon;
static APTR  *vbr;                           /* table des vecteurs du 680x0 */
static APTR   anc_niveau2, anc_niveau3;
static struct Screen *ecran_natif;          /* écran AGA ouvert pour quitter la carte RTG */

#define VECT_NIVEAU2 (0x68 / 4)              /* interruption des ports (clavier, CIA-A) */
#define VECT_NIVEAU3 (0x6C / 4)              /* interruption copper, trame, blitter     */

static int ouvrir_bibliotheques(void)
{
    if (!GfxBase)
        GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    if (!IntuitionBase)
        IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    return GfxBase && IntuitionBase;
}

static void fermer_bibliotheques(void)
{
    if (IntuitionBase) { CloseLibrary((struct Library *)IntuitionBase); IntuitionBase = NULL; }
    if (GfxBase)       { CloseLibrary((struct Library *)GfxBase);       GfxBase = NULL; }
}

void fa_detect(void)
{
    if (detecte || !ouvrir_bibliotheques()) return;
    /* Lisa, le Denise de l'AGA, répond $F8 dans l'octet bas de DENISEID ;
       OCS ne répond rien de fiable, ECS répond $FC. */
    aga = (FA_REG(FA_DENISEID) & 0xff) == 0xf8;
    pal = (GfxBase->DisplayFlags & PAL) != 0;
    detecte = 1;
}

int fa_has_aga(void) { fa_detect(); return aga; }
int fa_is_pal(void)  { fa_detect(); return pal; }

void fa_on_vbl(void (*fonction)(void)) { fa_vbl_cb = fonction; }

void fa_set_copper(const UWORD *liste)
{
    FA_REG32(FA_COP1LC) = (ULONG)liste;
    FA_REG(FA_COPJMP1) = 0;                         /* repart au début de la liste */
    FA_REG(FA_DMACON) = FA_DMA_SET | FA_DMA_MASTER | FA_DMA_COPPER;
}

static void attendre_blitter(void)
{
    (void)FA_REG(FA_DMACONR);                       /* première lecture : bug d'Agnus */
    while (FA_REG(FA_DMACONR) & FA_DMA_BLTBUSY) ;
}

int fa_init(UWORD options)
{
    if (pris) return 1;
    if (!ouvrir_bibliotheques()) {
        printf("FanouAGA : il faut le Kickstart 3.0 ou plus (graphics.library 39).\n");
        fermer_bibliotheques();
        return 0;
    }
    fa_detect();
    if ((options & FA_NEED_AGA) && !aga) {
        printf("FanouAGA : ce programme demande un Amiga AGA (A1200, A4000, CD32).\n");
        fermer_bibliotheques();
        return 0;
    }
    if ((options & FA_NEED_PAL) && !pal) {
        printf("FanouAGA : ce programme demande un affichage PAL (50 Hz).\n");
        fermer_bibliotheques();
        return 0;
    }

    /* La table des vecteurs est en 0 sur un 68000 ; à partir du 68010 elle peut
       avoir été déplacée (registre VBR), ce que font certains accélérateurs. */
    vbr = NULL;
    if (SysBase->AttnFlags & AFF_68010)
        vbr = (APTR *)Supervisor((ULONG (*)())fa_get_vbr);

    /* 1. Si le Workbench est sur une carte graphique (RTG, comme la THEA1200), on
          ouvre d'abord un petit écran AGA natif devant tout : le système fait
          basculer lui-même la sortie vidéo vers le chipset. Sans RTG, c'est sans effet. */
    ecran_natif = OpenScreenTags(NULL,
        SA_DisplayID, PAL_MONITOR_ID | LORES_KEY,
        SA_Width, 320, SA_Height, 256, SA_Depth, 1,
        SA_Quiet, TRUE, SA_ShowTitle, FALSE, SA_Draggable, FALSE,
        SA_Exclusive, TRUE, SA_Type, CUSTOMSCREEN,
        TAG_DONE);
    if (ecran_natif) {
        WaitTOF();
        WaitTOF();
    }

    /* 2. Le système s'efface proprement : plus d'écran, le blitter est à nous. */
    ancienne_vue = GfxBase->ActiView;
    OwnBlitter();
    WaitBlit();
    LoadView(NULL);
    WaitTOF();
    WaitTOF();
    Forbid();                                       /* plus de multitâche */

    /* 3. On note l'état du matériel pour le rendre tel quel à la fin. */
    anc_dmacon = FA_REG(FA_DMACONR);
    anc_intena = FA_REG(FA_INTENAR);
    anc_adkcon = FA_REG(FA_ADKCONR);

    /* 4. Tout s'arrête : interruptions, puis DMA. (INTREQ est écrit deux fois :
          sur 68020 et plus, la première écriture peut ne pas être prise à temps.) */
    FA_REG(FA_INTENA) = 0x7fff;
    FA_REG(FA_INTREQ) = 0x7fff;
    FA_REG(FA_INTREQ) = 0x7fff;
    attendre_blitter();
    FA_REG(FA_DMACON) = 0x7fff;

    /* 5. Nos interruptions à la place de celles du système. */
    anc_niveau2 = vbr[VECT_NIVEAU2];
    anc_niveau3 = vbr[VECT_NIVEAU3];
    vbr[VECT_NIVEAU2] = (APTR)fa_l2_handler;
    vbr[VECT_NIVEAU3] = (APTR)fa_l3_handler;

    /* 6. Un affichage neutre : pas de plan de bits, couleur de fond noire,
          lecture vidéo 16 bits (fa_screen passera en 64 bits). */
    FA_REG(FA_FMODE)   = 0;
    FA_REG(FA_BPLCON0) = 0x0200;                    /* 0 plan, couleur activée   */
    FA_REG(FA_BPLCON3) = 0x0c00;                    /* palette AGA, banque 0     */
    FA_REG(FA_BPLCON4) = 0x0011;                    /* valeurs par défaut de l'AGA */
    FA_REG(FA_COLOR00) = 0x000;
    {   /* les 8 sprites désarmés : sans DMA, un sprite armé (le pointeur de la
           souris) resterait affiché en bandes verticales */
        UWORD n;
        for (n = 0; n < 8; n++) {
            FA_REG(FA_SPR0CTL + n * 8) = 0;      /* SPRxCTL : désarme le sprite */
            FA_REG(FA_SPR0CTL + 2 + n * 8) = 0;  /* SPRxDATA */
            FA_REG(FA_SPR0CTL + 4 + n * 8) = 0;  /* SPRxDATB */
        }
    }

    fa_frames = 0;
    fa_key_flush();
    FA_REG(FA_INTENA) = FA_INT_SET | FA_INT_MASTER | FA_INT_VERTB | FA_INT_PORTS | 0x0040;  /* + BLIT */
    /* Pas de BLTPRI : le blitter laisse un accès sur quatre au processeur. Depuis 0.15,
       les BOBs passent par une file (fa_bobs.c) et le processeur travaille pendant ce temps
       (tirs, collisions, balles) : il doit pouvoir lire la mémoire chip. */
    FA_REG(FA_DMACON) = FA_DMA_SET | FA_DMA_MASTER | FA_DMA_BLITTER;
    FA_REG(FA_DMACON) = FA_DMA_BLTPRI;    /* au cas où le système l'aurait laissé */
    pris = 1;
    return 1;
}

void (*fa__audio_fin)(void);
void *fa__vbr(void) { return vbr; }

/* 0.17.0 : rendre la main au système un instant (écrire un fichier : les meilleurs
   scores) sans tout fermer. L'écran devient vide (gris) le temps de la pause (le système
   recharge sa propre liste copper), le son est coupé ; fa_sys_resume() remet nos
   interruptions et notre DMA, puis il faut remontrer l'écran (fa_dpf_show...) et
   relancer la musique. */
static int en_pause, son_avant;
static UWORD p_intena, p_dmacon;
int fa_audio_init(void);

void fa_sys_pause(void)
{
    if (!pris || en_pause) return;
    son_avant = fa__audio_fin != NULL;
    if (fa__audio_fin) fa__audio_fin();            /* ptplayer rend le vecteur de niveau 6 */
    attendre_blitter();
    p_intena = FA_REG(FA_INTENAR);
    p_dmacon = FA_REG(FA_DMACONR);
    FA_REG(FA_INTENA) = 0x7fff;
    FA_REG(FA_INTREQ) = 0x7fff;
    FA_REG(FA_INTREQ) = 0x7fff;
    FA_REG(FA_DMACON) = 0x7fff;
    vbr[VECT_NIVEAU2] = anc_niveau2;
    vbr[VECT_NIVEAU3] = anc_niveau3;
    FA_REG(FA_FMODE)  = 0;
    FA_REG(FA_BPLCON3) = 0x0c00;
    FA_REG(FA_BPLCON4) = 0x0011;
    FA_REG32(FA_COP1LC) = (ULONG)GfxBase->copinit;
    FA_REG(FA_COPJMP1) = 0;
    FA_REG(FA_DMACON) = 0x8000 | anc_dmacon;
    FA_REG(FA_INTENA) = 0x8000 | anc_intena;
    DisownBlitter();
    Permit();
    en_pause = 1;
}

void fa_sys_resume(void)
{
    if (!pris || !en_pause) return;
    OwnBlitter();
    WaitBlit();
    Forbid();
    FA_REG(FA_INTENA) = 0x7fff;
    FA_REG(FA_INTREQ) = 0x7fff;
    FA_REG(FA_INTREQ) = 0x7fff;
    attendre_blitter();
    FA_REG(FA_DMACON) = 0x7fff;
    vbr[VECT_NIVEAU2] = (APTR)fa_l2_handler;
    vbr[VECT_NIVEAU3] = (APTR)fa_l3_handler;
    fa_key_flush();
    FA_REG(FA_INTENA) = (UWORD)(FA_INT_SET | (p_intena & 0x7fff));
    FA_REG(FA_DMACON) = (UWORD)(FA_DMA_SET | (p_dmacon & 0x7fff));
    en_pause = 0;
    if (son_avant) fa_audio_init();
}

void fa_quit(void)
{
    if (fa__audio_fin) fa__audio_fin();          /* le son d'abord : il a son propre vecteur */
    if (pris) {
        /* 1. On arrête nos interruptions et notre DMA. */
        attendre_blitter();
        FA_REG(FA_INTENA) = 0x7fff;
        FA_REG(FA_INTREQ) = 0x7fff;
        FA_REG(FA_INTREQ) = 0x7fff;
        FA_REG(FA_DMACON) = 0x7fff;

        /* 2. Les vecteurs et les registres du système, tels qu'on les a trouvés. */
        vbr[VECT_NIVEAU2] = anc_niveau2;
        vbr[VECT_NIVEAU3] = anc_niveau3;
        FA_REG(FA_FMODE)  = 0;
        /* 0.9.4 : BPLCON3/4 aux valeurs de démarrage de l'AGA. Sinon le programme lancé
           ensuite (un jeu OCS comme Turrican) garde nos sprites en couleurs 240-255 :
           ses sprites sortent tout noirs. Le copper du système ne les remet pas. */
        FA_REG(FA_BPLCON3) = 0x0c00;
        FA_REG(FA_BPLCON4) = 0x0011;
        FA_REG(FA_BPLCON2) = 0x0024;                /* sans KILLEHB : l'Extra Half-Brite revient */
        FA_REG32(FA_COP1LC) = (ULONG)GfxBase->copinit;
        FA_REG(FA_COPJMP1) = 0;
        FA_REG(FA_ADKCON) = 0x7fff;
        FA_REG(FA_ADKCON) = 0x8000 | anc_adkcon;
        FA_REG(FA_DMACON) = 0x8000 | anc_dmacon;
        FA_REG(FA_INTENA) = 0x8000 | anc_intena;

        /* 3. Le système reprend la main et redessine le Workbench. */
        Permit();
        LoadView(ancienne_vue);
        WaitTOF();
        WaitTOF();
        WaitBlit();
        DisownBlitter();
        RethinkDisplay();
        if (ecran_natif) {                          /* la carte RTG reprend la main */
            CloseScreen(ecran_natif);
            ecran_natif = NULL;
        }
        if (fa__wb_ferme) {                         /* fermé par fa_wb_close() */
            OpenWorkBench();
            fa__wb_ferme = 0;
        }
        pris = 0;
    }
    fa__spr_oublier();                              /* 0.8.0 : on peut rappeler fa_init() */
    fa__screen_oublier();
    fa__dpf_oublier();
    fa_free_all();
    fermer_bibliotheques();
    detecte = 0;
}
