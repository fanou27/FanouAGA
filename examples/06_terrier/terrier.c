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
 * et, s'il veut, vignette.fai (fa_conv.py --couleurs 128 --largeur 144 --hauteur 80).
 * Pour un jeu installé avec WHDLoad : lancer=WHDLoad Jeu.slave PRELOAD.
 * Un texte trop large est coupé à la largeur du panneau.
 *
 * Haut / bas (manette ou clavier) pour choisir, Tir / Entrée / Espace pour lancer,
 * Échap pour quitter. Avant de lancer, Le Terrier rend tout (fa_quit) : le programme
 * a l'Amiga pour lui seul ; au retour, Le Terrier se rouvre sur le même choix.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "fanouaga.h"

#define DOSSIER  "Jeux"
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
    char      dossier[64];
    char      titre[48];
    char      court[32];
    char      ligne[NLIGNES][48];
    int       nl;
    char      lancer[160];
    int       ordre;
    fa_image *vign;
} entree;

static entree     ent[MAXE];
static int        ne, sel, haut;          /* nombre, choix, premier affiché */
static fa_font   *police;
static fa_image  *scene;
static fa_module *musique;
static ULONG      pal[256];

static void lire_entree(const char *nom)
{
    char chemin[128], l[200];
    FILE *f;
    entree *e;
    if (ne >= MAXE) return;
    e = &ent[ne];
    memset(e, 0, sizeof *e);
    e->ordre = 1000;
    sprintf(e->dossier, "%s/%s", DOSSIER, nom);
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
        else if (!strcmp(l, "ligne") && e->nl < NLIGNES) strncpy(e->ligne[e->nl++], v, 47);
    }
    fclose(f);
    if (!e->titre[0]) strncpy(e->titre, nom, sizeof e->titre - 1);
    if (e->lancer[0]) ne++;
}

static int compare(const void *a, const void *b)
{
    const entree *x = a, *y = b;
    if (x->ordre != y->ordre) return x->ordre - y->ordre;
    return strcmp(x->titre, y->titre);
}

/* La liste des dossiers de Jeux/ : une fois, au démarrage. */
static void chercher(void)
{
    BPTR l = Lock((STRPTR)DOSSIER, ACCESS_READ);
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    if (l && fib && Examine(l, fib))
        while (ExNext(l, fib))
            if (fib->fib_DirEntryType > 0) lire_entree(fib->fib_FileName);
    if (fib) FreeDosObject(DOS_FIB, fib);
    if (l) UnLock(l);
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

static void lancer(const entree *e)
{
    BPTR l, avant;
    LONG r;
    fa_pal_fade_out(20);
    fa_quit();                                  /* l'Amiga est au programme lancé */
    l = Lock((STRPTR)e->dossier, ACCESS_READ);
    if (!l) { printf("Terrier : dossier %s introuvable\n", e->dossier); return; }
    avant = CurrentDir(l);
    printf("Terrier : %s\n", e->lancer);
    r = SystemTagList((STRPTR)e->lancer, NULL);
    if (r) printf("Terrier : %s a rendu %ld\n", e->titre, (long)r);
    CurrentDir(avant);
    UnLock(l);
}

int main(void)
{
    UWORD i, avant = 0, now;
    printf("Le Terrier (FanouAGA %s)\n", FA_VERSION);
    chercher();
    for (;;) {
        if (!ouvrir()) { fa_quit(); return 20; }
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
            if (fa_key_pressed(FA_KEY_ESC)) { fa_pal_fade_out(25); fa_quit(); printf("Au revoir.\n"); return 0; }
            if ((now & FA_JOY_UP) || fa_key_pressed(FA_KEY_UP)) { if (sel > 0) { sel--; bouge = 1; } }
            if ((now & FA_JOY_DOWN) || fa_key_pressed(FA_KEY_DOWN)) { if (sel + 1 < ne) { sel++; bouge = 1; } }
            if ((now & FA_JOY_FIRE) || fa_key_pressed(FA_KEY_RETURN) || fa_key_pressed(FA_KEY_SPACE)) go = 1;
            if (bouge) montrer();
            if (go && ne) break;
        }
        lancer(&ent[sel]);
    }
}
