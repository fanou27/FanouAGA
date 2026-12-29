/*
 * FanouAGA - fa_net : reçoit des fichiers de la tour PAR LE RÉSEAU (fa_link sans câble).
 * (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT.
 *
 * Il faut une bsdsocket.library : sur la THEA1200, Amiberry de Pandory avec bsdsocket_emu=true
 * (voir le dépôt FanouNet) ; sur un vrai Amiga, Roadshow ou AmiTCP.
 *
 *   fa_net                      serveur lu dans fa_net.cfg (à côté du programme) : serveur=192.168.1.95
 *   fa_net 192.168.1.95 [port]  ou donné ici (port 6800 par défaut)
 *
 * Côté tour : tools/fa_netserve.py (make terrier-reseau, make reseau...). C'est l'Amiga qui
 * se connecte à la tour : rien à ouvrir côté THEA, ça passe partout où le réseau sort.
 *
 * Protocole (texte, une ligne = une commande, \n à la fin) :
 *   Amiga -> tour : FANET1 <version>
 *   tour -> Amiga : N <nombre de fichiers>
 *                   F <taille> <crc32 en hexa> <chemin Amiga>   (pour chaque fichier)
 *   Amiga -> tour : G (envoie-le)  ou  S (déjà là, même taille et même CRC : passe)
 *   tour -> Amiga : <taille> octets bruts, si G
 *                   E (fin)
 * Rien n'est effacé sur l'Amiga : les scores (*.sco) et les parties gardent leur place.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/types.h>
#include <exec/libraries.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>

#define VERSION "fa_net 1.0 (FanouAGA)"
static const char ver[] = "$VER: " VERSION;

struct Library *SocketBase;

struct sin_t { UBYTE len, family; UWORD port; ULONG addr; UBYTE zero[8]; };
struct hostent_t { char *h_name; char **h_aliases; LONG h_addrtype, h_length; char **h_addr_list; };

LONG s_socket(__reg("a6") struct Library *b, __reg("d0") LONG dom, __reg("d1") LONG type, __reg("d2") LONG proto) = "\tjsr\t-30(a6)";
LONG s_connect(__reg("a6") struct Library *b, __reg("d0") LONG s, __reg("a0") void *name, __reg("d1") LONG len) = "\tjsr\t-54(a6)";
LONG s_send(__reg("a6") struct Library *b, __reg("d0") LONG s, __reg("a0") const void *buf, __reg("d1") LONG len, __reg("d2") LONG flags) = "\tjsr\t-66(a6)";
LONG s_recv(__reg("a6") struct Library *b, __reg("d0") LONG s, __reg("a0") void *buf, __reg("d1") LONG len, __reg("d2") LONG flags) = "\tjsr\t-78(a6)";
LONG s_close(__reg("a6") struct Library *b, __reg("d0") LONG s) = "\tjsr\t-120(a6)";
LONG s_errno(__reg("a6") struct Library *b) = "\tjsr\t-162(a6)";
struct hostent_t *s_gethostbyname(__reg("a6") struct Library *b, __reg("a0") const char *name) = "\tjsr\t-210(a6)";

static LONG sock = -1;
static UBYTE tampon[8192];
static LONG t_deb, t_fin;                  /* octets reçus pas encore lus : tampon[t_deb..t_fin[ */

static ULONG crc_table[256];
static void crc_init(void)
{
    ULONG c; int n, k;
    for (n = 0; n < 256; n++) {
        c = (ULONG)n;
        for (k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320UL ^ (c >> 1) : c >> 1;
        crc_table[n] = c;
    }
}
static ULONG crc_suite(ULONG crc, const UBYTE *p, LONG n)
{
    while (n--) crc = crc_table[(crc ^ *p++) & 0xff] ^ (crc >> 8);
    return crc;
}

static int remplir(void)                  /* reçoit au moins un octet ; 0 si la tour a raccroché */
{
    LONG n = s_recv(SocketBase, sock, tampon, sizeof(tampon), 0);
    if (n <= 0) return 0;
    t_deb = 0; t_fin = n;
    return 1;
}

static int lire_ligne(char *l, int max)
{
    int i = 0;
    for (;;) {
        if (t_deb >= t_fin && !remplir()) return 0;
        while (t_deb < t_fin) {
            char c = (char)tampon[t_deb++];
            if (c == '\n') { l[i] = 0; return 1; }
            if (c != '\r' && i < max - 1) l[i++] = c;
        }
    }
}

static int envoyer(const char *s)
{
    LONG n = (LONG)strlen(s);
    return s_send(SocketBase, sock, s, n, 0) == n;
}

/* crée les dossiers d'un chemin Amiga (TERRIER:FTypeAGA/data/x -> TERRIER:FTypeAGA, .../data) */
static void creer_dossiers(const char *chemin)
{
    char d[256];
    int i;
    strncpy(d, chemin, sizeof(d) - 1); d[sizeof(d) - 1] = 0;
    for (i = 0; d[i]; i++) {
        if (d[i] == '/') {
            BPTR l;
            d[i] = 0;
            l = Lock((STRPTR)d, ACCESS_READ);
            if (l) UnLock(l);
            else { l = CreateDir((STRPTR)d); if (l) UnLock(l); }
            d[i] = '/';
        }
    }
}

/* même taille et même CRC-32 ? alors inutile de le renvoyer */
static int deja_la(const char *chemin, ULONG taille, ULONG crc_voulu)
{
    static UBYTE b[4096];
    FILE *f = fopen(chemin, "rb");
    ULONG crc = 0xffffffffUL, total = 0;
    size_t n;
    if (!f) return 0;
    while ((n = fread(b, 1, sizeof(b), f)) > 0) { crc = crc_suite(crc, b, (LONG)n); total += (ULONG)n; }
    fclose(f);
    return total == taille && (crc ^ 0xffffffffUL) == crc_voulu;
}

static int recevoir_fichier(const char *chemin, ULONG taille)
{
    FILE *f;
    ULONG reste = taille;
    creer_dossiers(chemin);
    f = fopen(chemin, "wb");
    if (!f) printf("  ! impossible d'écrire %s (disque protégé ?)\n", chemin);
    while (reste) {
        LONG n;
        if (t_deb >= t_fin && !remplir()) { if (f) fclose(f); return 0; }
        n = t_fin - t_deb;
        if ((ULONG)n > reste) n = (LONG)reste;
        if (f) fwrite(tampon + t_deb, 1, (size_t)n, f);
        t_deb += n; reste -= (ULONG)n;
    }
    if (f) fclose(f);
    return f != NULL;
}

static void lire_cfg(char *serveur, int max, UWORD *port)
{
    char l[128];
    FILE *f = fopen("PROGDIR:fa_net.cfg", "r");
    if (!f) return;
    while (fgets(l, sizeof(l), f)) {
        char *v = strchr(l, '='), *fin;
        if (!v) continue;
        *v++ = 0;
        fin = strpbrk(v, "\r\n "); if (fin) *fin = 0;
        if (!strcmp(l, "serveur")) { strncpy(serveur, v, max - 1); serveur[max - 1] = 0; }
        else if (!strcmp(l, "port")) *port = (UWORD)atoi(v);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    char serveur[64] = "", l[300];
    UWORD port = 6800;
    struct hostent_t *h;
    struct sin_t a;
    LONG nb = 0, recus = 0, passes = 0, rc = 0;

    lire_cfg(serveur, sizeof(serveur), &port);
    if (argc > 1) { strncpy(serveur, argv[1], sizeof(serveur) - 1); serveur[sizeof(serveur) - 1] = 0; }
    if (argc > 2) port = (UWORD)atoi(argv[2]);
    printf("%s\n", VERSION);
    if (!serveur[0]) {
        printf("Quelle tour ? fa_net 192.168.1.95, ou serveur=... dans fa_net.cfg\n");
        return 20;
    }
    SocketBase = OpenLibrary("bsdsocket.library", 0);
    if (!SocketBase) {
        printf("Pas de bsdsocket.library : le réseau n'est pas actif (Amiberry : bsdsocket_emu=true)\n");
        Delay(150);
        return 20;
    }
    crc_init();
    h = s_gethostbyname(SocketBase, serveur);
    memset(&a, 0, sizeof(a));
    a.len = sizeof(a); a.family = 2; a.port = port;
    if (h && h->h_addr_list && h->h_addr_list[0]) memcpy(&a.addr, h->h_addr_list[0], 4);
    else { printf("%s : adresse inconnue\n", serveur); rc = 10; goto fin; }
    sock = s_socket(SocketBase, 2, 1, 0);
    if (sock < 0 || s_connect(SocketBase, sock, &a, sizeof(a)) < 0) {
        printf("Pas de réponse de %s:%u (erreur %ld).\n", serveur, port, s_errno(SocketBase));
        printf("La tour attend-elle ?  make terrier-reseau  (ou tools/fa_netserve.py)\n");
        rc = 10; goto fin;
    }
    printf("Connecté à %s:%u\n", serveur, port);
    envoyer("FANET1 " VERSION "\n");
    while (lire_ligne(l, sizeof(l))) {
        if (l[0] == 'N') { nb = atol(l + 2); printf("%ld fichier(s) proposé(s)\n", nb); }
        else if (l[0] == 'F') {
            ULONG taille, crc;
            char *p = l + 2, *chemin;
            taille = strtoul(p, &p, 10);
            crc = strtoul(p, &p, 16);
            chemin = p + 1;
            if (deja_la(chemin, taille, crc)) {
                envoyer("S\n");
                passes++;
            } else {
                envoyer("G\n");
                printf("  %s (%lu octets)\n", chemin, taille);
                if (!recevoir_fichier(chemin, taille)) { printf("  ! interrompu\n"); rc = 10; break; }
                recus++;
            }
        } else if (l[0] == 'M') printf("%s\n", l + 2);           /* message de la tour */
        else if (l[0] == 'E') break;
    }
    printf("Terminé : %ld reçu(s), %ld déjà à jour.\n", recus, passes);
    Delay(100);
fin:
    if (sock >= 0) s_close(SocketBase, sock);
    CloseLibrary(SocketBase);
    return (int)rc;
}
