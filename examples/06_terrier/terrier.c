/*
 * FanouAGA - Le Terrier : un petit lanceur de programmes en AGA 256 couleurs.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
 *
 * Le décor (scene.fai, 112 couleurs : la nuit du désert et le coyote de Fanou) occupe
 * les couleurs 0 à 111, le texte 112 à 127, l'aperçu du programme choisi 128 à 255
 * (une vignette de 144 x 80 en 128 couleurs, sa palette est chargée à chaque choix).
 *
 * Chaque programme est un dossier de Jeux/ contenant terrier.txt :
 *     titre=Reliques de Ramsès II    (au-dessus de la description, 146 pixels au plus)
 *     court=Ramsès II                (dans la liste, 124 pixels ; sinon le titre)
 *     ligne=Une ligne de description (4 au plus, 146 pixels : ~20 caractères)
 *     lancer=ramses                 (commande AmigaDOS, lancée DANS ce dossier)
 *     ordre=10                      (place dans la liste, facultatif)
 *     propre=oui                    (0.9.4 : redémarre l'Amiga avant, pour les vieux jeux)
 *     quitter=oui                   (0.9.4 : idem, et le Terrier s'arrête après : Workbench)
 *     fenetre=oui                   (0.9.1 : le programme écrit dans une fenêtre CON: ;
 *                                    le rideau passe derrière, comme pour fa_link)
 * et, s'il veut, vignette.fai (fa_conv.py --couleurs 128 --largeur 144 --hauteur 80).
 * Pour un jeu installé avec WHDLoad : lancer=WHDLoad Jeu.slave PRELOAD.
 * Un texte trop large est coupé à la largeur du panneau.
 *
 * Haut / bas (manette ou clavier) pour choisir, Tir / Entrée / Espace pour lancer,
 * Échap pour quitter. Avant de lancer, Le Terrier rend tout (fa_quit) : le programme
 * a l'Amiga pour lui seul ; au retour, Le Terrier relit la liste (un jeu reçu par
 * fa_link apparaît aussitôt) et se rouvre sur le même choix.
 *
 * Les programmes sont cherchés dans Jeux/ (sur l'image disque) puis dans TERRIER:, un
 * dossier de la clé USB monté par Terrier.cfg (Games/Terrier/) : on y ajoute un jeu en
 * copiant son dossier, sans refaire l'image. Si TERRIER: n'existe pas, rien n'est demandé.
 *
 * Le rideau : un petit écran système (16 couleurs) avec le coyote et « Loading, please
 * wait... », ouvert au démarrage et laissé derrière. C'est lui qu'on voit pendant qu'un
 * programme se charge ou se termine, au lieu de la fenêtre AmigaDOS.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <intuition/screens.h>
#include <graphics/modeid.h>
#include <dos/dosextens.h>
#include "fanouaga.h"
#include "rideau.h"

#define DOSSIER  "Jeux"
#define CLE      "TERRIER:"
#define MAXE     24
#define NLIGNES  4
#define VIGN_L   144
#define VIGN_H   80
#define VIGN_X   160
#define VIGN_Y   12

#define C_OMBRE  112
#define C_BLANC  113
#define C_JAUNE  114
#define C_ORANGE 115
#define C_GRIS   116

typedef struct {
    char      dossier[96];
    char      titre[48];
    char      court[32];
    char      ligne[NLIGNES][48];
    int       nl;
    char      lancer[160];
    int       ordre;
    int       fenetre;                      /* fenetre=oui : le programme écrit dans une fenêtre */
    int       propre;                       /* propre=oui : redémarrer l'Amiga avant de lancer */
    int       quitter;                      /* quitter=oui : le Terrier s'arrête après (Workbench) */
    fa_image *vign;
} entree;

static entree     ent[MAXE];
static int        ne, sel, haut;          /* nombre, choix, premier affiché */
static fa_font   *police;
static fa_image  *scene;
static fa_module *musique;
static ULONG      pal[256];

/* --- le rideau ---------------------------------------------------------------------- */
extern struct GfxBase       *GfxBase;          /* globales de FanouAGA (fa_sys.c) :       */
extern struct IntuitionBase *IntuitionBase;    /* fa_quit() les ferme et les remet à 0     */
static struct GfxBase       *gfx_terrier;      /* nos propres ouvertures, pour le rideau   */
static struct IntuitionBase *int_terrier;
static struct Screen        *rideau;

static void bases_terrier(void) { GfxBase = gfx_terrier; IntuitionBase = int_terrier; }
static void bases_fanouaga(void) { GfxBase = NULL; IntuitionBase = NULL; }

/* La police du système (topaz) est en latin-1 : on y convertit l'UTF-8 des fiches. */
static void latin1(char *d, const char *s, int max)
{
    int n = 0;
    while (*s && n < max - 1) {
        UBYTE c = (UBYTE)*s++;
        if ((c == 0xC2 || c == 0xC3) && ((UBYTE)*s & 0xC0) == 0x80)
            c = (UBYTE)((UBYTE)*s++ + (c == 0xC3 ? 0x40 : 0));
        else if (c >= 0x80) { while (((UBYTE)*s & 0xC0) == 0x80) s++; c = '?'; }
        d[n++] = (char)c;
    }
    d[n] = 0;
}

static void rideau_texte(const char *ligne2)
{
    struct RastPort *rp;
    char l2[64];
    const char *l1 = "Loading, please wait...";
    if (!rideau) return;
    rp = &rideau->RastPort;
    SetAPen(rp, 0); RectFill(rp, 0, 170, 319, 200);
    SetAPen(rp, 1); SetBPen(rp, 0); SetDrMd(rp, JAM1);
    Move(rp, (WORD)((320 - TextLength(rp, (STRPTR)l1, strlen(l1))) / 2), 182);
    Text(rp, (STRPTR)l1, strlen(l1));
    if (ligne2 && *ligne2) {
        latin1(l2, ligne2, sizeof l2);
        ligne2 = l2;
        SetAPen(rp, 2);
        Move(rp, (WORD)((320 - TextLength(rp, (STRPTR)ligne2, strlen(ligne2))) / 2), 196);
        Text(rp, (STRPTR)ligne2, strlen(ligne2));
    }
}

static void rideau_ouvrir(void)
{
    struct RastPort *rp;
    int x, y, i;
    gfx_terrier = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    int_terrier = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    if (!gfx_terrier || !int_terrier) return;
    bases_terrier();
    rideau = OpenScreenTags(NULL,
        SA_DisplayID, PAL_MONITOR_ID | LORES_KEY,
        SA_Width, 320, SA_Height, 256, SA_Depth, 4,
        SA_Quiet, TRUE, SA_ShowTitle, FALSE, SA_Draggable, FALSE,
        SA_Type, CUSTOMSCREEN, SA_Title, (ULONG)"Le Terrier", TAG_DONE);
    if (rideau) {
        rp = &rideau->RastPort;
        for (i = 0; i < 16; i++)
            SetRGB32(&rideau->ViewPort, (ULONG)i, (rid_pal[i] >> 16 & 255) * 0x01010101UL,
                     (rid_pal[i] >> 8 & 255) * 0x01010101UL, (rid_pal[i] & 255) * 0x01010101UL);
        SetRast(rp, 0);
        for (y = 0; y < RID_H; y++)            /* le coyote, deux fois plus grand */
            for (x = 0; x < RID_L; x++) {
                UBYTE c = rid_pix[y * RID_L + x];
                if (!c) continue;
                SetAPen(rp, c);
                RectFill(rp, (WORD)(100 + 2 * x), (WORD)(70 + 2 * y), (WORD)(101 + 2 * x), (WORD)(71 + 2 * y));
            }
        rideau_texte(NULL);
    }
    bases_fanouaga();
}

static void rideau_fermer(void)
{
    bases_terrier();
    if (rideau) { CloseScreen(rideau); rideau = NULL; }
    if (int_terrier) CloseLibrary((struct Library *)int_terrier);
    if (gfx_terrier) CloseLibrary((struct Library *)gfx_terrier);
    GfxBase = NULL; IntuitionBase = NULL;
}

static void lire_entree(const char *racine, const char *nom)
{
    char chemin[128], l[200];
    FILE *f;
    entree *e;
    if (ne >= MAXE) return;
    e = &ent[ne];
    memset(e, 0, sizeof *e);
    e->ordre = 1000;
    if (racine[strlen(racine) - 1] == ':') sprintf(e->dossier, "%s%s", racine, nom);
    else sprintf(e->dossier, "%s/%s", racine, nom);
    sprintf(chemin, "%s/terrier.txt", e->dossier);
    if (!(f = fopen(chemin, "r"))) return;
    while (fgets(l, sizeof l, f)) {
        char *v = strchr(l, '='), *fin;
        if (!v) continue;
        *v++ = 0;
        for (fin = v + strlen(v); fin > v && (fin[-1] == '\n' || fin[-1] == '\r'); ) *--fin = 0;
        if (!strcmp(l, "titre"))  strncpy(e->titre, v, sizeof e->titre - 1);
        else if (!strcmp(l, "court"))  strncpy(e->court, v, sizeof e->court - 1);
        else if (!strcmp(l, "lancer")) strncpy(e->lancer, v, sizeof e->lancer - 1);
        else if (!strcmp(l, "ordre"))  e->ordre = atoi(v);
        else if (!strcmp(l, "fenetre")) e->fenetre = (v[0] == 'o' || v[0] == 'O' || v[0] == '1');
        else if (!strcmp(l, "propre"))  e->propre  = (v[0] == 'o' || v[0] == 'O' || v[0] == '1');
        else if (!strcmp(l, "quitter")) e->quitter = e->propre = (v[0] == 'o' || v[0] == 'O' || v[0] == '1');
        else if (!strcmp(l, "ligne") && e->nl < NLIGNES) strncpy(e->ligne[e->nl++], v, 47);
    }
    fclose(f);
    if (!e->titre[0]) strncpy(e->titre, nom, sizeof e->titre - 1);
    /* WHDLoad parle par des requêtes sur l'écran du Workbench : le rideau doit passer derrière */
    if (!strncmp(e->lancer, "WHDLoad", 7) || !strncmp(e->lancer, "whdload", 7)) e->fenetre = 1;
    if (e->lancer[0]) ne++;
}

static int compare(const void *a, const void *b)
{
    const entree *x = a, *y = b;
    if (x->ordre != y->ordre) return x->ordre - y->ordre;
    return strcmp(x->titre, y->titre);
}

static void parcourir(const char *racine)
{
    BPTR l = Lock((STRPTR)racine, ACCESS_READ);
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    if (l && fib && Examine(l, fib))
        while (ExNext(l, fib))
            if (fib->fib_DirEntryType > 0) lire_entree(racine, fib->fib_FileName);
    if (fib) FreeDosObject(DOS_FIB, fib);
    if (l) UnLock(l);
}

/* La liste des programmes : au démarrage et au retour de chaque programme (un jeu reçu
   par fa_link apparaît tout de suite). TERRIER: est cherché sans requête « insérez le
   volume » (pr_WindowPtr = -1) : s'il n'est pas monté, on l'ignore. */
static void chercher(void)
{
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR avant = moi->pr_WindowPtr;
    ne = 0;
    parcourir(DOSSIER);
    moi->pr_WindowPtr = (APTR)-1;
    parcourir(CLE);
    moi->pr_WindowPtr = avant;
    qsort(ent, ne, sizeof ent[0], compare);
}

/* Charge tout ce qui vit dans la mémoire de FanouAGA (rendue par fa_quit). */
static int ouvrir(void)
{
    char chemin[128];
    int i;
    if (!(police = fa_font_load("police.faf"))) { printf("police.faf introuvable\n"); return 0; }
    if (!(scene = fa_image_load("scene.fai", FA_MEM_ANY))) { printf("scene.fai introuvable\n"); return 0; }
    for (i = 0; i < ne; i++) {
        sprintf(chemin, "%s/vignette.fai", ent[i].dossier);
        ent[i].vign = fa_image_load(chemin, FA_MEM_ANY);     /* facultative */
    }
    musique = fa_mod_load("musique.mod");                    /* facultative aussi */
    if (!fa_screen_open(320, 256, 8)) { printf("Pas assez de memoire chip.\n"); return 0; }
    if (!fa_init(FA_NEED_AGA)) return 0;
    if (musique && fa_audio_init()) fa_mod_play(musique, 0);
    return 1;
}

static void palette_choix(void)
{
    UWORD i;
    const fa_image *v = ne ? ent[sel].vign : 0;
    for (i = 128; i < 256; i++)
        pal[i] = (v && i - 128 < v->ncolors) ? v->rgb[i - 128] : 0x101020UL;
}

/* La vignette dans les couleurs 128 à 255 : ses 7 plans, puis le plan 7 à 1. */
static void dessiner_vignette(fa_bitmap *bm, const fa_image *v)
{
    UWORD y, p, xo = VIGN_X >> 3, oct = VIGN_L >> 3;
    for (y = 0; y < VIGN_H; y++) {
        UBYTE *d = bm->planes + (ULONG)(VIGN_Y + y) * bm->modulo + xo;
        for (p = 0; p < 8; p++, d += bm->rowbytes) {
            if (p == 7) memset(d, 0xFF, oct);
            else if (v && y < v->bm.height && p < v->bm.depth)
                memcpy(d, v->bm.planes + (ULONG)y * v->bm.modulo + p * v->bm.rowbytes,
                       v->bm.rowbytes < oct ? v->bm.rowbytes : oct);
            else memset(d, 0, oct);
        }
    }
}

/* Texte avec ombre, coupé (par caractère UTF-8 entier) s'il dépasse « large » pixels. */
static void texte(fa_bitmap *bm, WORD x, WORD y, const char *t, UBYTE c, UWORD large)
{
    char b[64];
    int n;
    strncpy(b, t, sizeof b - 1);
    b[sizeof b - 1] = 0;
    n = (int)strlen(b);
    while (n > 0 && fa_text_width(police, b) + 1 > large) {
        do n--; while (n > 0 && ((UBYTE)b[n] & 0xC0) == 0x80);
        b[n] = 0;
    }
    fa_text_draw(bm, police, (WORD)(x + 1), (WORD)(y + 1), b, C_OMBRE);
    fa_text_draw(bm, police, x, y, b, c);
}

static void dessiner(fa_bitmap *bm)
{
    int i, n;
    fa_image_draw(bm, scene, 0, 0);
    if (!ne) {
        texte(bm, 164, 40, "Aucun programme", C_BLANC, 146);
        texte(bm, 164, 54, "dans Jeux/", C_GRIS, 146);
        return;
    }
    dessiner_vignette(bm, ent[sel].vign);
    texte(bm, 162, 97, ent[sel].titre, C_JAUNE, 147);
    for (n = 0; n < ent[sel].nl; n++)
        texte(bm, 162, (WORD)(112 + n * 13), ent[sel].ligne[n], C_BLANC, 147);
    if (sel < haut) haut = sel;
    if (sel >= haut + 6) haut = sel - 5;
    for (i = haut, n = 0; i < ne && n < 6; i++, n++) {
        WORD y = (WORD)(173 + n * 13);
        if (i == sel) texte(bm, 162, y, ">", C_ORANGE, 10);
        texte(bm, 172, y, ent[i].court[0] ? ent[i].court : ent[i].titre, i == sel ? C_JAUNE : C_GRIS, 124);
    }
    if (haut > 0) texte(bm, 300, 173, "^", C_GRIS, 10);
    if (haut + 6 < ne) texte(bm, 300, 238, "v", C_GRIS, 10);
}

static void montrer(void)
{
    UWORD i;
    dessiner(fa_screen_back());
    fa_screen_swap();
    palette_choix();
    for (i = 128; i < 256; i++) fa_pal_color(i, pal[i]);
}

/* 0.9.4 - propre=oui : un vieux jeu qui prend la machine (Turrican...) suppose un Amiga
   tout juste allumé. Après le Terrier, des registres AGA gardent nos réglages et ses
   sprites sortent noirs. On note le jeu dans S:Terrier-suivant et on redémarre :
   au démarrage suivant, le Terrier lance ce jeu avant d'ouvrir quoi que ce soit. */
#define SUIVANT "S:Terrier-suivant"
static void lancer_propre(const entree *e)
{
    BPTR f;
    char t[300];
    fa_pal_fade_out(20);
    fa_quit();
    sprintf(t, "%s\n%s\n%s\n", e->dossier, e->lancer, e->quitter ? "quitter" : "");
    f = Open((STRPTR)SUIVANT, MODE_NEWFILE);
    if (!f) { printf("Terrier : impossible d'écrire %s\n", SUIVANT); return; }
    Write(f, t, (LONG)strlen(t));
    Close(f);
    /* Avant de redémarrer, le disque doit être à jour, sinon il revient « not validated »
       et rien ne peut s'y écrire. ACTION_FLUSH puis ACTION_INHIBIT : FFS écrit tout. */
    {
        BPTR l = Lock((STRPTR)"S:", ACCESS_READ);
        if (l) {
            struct MsgPort *port = ((struct FileLock *)BADDR(l))->fl_Task;
            UnLock(l);
            DoPkt(port, ACTION_FLUSH, 0, 0, 0, 0, 0);
            DoPkt(port, ACTION_INHIBIT, DOSTRUE, 0, 0, 0, 0);
        }
    }
    Delay(10);
    ColdReboot();
}

/* au démarrage : un jeu attend ? on le lance tout de suite, sur un Amiga encore neuf */
static int suivant(void)                       /* 1 : le Terrier doit s'arrêter */
{
    BPTR f, l, avant;
    char t[300], *cmd, *fin;
    int q;
    LONG n;
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR ancien = moi->pr_WindowPtr;
    moi->pr_WindowPtr = (APTR)-1;               /* pas de requête si S: manque */
    f = Open((STRPTR)SUIVANT, MODE_OLDFILE);
    moi->pr_WindowPtr = ancien;
    if (!f) return 0;
    n = Read(f, t, sizeof t - 1);
    Close(f);
    DeleteFile((STRPTR)SUIVANT);                /* d'abord : un Reset ramène au Terrier */
    if (n <= 0) return 0;
    t[n] = 0;
    cmd = strchr(t, '\n');
    if (!cmd) return 0;
    *cmd++ = 0;
    fin = strchr(cmd, '\n');
    if (fin) *fin++ = 0;
    q = (fin && !strncmp(fin, "quitter", 7));
    if (!(l = Lock((STRPTR)t, ACCESS_READ))) return 0;
    avant = CurrentDir(l);
    /* Les registres AGA comme sur un A1200 réel à l'allumage : sur NanoMig, un
       redémarrage ne les remet pas tous (les sprites de Turrican restaient noirs). */
    *(volatile UWORD *)0xDFF1FC = 0x0000;       /* FMODE   */
    *(volatile UWORD *)0xDFF106 = 0x0C00;       /* BPLCON3 */
    *(volatile UWORD *)0xDFF10C = 0x0011;       /* BPLCON4 */
    *(volatile UWORD *)0xDFF104 = 0x0024;       /* BPLCON2 */
    SystemTagList((STRPTR)cmd, NULL);
    CurrentDir(avant);
    UnLock(l);
    return q;
}

static void lancer(const entree *e)
{
    BPTR l, avant;
    LONG r;
    if (e->propre) { lancer_propre(e); return; }
    fa_pal_fade_out(20);
    fa_quit();                                  /* l'Amiga est au programme lancé */
    bases_terrier();
    rideau_texte(e->titre);                     /* le coyote pendant le chargement */
    bases_fanouaga();
    l = Lock((STRPTR)e->dossier, ACCESS_READ);
    if (!l) { printf("Terrier : dossier %s introuvable\n", e->dossier); return; }
    avant = CurrentDir(l);
    printf("Terrier : %s\n", e->lancer);
    if (e->fenetre && rideau) { bases_terrier(); ScreenToBack(rideau); bases_fanouaga(); }
    r = SystemTagList((STRPTR)e->lancer, NULL);
    if (e->fenetre && rideau) { bases_terrier(); ScreenToFront(rideau); bases_fanouaga(); }
    if (r) printf("Terrier : %s a rendu %ld\n", e->titre, (long)r);
    CurrentDir(avant);
    UnLock(l);
    bases_terrier();
    rideau_texte(NULL);                         /* retour : le coyote, le temps de rouvrir */
    bases_fanouaga();
}

/* ENV: et T: (WHDLoad et bien des programmes en ont besoin) : sans Workbench, personne ne
   les crée. On les met en RAM:, sans la commande Assign (elle n'est pas dans la ROM). */
static void assigner(const char *nom, const char *dossier)
{
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR avant = moi->pr_WindowPtr;
    BPTR l;
    char vol[16];
    sprintf(vol, "%s:", nom);
    moi->pr_WindowPtr = (APTR)-1;               /* pas de requête « insert volume » */
    l = Lock((STRPTR)vol, ACCESS_READ);
    moi->pr_WindowPtr = avant;
    if (l) { UnLock(l); return; }               /* déjà là */
    if (!(l = Lock((STRPTR)dossier, ACCESS_READ))) {
        if ((l = CreateDir((STRPTR)dossier))) { UnLock(l); l = Lock((STRPTR)dossier, ACCESS_READ); }
    }
    if (l && !AssignLock((STRPTR)nom, l)) UnLock(l);
}

int main(void)
{
    UWORD i, avant = 0, now;
    printf("Le Terrier (FanouAGA %s)\n", FA_VERSION);
    assigner("ENV", "RAM:Env");
    assigner("T", "RAM:T");
    if (suivant()) return 0;                    /* le Workbench a pris la suite */
    rideau_ouvrir();
    chercher();
    for (;;) {
        if (!ouvrir()) { fa_quit(); rideau_fermer(); return 20; }
        for (i = 0; i < 112 && i < scene->ncolors; i++) pal[i] = scene->rgb[i];
        pal[C_OMBRE] = 0x080410; pal[C_BLANC] = 0xF0ECE0; pal[C_JAUNE] = 0xFFD860;
        pal[C_ORANGE] = 0xF08A24; pal[C_GRIS] = 0xA8A0B8;
        palette_choix();
        fa_pal_level(0);
        fa_pal_set(pal, 256);
        dessiner(fa_screen_back());
        fa_screen_swap();
        dessiner(fa_screen_back());
        fa_screen_show();
        fa_pal_fade_in(30);
        fa_key_flush();
        avant = 0xFFFF;                         /* ignorer un Tir encore tenu au retour */
        for (;;) {
            UWORD j;
            int bouge = 0, go = 0;
            fa_wait_vbl();
            j = fa_pad_read(1) | fa_joy_read(1);
            now = j & ~avant;
            avant = j;
            if (fa_key_pressed(FA_KEY_ESC)) { fa_pal_fade_out(25); fa_quit(); rideau_fermer(); printf("Au revoir.\n"); return 0; }
            if ((now & FA_JOY_UP) || fa_key_pressed(FA_KEY_UP)) { if (sel > 0) { sel--; bouge = 1; } }
            if ((now & FA_JOY_DOWN) || fa_key_pressed(FA_KEY_DOWN)) { if (sel + 1 < ne) { sel++; bouge = 1; } }
            if ((now & FA_JOY_FIRE) || fa_key_pressed(FA_KEY_RETURN) || fa_key_pressed(FA_KEY_SPACE)) go = 1;
            if (bouge) montrer();
            if (go && ne) break;
        }
        {
            char garde[96];
            strcpy(garde, ent[sel].dossier);
            lancer(&ent[sel]);
            chercher();                         /* la liste a pu changer (fa_link) */
            for (sel = 0; sel < ne && strcmp(ent[sel].dossier, garde); sel++) ;
            if (sel >= ne) sel = 0;
        }
    }
}
