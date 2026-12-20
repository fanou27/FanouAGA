/*
 * FanouAGA - fa_link : reçoit des fichiers par le port série et lance le programme.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
 *
 * À lancer sur la THEA1200 (ou un Amiga) depuis le Shell :  fa_link  [VITESSE 115200] [UNITE 0]
 * Côté tour :  make send   (tools/fa_send.py), par une Pico 2 (firmware debugprobe) ou tout câble série.
 *
 * Protocole (trames, gros-boutiste) :
 *   $7E, puis [type, longueur (2 octets), données, CRC-16 CCITT (2 octets)] « échappé » :
 *   les octets $11, $13 (XON, XOFF), $7D et $7E sont envoyés sous la forme $7D, octet ^ $20.
 *   Ainsi le contrôle de flux XON/XOFF, obligatoire sur la THEA1200, ne voit jamais ses
 *   caractères dans les données.
 * Tour -> Amiga :  H bonjour | C chemin + CRC-32 (le fichier est-il déjà là ?) |
 *                  F taille + chemin (ouvrir) | D données (1 Ko au plus) | E fin du fichier |
 *                  R dossier \0 commande (lancer) | Q quitter fa_link
 * Amiga -> tour :  h version | k bien reçu | n refus + raison | r code de retour du programme
 * Chaque trame attend sa réponse : pas de débordement possible, une trame abîmée est renvoyée.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/serial.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>

#define VERSION "fa_link 1.3 (FanouAGA)"
#define MAX_DONNEES 1100

static struct MsgPort *port;
static struct IOExtSer *ior, *iow;
static int ouvert;
static UBYTE lu[1024];
static LONG nlu, poslu;
static UBYTE trame[MAX_DONNEES + 8];
static UBYTE sortie[2 * (MAX_DONNEES + 8) + 2];
static BPTR fichier;
static ULONG recu, attendu;
static char chemin[256];
static ULONG table_crc32[256];

/* ------------------------------------------------------------------ CRC */
static UWORD crc16(const UBYTE *p, ULONG n)
{
    UWORD c = 0xFFFF;
    int b;
    while (n--) {
        c ^= (UWORD)(*p++ << 8);
        for (b = 0; b < 8; b++) c = (UWORD)((c & 0x8000) ? (c << 1) ^ 0x1021 : c << 1);
    }
    return c;
}

static void init_crc32(void)
{
    ULONG i, c;
    int k;
    for (i = 0; i < 256; i++) {
        c = i;
        for (k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320UL ^ (c >> 1) : c >> 1;
        table_crc32[i] = c;
    }
}

static ULONG crc32_fichier(const char *nom, int *existe)
{
    BPTR f = Open((STRPTR)nom, MODE_OLDFILE);
    ULONG c = 0xFFFFFFFFUL;
    LONG n, i;
    static UBYTE buf[4096];
    *existe = f != 0;
    if (!f) return 0;
    while ((n = Read(f, buf, sizeof buf)) > 0)
        for (i = 0; i < n; i++) c = table_crc32[(c ^ buf[i]) & 0xff] ^ (c >> 8);
    Close(f);
    return c ^ 0xFFFFFFFFUL;
}

/* ------------------------------------------------------------------ port série */
static void fermer(void)
{
    if (fichier) { Close(fichier); fichier = 0; }
    if (ouvert) CloseDevice((struct IORequest *)ior);
    if (iow) DeleteIORequest((struct IORequest *)iow);
    if (ior) DeleteIORequest((struct IORequest *)ior);
    if (port) DeleteMsgPort(port);
}

static int ouvrir(LONG unite, ULONG vitesse)
{
    port = CreateMsgPort();
    if (!port) return 0;
    ior = (struct IOExtSer *)CreateIORequest(port, sizeof(struct IOExtSer));
    iow = (struct IOExtSer *)CreateIORequest(port, sizeof(struct IOExtSer));
    if (!ior || !iow) return 0;
    ior->io_SerFlags = SERF_XDISABLED;          /* pas de XON/XOFF : les trames suffisent */
    if (OpenDevice((STRPTR)"serial.device", unite, (struct IORequest *)ior, 0)) {
        printf("fa_link : impossible d'ouvrir serial.device, unite %ld\n", (long)unite);
        return 0;
    }
    ouvert = 1;
    ior->IOSer.io_Command = SDCMD_SETPARAMS;
    ior->io_Baud = vitesse;
    ior->io_RBufLen = 16384;
    ior->io_ReadLen = ior->io_WriteLen = 8;
    ior->io_StopBits = 1;
    ior->io_SerFlags = SERF_XDISABLED;          /* 0x11/0x13 seraient avalés par serial.device */
    if (DoIO((struct IORequest *)ior)) {
        printf("fa_link : reglage du port refuse (%ld bauds)\n", (long)vitesse);
        return 0;
    }
    *iow = *ior;                                /* même appareil, même unité */
    iow->IOSer.io_Message.mn_ReplyPort = port;
    return 1;
}

/* Un octet : -1 si rien ne vient avant « attente » cinquantièmes de seconde
   (0 = attendre sans fin), -2 si Ctrl-C. */
static int octet(ULONG attente)
{
    ULONG ecoule = 0;
    if (poslu < nlu) return lu[poslu++];
    for (;;) {
        if (SetSignal(0, 0) & SIGBREAKF_CTRL_C) { SetSignal(0, SIGBREAKF_CTRL_C); return -2; }
        ior->IOSer.io_Command = SDCMD_QUERY;
        DoIO((struct IORequest *)ior);
        if (ior->IOSer.io_Actual > 0) {
            ULONG n = ior->IOSer.io_Actual;
            if (n > sizeof lu) n = sizeof lu;
            ior->IOSer.io_Command = CMD_READ;
            ior->IOSer.io_Data = lu;
            ior->IOSer.io_Length = n;
            DoIO((struct IORequest *)ior);
            nlu = (LONG)ior->IOSer.io_Actual;
            poslu = 0;
            if (nlu > 0) return lu[poslu++];
        }
        Delay(1);
        if (attente && ++ecoule > attente) return -1;
    }
}

static void envoyer(UBYTE type, const void *donnees, UWORD n)
{
    UBYTE brut[MAX_DONNEES + 8];
    UWORD i, c, m = 0;
    brut[0] = type;
    brut[1] = (UBYTE)(n >> 8);
    brut[2] = (UBYTE)n;
    if (n) memcpy(brut + 3, donnees, n);
    c = crc16(brut, (ULONG)n + 3);
    brut[n + 3] = (UBYTE)(c >> 8);
    brut[n + 4] = (UBYTE)c;
    sortie[m++] = 0x7E;
    for (i = 0; i < n + 5; i++) {
        UBYTE b = brut[i];
        if (b < 0x20 || b == 0x7D || b == 0x7E || b == 0x7F || b == 0xFF) { sortie[m++] = 0x7D; b ^= 0x20; }
        sortie[m++] = b;
    }
    iow->IOSer.io_Command = CMD_WRITE;
    iow->IOSer.io_Data = sortie;
    iow->IOSer.io_Length = m;
    DoIO((struct IORequest *)iow);
}

static void refuser(const char *raison) { envoyer('n', raison, (UWORD)strlen(raison)); }

/* Lit une trame dans trame[] ; rend sa longueur de données, -1 si abîmée, -2 si Ctrl-C. */
static int recevoir(void)
{
    int c, esc = 0;
    UWORD n = 0, total = 0, attendus = 5;
    do { c = octet(0); if (c == -2) return -2; } while (c != 0x7E);
    for (;;) {
        c = octet(100);                         /* 2 s sans rien au milieu d'une trame */
        if (c == -2) return -2;
        if (c < 0) { printf("trame %c incomplete : %u/%u octets\n", n ? trame[0] : '?', (unsigned)n, (unsigned)attendus); return -1; }
        if (c == 0x7E) { n = 0; esc = 0; attendus = 5; continue; }   /* nouvelle trame */
        if (c == 0x7D) { esc = 1; continue; }
        if (esc) { c ^= 0x20; esc = 0; }
        if (n >= sizeof trame) return -1;
        trame[n++] = (UBYTE)c;
        if (n == 3) {
            total = (UWORD)((trame[1] << 8) | trame[2]);
            if (total > MAX_DONNEES) return -1;
            attendus = (UWORD)(total + 5);
        }
        if (n == attendus) break;
    }
    if (crc16(trame, (ULONG)total + 3) != (UWORD)((trame[total + 3] << 8) | trame[total + 4])) {
        printf("trame %c abimee (CRC), %u octets\n", trame[0], (unsigned)n);
        return -1;
    }
    return total;
}

/* crée les dossiers du chemin (RAM:ramses/data/x -> RAM:ramses, RAM:ramses/data) */
static void creer_dossiers(const char *nom)
{
    char tmp[256];
    char *p;
    strncpy(tmp, nom, sizeof tmp - 1);
    tmp[sizeof tmp - 1] = 0;
    p = strchr(tmp, ':');
    p = p ? p + 1 : tmp;
    while ((p = strchr(p, '/')) != NULL) {
        BPTR l;
        *p = 0;
        l = Lock((STRPTR)tmp, ACCESS_READ);
        if (!l) l = CreateDir((STRPTR)tmp);
        if (l) UnLock(l);
        *p++ = '/';
    }
}

int main(int argc, char **argv)
{
    /* Vitesse de l'UART émulé. Sur la THEA1200 (Amiberry, serial_direct=true) elle n'a pas d'effet :
       le lien USB vers la Pico est toujours à 115 200 bauds. Elle compte sur un vrai câble. */
    ULONG vitesse = 38400;
    LONG unite = 0;
    int i, fin = 0;
    for (i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "VITESSE") || !strcmp(argv[i], "vitesse")) vitesse = (ULONG)atol(argv[i + 1]);
        if (!strcmp(argv[i], "UNITE") || !strcmp(argv[i], "unite")) unite = atol(argv[i + 1]);
    }
    printf("%s - port serie, unite %ld, %lu bauds. Ctrl-C pour quitter.\n", VERSION, (long)unite, vitesse);
    init_crc32();
    if (!ouvrir(unite, vitesse)) { fermer(); return 20; }
    printf("En attente de la tour...\n");

    while (!fin) {
        int n = recevoir();
        if (n == -2) { printf("Ctrl-C : fin.\n"); break; }
        if (n < 0) {                               /* trame abîmée : on vide le port */
            ior->IOSer.io_Command = CMD_CLEAR;     /* (efface aussi un débordement) */
            DoIO((struct IORequest *)ior);
            poslu = nlu = 0;
            refuser("trame");
            continue;
        }
        trame[3 + n] = 0;                          /* fin de chaîne pour les chemins */
        switch (trame[0]) {
        case 'H':
            envoyer('h', VERSION, (UWORD)strlen(VERSION));
            break;
        case 'C': {                                /* crc32 (4) + chemin : déjà là ? */
            ULONG voulu = ((ULONG)trame[3] << 24) | ((ULONG)trame[4] << 16) | ((ULONG)trame[5] << 8) | trame[6];
            int existe;
            ULONG c = crc32_fichier((char *)trame + 7, &existe);
            if (existe && c == voulu) envoyer('k', NULL, 0); else refuser("different");
            break;
        }
        case 'F':                                  /* taille (4) + chemin */
            if (fichier) { Close(fichier); fichier = 0; }
            attendu = ((ULONG)trame[3] << 24) | ((ULONG)trame[4] << 16) | ((ULONG)trame[5] << 8) | trame[6];
            strncpy(chemin, (char *)trame + 7, sizeof chemin - 1);
            creer_dossiers(chemin);
            fichier = Open((STRPTR)chemin, MODE_NEWFILE);
            recu = 0;
            if (fichier) envoyer('k', NULL, 0); else refuser("ouverture");
            break;
        case 'D':
            if (!fichier) { refuser("pas de fichier"); break; }
            if (Write(fichier, trame + 3, n) != n) { refuser("ecriture"); break; }
            recu += (ULONG)n;
            envoyer('k', NULL, 0);
            break;
        case 'E':
            if (fichier) { Close(fichier); fichier = 0; }
            printf("Recu %s (%lu octets)\n", chemin, recu);
            if (recu == attendu) envoyer('k', NULL, 0); else refuser("taille");
            break;
        case 'R': {                                /* dossier \0 commande */
            char *dossier = (char *)trame + 3;
            char *commande = dossier + strlen(dossier) + 1;
            BPTR l = Lock((STRPTR)dossier, ACCESS_READ), avant;
            LONG rc;
            UBYTE code[4];
            if (!l) { refuser("dossier"); break; }
            envoyer('k', NULL, 0);
            avant = CurrentDir(l);
            printf("Lance : %s (dans %s)\n", commande, dossier);
            rc = SystemTags((STRPTR)commande, SYS_UserShell, TRUE, TAG_DONE);
            CurrentDir(avant);
            UnLock(l);
            printf("Fin, code de retour %ld. En attente de la tour...\n", (long)rc);
            code[0] = (UBYTE)(rc >> 24); code[1] = (UBYTE)(rc >> 16);
            code[2] = (UBYTE)(rc >> 8);  code[3] = (UBYTE)rc;
            nlu = poslu = 0;                       /* oublier ce qui serait arrivé pendant le jeu */
            envoyer('r', code, 4);
            break;
        }
        case 'Q':
            envoyer('k', NULL, 0);
            fin = 1;
            break;
        default:
            refuser("type");
        }
    }
    fermer();
    return 0;
}
