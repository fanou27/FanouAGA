/*
 * FanouAGA - La Console de Fanou : le carrousel (Le Terrier, édition console).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE. by Fanou & Claude.
 *
 * Comme le carrousel de la THEA1200, mais DANS l'Amiga : le même disque démarre dans
 * FS-UAE ou Amiberry sur le PC, sur la THEA, sur NanoMig ou sur MiSTer.
 * Il est lancé par S:User-Startup, avant LoadWB : choisir « Workbench » arrête le
 * carrousel et la suite de la Startup-Sequence ouvre le bureau.
 *
 * Écran 320 x 256, 256 couleurs :
 *   0 à 111    le fond (fond.fai : la nuit du désert et le coyote)
 *   112 à 127  le texte et les cadres
 *   128 à 255  la jaquette du jeu choisi (192 x 120, 128 couleurs, sa palette à chaque choix)
 *
 * Les jeux : un dossier par jeu, cherché dans JEUX: (le disque des jeux), SYS:Console/Jeux
 * et TERRIER: (comme Le Terrier), avec terrier.txt :
 *     titre=Pinball Fantasies       court=... (facultatif)
 *     rubrique=Jeux                 (Jeux, Mes jeux, Démos, Outils, Système... ; Jeux sinon)
 *     ligne=Une ligne de description (3 au plus)
 *     lancer=WHDLoad PinballFantasies.slave PRELOAD QUITKEY=89
 *     ordre=10   propre=oui   quitter=oui   fenetre=oui   (comme Le Terrier)
 * et jaquette.fai (192 x 120, fa_conv.py --couleurs 128), ou à défaut vignette.fai (144 x 80).
 *
 * Gauche / droite : le jeu. Haut / bas (ou les gâchettes CD32) : la rubrique.
 * Tir / Entrée / Espace : jouer. Échap : le Workbench.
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
#include "../06_terrier/rideau.h"

#define MAXE     256
#define MAXR     12
#define NLIGNES  3
#define JAQ_L    192
#define JAQ_H    120
#define JAQ_X    64
#define JAQ_Y    28

#define C_OMBRE  112
#define C_BLANC  113
#define C_JAUNE  114
#define C_ORANGE 115
#define C_GRIS   116
#define C_CARTE  117
#define C_CADRE  118
#define C_NUIT   119

#define A_LANCER    0
#define A_WORKBENCH 1
#define A_REDEMARRER 2

typedef struct {
    char      dossier[96];
    char      titre[48];
    char      court[32];
    char      rubrique[24];
    char      ligne[NLIGNES][48];
    int       nl;
    char      lancer[160];
    int       ordre;
    int       fenetre, propre, quitter;
    int       action;
    int       r;                            /* numéro de la rubrique */
    fa_image *jaq;
} entree;

static entree     ent[MAXE];
static int        ne;
static char       rub[MAXR][24];
static int        nr, ri;                   /* rubriques, rubrique choisie */
static int        pos[MAXR];                /* le jeu choisi dans chaque rubrique */
static int        liste[MAXE], nl;          /* les jeux de la rubrique choisie */
static fa_font   *police;
static fa_image  *fond;
static fa_module *musique;
static ULONG      pal[256];
static int        avec_wb;
static char       dernier[96];
static char       erreur[64];               /* le dernier jeu n'a pas démarré : on le dit sous sa jaquette */              /* le jeu lancé après un redémarrage : on y revient */

/* --- le rideau (celui du Terrier) ----------------------------------------------------- */
extern struct GfxBase       *GfxBase;
extern struct IntuitionBase *IntuitionBase;
static struct GfxBase       *gfx_c;
static struct IntuitionBase *int_c;
static struct Screen        *rideau;

static void bases_console(void) { GfxBase = gfx_c; IntuitionBase = int_c; }
static void bases_fanouaga(void) { GfxBase = NULL; IntuitionBase = NULL; }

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
        SetAPen(rp, 2);
        Move(rp, (WORD)((320 - TextLength(rp, (STRPTR)l2, strlen(l2))) / 2), 196);
        Text(rp, (STRPTR)l2, strlen(l2));
    }
}

static void rideau_ouvrir(void)
{
    struct RastPort *rp;
    int x, y, i;
    gfx_c = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    int_c = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    if (!gfx_c || !int_c) return;
    bases_console();
    rideau = OpenScreenTags(NULL,
        SA_DisplayID, PAL_MONITOR_ID | LORES_KEY,
        SA_Width, 320, SA_Height, 256, SA_Depth, 4,
        SA_Quiet, TRUE, SA_ShowTitle, FALSE, SA_Draggable, FALSE,
        SA_Type, CUSTOMSCREEN, SA_Title, (ULONG)"La Console", TAG_DONE);
    if (rideau) {
        rp = &rideau->RastPort;
        for (i = 0; i < 16; i++)
            SetRGB32(&rideau->ViewPort, (ULONG)i, (rid_pal[i] >> 16 & 255) * 0x01010101UL,
                     (rid_pal[i] >> 8 & 255) * 0x01010101UL, (rid_pal[i] & 255) * 0x01010101UL);
        SetRast(rp, 0);
        for (y = 0; y < RID_H; y++)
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
    bases_console();
    if (rideau) { CloseScreen(rideau); rideau = NULL; }
    if (int_c) CloseLibrary((struct Library *)int_c);
    if (gfx_c) CloseLibrary((struct Library *)gfx_c);
    GfxBase = NULL; IntuitionBase = NULL;
}

/* --- la liste --------------------------------------------------------------------------- */
static int oui(const char *v) { return v[0] == 'o' || v[0] == 'O' || v[0] == '1'; }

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
        if (!strcmp(l, "titre"))         strncpy(e->titre, v, sizeof e->titre - 1);
        else if (!strcmp(l, "court"))    strncpy(e->court, v, sizeof e->court - 1);
        else if (!strcmp(l, "rubrique")) strncpy(e->rubrique, v, sizeof e->rubrique - 1);
        else if (!strcmp(l, "lancer"))   strncpy(e->lancer, v, sizeof e->lancer - 1);
        else if (!strcmp(l, "ordre"))    e->ordre = atoi(v);
        else if (!strcmp(l, "fenetre"))  e->fenetre = oui(v);
        else if (!strcmp(l, "propre"))   e->propre = oui(v);
        else if (!strcmp(l, "quitter"))  e->quitter = e->propre = oui(v);
        else if (!strcmp(l, "ligne") && e->nl < NLIGNES) strncpy(e->ligne[e->nl++], v, 47);
        else if (!strcmp(l, "action"))                  /* action=workbench ou redemarrer */
            e->action = !strcmp(v, "workbench") ? A_WORKBENCH : !strcmp(v, "redemarrer") ? A_REDEMARRER : A_LANCER;
    }
    fclose(f);
    if (!e->titre[0]) strncpy(e->titre, nom, sizeof e->titre - 1);
    if (!e->rubrique[0]) strcpy(e->rubrique, "Jeux");
    if (e->action == A_WORKBENCH && !avec_wb) return;    /* pas de Workbench sur ce disque */
    if (e->action) { ne++; return; }
    if (!strncmp(e->lancer, "WHDLoad", 7) || !strncmp(e->lancer, "whdload", 7)) e->fenetre = 1;
    if (e->lancer[0]) ne++;
}

static void parcourir(const char *racine)
{
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR avant = moi->pr_WindowPtr;
    BPTR l;
    struct FileInfoBlock *fib;
    moi->pr_WindowPtr = (APTR)-1;               /* un volume absent : pas de requête */
    l = Lock((STRPTR)racine, ACCESS_READ);
    moi->pr_WindowPtr = avant;
    if (!l) return;
    fib = AllocDosObject(DOS_FIB, NULL);
    if (fib && Examine(l, fib))
        while (ExNext(l, fib))
            if (fib->fib_DirEntryType > 0) lire_entree(racine, fib->fib_FileName);
    if (fib) FreeDosObject(DOS_FIB, fib);
    UnLock(l);
}

static void ajouter_systeme(const char *titre, const char *l1, const char *l2, int action)
{
    entree *e;
    if (ne >= MAXE) return;
    e = &ent[ne++];
    memset(e, 0, sizeof *e);
    strcpy(e->titre, titre);
    strcpy(e->rubrique, "Système");
    strcpy(e->ligne[0], l1); strcpy(e->ligne[1], l2); e->nl = 2;
    e->ordre = action == A_WORKBENCH ? 1 : 2;
    e->action = action;
}

/* l'ordre des rubriques : celles-ci d'abord, puis les autres dans l'ordre alphabétique */
static const char *ordre_rub[] = { "Jeux", "Mes jeux", "Démos", "Outils", "Système", 0 };

static int rang_rub(const char *r)
{
    int i;
    for (i = 0; ordre_rub[i]; i++) if (!strcmp(ordre_rub[i], r)) return i;
    return 50;
}

static int compare_rub(const void *a, const void *b)
{
    const char *x = a, *y = b;
    int dx = rang_rub(x), dy = rang_rub(y);
    if (dx != dy) return dx - dy;
    return strcmp(x, y);
}

static int compare(const void *a, const void *b)
{
    const entree *x = a, *y = b;
    if (x->ordre != y->ordre) return x->ordre - y->ordre;
    return strcmp(x->titre, y->titre);
}

static void chercher(void)
{
    int i, j;
    ne = 0;
    parcourir("JEUX:");
    parcourir("SYS:Console/Jeux");
    parcourir("TERRIER:");
    {                                           /* Workbench et Redémarrer, s'ils ne sont pas en fiches */
        int wb = 0, rd = 0;
        for (i = 0; i < ne; i++) { wb |= ent[i].action == A_WORKBENCH; rd |= ent[i].action == A_REDEMARRER; }
        if (avec_wb && !wb) ajouter_systeme("Workbench", "Le bureau de l'Amiga", "(Shell, outils, réglages)", A_WORKBENCH);
        if (!rd) ajouter_systeme("Redémarrer", "Repartir de zéro :", "la Console revient", A_REDEMARRER);
    }
    qsort(ent, ne, sizeof ent[0], compare);
    nr = 0;
    for (i = 0; i < ne; i++) {
        for (j = 0; j < nr && strcmp(rub[j], ent[i].rubrique); j++) ;
        if (j == nr && nr < MAXR) strcpy(rub[nr++], ent[i].rubrique);
    }
    qsort(rub, nr, sizeof rub[0], compare_rub);
    for (i = 0; i < ne; i++) {
        for (j = 0; j < nr && strcmp(rub[j], ent[i].rubrique); j++) ;
        ent[i].r = j < nr ? j : nr - 1;
    }
    if (ri >= nr) ri = 0;
}

static void choisir_rubrique(void)
{
    int i;
    nl = 0;
    for (i = 0; i < ne; i++) if (ent[i].r == ri) liste[nl++] = i;
    if (pos[ri] >= nl) pos[ri] = 0;
}

static entree *choix(void) { return nl ? &ent[liste[pos[ri]]] : NULL; }

/* --- l'écran ---------------------------------------------------------------------------- */
static int ouvrir(void)
{
    char chemin[128];
    int i;
    if (!(police = fa_font_load("police.faf"))) { printf("police.faf introuvable\n"); return 0; }
    if (!(fond = fa_image_load("fond.fai", FA_MEM_ANY))) { printf("fond.fai introuvable\n"); return 0; }
    for (i = 0; i < ne; i++) {
        ent[i].jaq = NULL;
        if (!ent[i].dossier[0]) continue;
        sprintf(chemin, "%s/jaquette.fai", ent[i].dossier);
        if (!(ent[i].jaq = fa_image_load(chemin, FA_MEM_ANY))) {
            sprintf(chemin, "%s/vignette.fai", ent[i].dossier);
            ent[i].jaq = fa_image_load(chemin, FA_MEM_ANY);
        }
    }
    musique = fa_mod_load("musique.mod");
    if (!fa_screen_open(320, 256, 8)) { printf("Pas assez de memoire chip.\n"); return 0; }
    if (!fa_init(FA_NEED_AGA)) return 0;
    if (musique && fa_audio_init()) fa_mod_play(musique, 0);
    return 1;
}

/* un rectangle plein, au processeur (les cadres et les cartes) */
static void rect(fa_bitmap *bm, int x0, int y0, int w, int h, UBYTE c)
{
    int x, y, p;
    for (y = y0; y < y0 + h; y++) {
        UBYTE *ligne = bm->planes + (ULONG)y * bm->modulo;
        for (x = x0; x < x0 + w; ) {
            if (!(x & 7) && x + 8 <= x0 + w) {             /* un octet entier */
                for (p = 0; p < 8; p++) ligne[p * bm->rowbytes + (x >> 3)] = (c >> p & 1) ? 0xFF : 0;
                x += 8;
            } else {
                UBYTE b = (UBYTE)(0x80 >> (x & 7));
                for (p = 0; p < 8; p++) {
                    UBYTE *o = &ligne[p * bm->rowbytes + (x >> 3)];
                    if (c >> p & 1) *o |= b; else *o &= (UBYTE)~b;
                }
                x++;
            }
        }
    }
}

static void cadre(fa_bitmap *bm, int x, int y, int w, int h, UBYTE c)
{
    rect(bm, x, y, w, 1, c); rect(bm, x, y + h - 1, w, 1, c);
    rect(bm, x, y, 1, h, c); rect(bm, x + w - 1, y, 1, h, c);
}

/* la jaquette dans les couleurs 128 à 255 (ses 7 plans, puis le plan 7 à 1), centrée */
static void dessiner_jaquette(fa_bitmap *bm, const fa_image *v)
{
    UWORD y, p, oct = JAQ_L >> 3;
    UWORD vl = v ? v->bm.width : 0, vh = v ? v->bm.height : 0;
    UWORD dx = vl < JAQ_L ? (UWORD)(((JAQ_L - vl) / 2) & ~7) : 0;
    UWORD dy = vh < JAQ_H ? (UWORD)((JAQ_H - vh) / 2) : 0;
    for (y = 0; y < JAQ_H; y++) {
        UBYTE *d = bm->planes + (ULONG)(JAQ_Y + y) * bm->modulo + (JAQ_X >> 3);
        for (p = 0; p < 8; p++, d += bm->rowbytes) {
            memset(d, p == 7 ? 0xFF : 0, oct);
            if (p < 7 && v && y >= dy && y - dy < vh && p < v->bm.depth) {
                UWORD n = v->bm.rowbytes < oct - (dx >> 3) ? v->bm.rowbytes : (UWORD)(oct - (dx >> 3));
                memcpy(d + (dx >> 3), v->bm.planes + (ULONG)(y - dy) * v->bm.modulo + p * v->bm.rowbytes, n);
            }
        }
    }
}

static void couper(char *b, const char *t, UWORD large)
{
    int n;
    strncpy(b, t, 63);
    b[63] = 0;
    n = (int)strlen(b);
    while (n > 0 && fa_text_width(police, b) + 1 > large) {
        do n--; while (n > 0 && ((UBYTE)b[n] & 0xC0) == 0x80);
        b[n] = 0;
    }
}

static void texte(fa_bitmap *bm, WORD x, WORD y, const char *t, UBYTE c, UWORD large)
{
    char b[64];
    couper(b, t, large);
    fa_text_draw(bm, police, (WORD)(x + 1), (WORD)(y + 1), b, C_OMBRE);
    fa_text_draw(bm, police, x, y, b, c);
}

static void centre(fa_bitmap *bm, WORD y, const char *t, UBYTE c)
{
    char b[64];
    couper(b, t, 310);
    texte(bm, (WORD)((320 - fa_text_width(police, b)) / 2), y, b, c, 312);
}

/* la carte d'un voisin : le nom, sur trois lignes au plus (coupé aux espaces) */
static void carte(fa_bitmap *bm, int x, const entree *e)
{
    char b[64], l[3][64];
    const char *nom;
    char *mot;
    int n = 0, i;
    rect(bm, x, 52, 56, 72, C_CARTE);
    cadre(bm, x, 52, 56, 72, C_CADRE);
    if (!e) return;
    nom = e->court[0] ? e->court : e->titre;
    strncpy(b, nom, 63); b[63] = 0;
    l[0][0] = 0;
    for (mot = strtok(b, " "); mot && n < 3; mot = strtok(NULL, " ")) {
        char essai[64];
        sprintf(essai, "%s%s%s", l[n], l[n][0] ? " " : "", mot);
        if (l[n][0] && fa_text_width(police, essai) > 51) {
            if (++n == 3) break;
            strcpy(l[n], mot);
        } else strcpy(l[n], essai);
    }
    if (n > 2) n = 2;
    for (i = 0; i <= n; i++)
        texte(bm, (WORD)(x + 3), (WORD)(88 - (n * 13) / 2 + i * 13 - 5), l[i], C_GRIS, 51);
}

static void dessiner(fa_bitmap *bm)
{
    char t[64];
    entree *e = choix();
    int i, p = pos[ri];
    fa_image_draw(bm, fond, 0, 0);
    /* la rubrique, et le rang du jeu */
    sprintf(t, "%s  %s  %s", ri > 0 ? "<" : " ", rub[ri], ri + 1 < nr ? ">" : " ");
    rect(bm, 0, 0, 320, 18, C_NUIT);
    rect(bm, 0, 18, 320, 1, C_CADRE);
    centre(bm, 4, t, C_JAUNE);
    if (nl) { sprintf(t, "%d/%d", p + 1, nl); texte(bm, (WORD)(316 - fa_text_width(police, t)), 4, t, C_GRIS, 60); }
    /* les voisins et la jaquette */
    carte(bm, 2, p > 0 ? &ent[liste[p - 1]] : NULL);
    carte(bm, 262, p + 1 < nl ? &ent[liste[p + 1]] : NULL);
    if (p > 0) texte(bm, 58, 84, "<", C_ORANGE, 8);
    if (p + 1 < nl) texte(bm, 258, 84, ">", C_ORANGE, 8);
    cadre(bm, JAQ_X - 2, JAQ_Y - 2, JAQ_L + 4, JAQ_H + 4, C_ORANGE);
    cadre(bm, JAQ_X - 1, JAQ_Y - 1, JAQ_L + 2, JAQ_H + 2, C_OMBRE);
    dessiner_jaquette(bm, e ? e->jaq : NULL);
    if (!e) { centre(bm, 160, "Aucun jeu dans cette rubrique", C_BLANC); return; }
    if (!e->jaq) centre(bm, (WORD)(JAQ_Y + JAQ_H / 2 - 4), e->titre, C_JAUNE);
    centre(bm, 156, e->titre, C_JAUNE);
    for (i = 0; i < e->nl; i++) centre(bm, (WORD)(174 + i * 13), e->ligne[i], C_BLANC);
    if (erreur[0]) centre(bm, 212, erreur, C_ORANGE);
    texte(bm, 70, 226, "<> choisir  ^v rubrique  Tir : jouer", C_GRIS, 246);
}

static void palette_choix(int niveau, int appliquer)  /* niveau 0 à 16 */
{
    UWORD i;
    entree *e = choix();
    const fa_image *v = e ? e->jaq : NULL;
    for (i = 128; i < 256; i++) {
        ULONG c = (v && i - 128 < v->ncolors) ? v->rgb[i - 128] : 0x181428UL;
        ULONG r = (c >> 16 & 255) * niveau / 16, g = (c >> 8 & 255) * niveau / 16, b = (c & 255) * niveau / 16;
        pal[i] = r << 16 | g << 8 | b;
        if (appliquer) fa_pal_color(i, pal[i]);
    }
}

/* changer de jeu : la jaquette s'éteint, on redessine, elle se rallume */
static void montrer(int fondu)
{
    int n;
    if (fondu) for (n = 12; n >= 0; n -= 4) { fa_wait_vbl(); palette_choix(n, 1); }
    dessiner(fa_screen_back());
    fa_screen_swap();
    if (fondu) for (n = 4; n <= 16; n += 4) { palette_choix(n, 1); fa_wait_vbl(); }
    else palette_choix(16, 1);
    dessiner(fa_screen_back());                    /* les deux tampons à l'identique */
}

/* --- lancer ----------------------------------------------------------------------------- */
#define SUIVANT "S:Console-suivant"

static void vider_disque(const char *vol)
{
    BPTR l = Lock((STRPTR)vol, ACCESS_READ);
    if (l) {
        struct MsgPort *port = ((struct FileLock *)BADDR(l))->fl_Task;
        UnLock(l);
        DoPkt(port, ACTION_FLUSH, 0, 0, 0, 0, 0);
        DoPkt(port, ACTION_INHIBIT, DOSTRUE, 0, 0, 0, 0);
    }
}

/* e == NULL : simple redémarrage ; wb : redémarrer et laisser la Startup-Sequence ouvrir le Workbench
   sur un Amiga neuf (après le carrousel, la souris et le clavier du Workbench restaient bloqués) */
static void lancer_propre(const entree *e, int wb)
{
    BPTR f;
    char t[300];
    fa_pal_fade_out(20);
    fa_quit();
    if (e || wb) {
        if (wb) strcpy(t, "WORKBENCH\n\n\n");
        else sprintf(t, "%s\n%s\n%s\n", e->dossier, e->lancer, e->quitter ? "quitter" : "");
        if ((f = Open((STRPTR)SUIVANT, MODE_NEWFILE))) { Write(f, t, (LONG)strlen(t)); Close(f); }
    }
    vider_disque("S:");
    Delay(10);
    ColdReboot();
}

static int suivant(void)
{
    BPTR f, l, avant;
    char t[300], *cmd, *fin;
    int q;
    LONG n;
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR ancien = moi->pr_WindowPtr;
    moi->pr_WindowPtr = (APTR)-1;
    f = Open((STRPTR)SUIVANT, MODE_OLDFILE);
    moi->pr_WindowPtr = ancien;
    if (!f) return 0;
    n = Read(f, t, sizeof t - 1);
    Close(f);
    DeleteFile((STRPTR)SUIVANT);
    if (n <= 0) return 0;
    t[n] = 0;
    if (!(cmd = strchr(t, '\n'))) return 0;
    *cmd++ = 0;
    if (!strcmp(t, "WORKBENCH")) return 1;      /* le Workbench a été choisi : on laisse la place */
    if ((fin = strchr(cmd, '\n'))) *fin++ = 0;
    q = (fin && !strncmp(fin, "quitter", 7));
    if (!(l = Lock((STRPTR)t, ACCESS_READ))) return 0;
    strncpy(dernier, t, sizeof dernier - 1);
    avant = CurrentDir(l);
    *(volatile UWORD *)0xDFF1FC = 0x0000;       /* FMODE, BPLCON3, BPLCON4, BPLCON2 : */
    *(volatile UWORD *)0xDFF106 = 0x0C00;       /* comme un A1200 qu'on vient d'allumer */
    *(volatile UWORD *)0xDFF10C = 0x0011;
    *(volatile UWORD *)0xDFF104 = 0x0024;
    SystemTagList((STRPTR)cmd, NULL);
    CurrentDir(avant);
    UnLock(l);
    return q;
}

static void lancer(const entree *e)
{
    BPTR l, avant;
    LONG r;
    if (e->propre) { lancer_propre(e, 0); return; }
    fa_pal_fade_out(20);
    fa_quit();
    bases_console(); rideau_texte(e->titre); bases_fanouaga();
    if (!(l = Lock((STRPTR)e->dossier, ACCESS_READ))) { printf("Console : dossier %s introuvable\n", e->dossier); return; }
    avant = CurrentDir(l);
    if (e->fenetre && rideau) { bases_console(); ScreenToBack(rideau); bases_fanouaga(); }
    r = SystemTagList((STRPTR)e->lancer, NULL);
    if (e->fenetre && rideau) { bases_console(); ScreenToFront(rideau); bases_fanouaga(); }
    erreur[0] = 0;
    if (r) {
        printf("Console : %s a rendu %ld\n", e->titre, (long)r);
        /* un code non nul : souvent la commande n'a pas pu tourner (WHDLoad absent de C:, programme manquant...) */
        if (r)
            sprintf(erreur, !strncmp(e->lancer, "WHDLoad", 7) ? "Echec %ld : WHDLoad dans C: ?"
                                                               : "Echec : code %ld", (long)r);
    }
    CurrentDir(avant);
    UnLock(l);
    bases_console(); rideau_texte(NULL); bases_fanouaga();
}

static void assigner(const char *nom, const char *dossier)
{
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR avant = moi->pr_WindowPtr;
    BPTR l;
    char vol[16];
    sprintf(vol, "%s:", nom);
    moi->pr_WindowPtr = (APTR)-1;
    l = Lock((STRPTR)vol, ACCESS_READ);
    moi->pr_WindowPtr = avant;
    if (l) { UnLock(l); return; }
    if (!(l = Lock((STRPTR)dossier, ACCESS_READ))) {
        if ((l = CreateDir((STRPTR)dossier))) { UnLock(l); l = Lock((STRPTR)dossier, ACCESS_READ); }
    }
    if (l && !AssignLock((STRPTR)nom, l)) UnLock(l);
}

static int existe(const char *n)
{
    struct Process *moi = (struct Process *)FindTask(NULL);
    APTR avant = moi->pr_WindowPtr;
    BPTR l;
    moi->pr_WindowPtr = (APTR)-1;
    l = Lock((STRPTR)n, ACCESS_READ);
    moi->pr_WindowPtr = avant;
    if (l) UnLock(l);
    return l != 0;
}

int main(void)
{
    UWORD i, avant = 0, now;
    printf("La Console de Fanou (FanouAGA %s)\n", FA_VERSION);
    assigner("ENV", "RAM:Env");
    assigner("T", "RAM:T");
    avec_wb = existe("SYS:Prefs") && existe("C:LoadWB");
    if (suivant()) return 0;
    rideau_ouvrir();
    chercher();
    for (i = 0; i < (UWORD)ne && strcmp(ent[i].dossier, dernier); i++) ;
    if (dernier[0] && i < (UWORD)ne) {         /* retour d'un jeu lancé après redémarrage */
        int k = i;
        ri = ent[k].r;
        choisir_rubrique();
        for (i = 0; i < (UWORD)nl && liste[i] != k; i++) ;
        if (i < (UWORD)nl) pos[ri] = i;
    } else choisir_rubrique();
    for (;;) {
        entree *e;
        int go = 0;
        if (!ouvrir()) { fa_quit(); rideau_fermer(); return 20; }
        for (i = 0; i < 112 && i < fond->ncolors; i++) pal[i] = fond->rgb[i];
        pal[C_OMBRE] = 0x080410; pal[C_BLANC] = 0xF0ECE0; pal[C_JAUNE] = 0xFFD860;
        pal[C_ORANGE] = 0xF08A24; pal[C_GRIS] = 0xB8B0C8; pal[C_CARTE] = 0x1C1838;
        pal[C_CADRE] = 0x5A4C8C; pal[C_NUIT] = 0x0C0A1E;
        palette_choix(16, 0);
        fa_pal_level(0);
        fa_pal_set(pal, 256);
        dessiner(fa_screen_back());
        fa_screen_swap();
        dessiner(fa_screen_back());
        fa_screen_show();
        fa_pal_fade_in(30);
        fa_key_flush();
        avant = 0xFFFF;
        for (;;) {
            UWORD j;
            int bouge = 0, rb = 0;
            fa_wait_vbl();
            j = fa_pad_read(1) | fa_joy_read(1);
            now = j & ~avant;
            avant = j;
            go = 0;
            if (fa_key_pressed(FA_KEY_ESC) && avec_wb) go = 2;
            if ((now & FA_JOY_LEFT) || fa_key_pressed(FA_KEY_LEFT))   { if (pos[ri] > 0) { pos[ri]--; bouge = 1; } }
            if ((now & FA_JOY_RIGHT) || fa_key_pressed(FA_KEY_RIGHT)) { if (pos[ri] + 1 < nl) { pos[ri]++; bouge = 1; } }
            if ((now & (FA_JOY_UP | FA_PAD_REVERSE)) || fa_key_pressed(FA_KEY_UP))     { if (ri > 0) { ri--; rb = 1; } }
            if ((now & (FA_JOY_DOWN | FA_PAD_FORWARD)) || fa_key_pressed(FA_KEY_DOWN)) { if (ri + 1 < nr) { ri++; rb = 1; } }
            if ((now & FA_JOY_FIRE) || fa_key_pressed(FA_KEY_RETURN) || fa_key_pressed(FA_KEY_SPACE)) go = 1;
            if (rb) { choisir_rubrique(); bouge = 1; }
            if (bouge) { erreur[0] = 0; montrer(1); }
            if (go) break;
        }
        e = go == 2 ? NULL : choix();
        if (!e || e->action == A_WORKBENCH) {      /* le Workbench : redémarrer, puis la Startup-Sequence continue */
            lancer_propre(NULL, 1);             /* (on redémarre : le rideau n'a pas besoin d'être fermé) */
            return 0;
        }
        if (e->action == A_REDEMARRER) lancer_propre(NULL, 0);
        else {
            char garde[96];
            strcpy(garde, e->dossier);
            lancer(e);
            chercher();
            choisir_rubrique();
            for (i = 0; i < (UWORD)nl && strcmp(ent[liste[i]].dossier, garde); i++) ;
            if (i < (UWORD)nl) pos[ri] = i;
        }
    }
}
