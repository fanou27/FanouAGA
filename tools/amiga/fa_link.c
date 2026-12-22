/*
 * FanouAGA - fa_link : reçoit des fichiers par le port série et lance le programme.
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
 *
 * À lancer sur la THEA1200 (ou un Amiga) depuis le Shell :  fa_link  [VITESSE 115200] [UNITE 0] [TIR]
 * TIR (1.6, pour Le Terrier) : le bouton de la manette ou le clic gauche de la souris arrête
 * fa_link (il faut d'abord les relâcher : le Tir qui l'a lancé ne compte pas).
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
 *                  1.4, écrire une disquette (une image ADF) dans un lecteur DF0: à DF3: :
 *                  A unité (ouvrir le lecteur) | K (CRC-32 des 160 pistes déjà sur la disquette) |
 *                  P piste (2) + position (2) + données (une piste complète = 5 632 octets est
 *                  écrite dès qu'elle est remplie) | Z (fin : relecture, CRC-32 de toute la disquette)
 * Amiga -> tour :  h version | k bien reçu (+ données pour K et Z) | n refus + raison |
 *                  r code de retour du programme
 * Chaque trame attend sa réponse : pas de débordement possible, une trame abîmée est renvoyée.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/serial.h>
#include <devices/trackdisk.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>

#define VERSION "fa_link 1.6 (FanouAGA)"
#define MAX_DONNEES 1100

static struct MsgPort *port, *tport;
static struct IOExtSer *ior, *iow, *ira;        /* ira : lecture d'un octet en attente */
static struct timerequest *tio;
static int ouvert, touvert;
static UBYTE lu[4096];
static LONG nlu, poslu;
static UBYTE trame[MAX_DONNEES + 8];
static UBYTE sortie[2 * (MAX_DONNEES + 8) + 2];
static BPTR fichier;
static ULONG recu, attendu;
static char chemin[256];
static int tir, tir_libre;                      /* option TIR : quitter avec la manette     */

/* Bouton de la manette (port 2) ou clic gauche (port 1) : CIA-A, actifs à 0. */
static int bouton(void)
{
    return (*(volatile UBYTE *)0xBFE001 & 0xC0) != 0xC0;
}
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
    if (touvert) CloseDevice((struct IORequest *)tio);
    if (tio) DeleteIORequest((struct IORequest *)tio);
    if (tport) DeleteMsgPort(tport);
    if (ouvert) CloseDevice((struct IORequest *)ior);
    if (ira) DeleteIORequest((struct IORequest *)ira);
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
    ior->io_SerFlags = SERF_XDISABLED | SERF_EOFMODE;  /* 0x11/0x13 seraient avalés par serial.device */
    ior->io_TermArray.TermArray0 = 0x7E7E7E7EUL;       /* 1.5 : une lecture se termine sur $7E, */
    ior->io_TermArray.TermArray1 = 0x7E7E7E7EUL;       /* la fin de trame envoyée par fa_send 1.5 */
    if (DoIO((struct IORequest *)ior)) {
        printf("fa_link : reglage du port refuse (%ld bauds)\n", (long)vitesse);
        return 0;
    }
    *iow = *ior;                                /* même appareil, même unité */
    iow->IOSer.io_Message.mn_ReplyPort = port;
    iow->io_SerFlags &= ~SERF_EOFMODE;          /* en EOFMODE, une écriture s'arrêterait au premier $7E */
    ira = (struct IOExtSer *)CreateIORequest(port, sizeof(struct IOExtSer));
    if (!ira) return 0;
    *ira = *ior;
    ira->IOSer.io_Message.mn_ReplyPort = port;
    /* 1.5 : timer.device pour les délais, au lieu de Delay(1) (1/50 s perdu à chaque trame) */
    tport = CreateMsgPort();
    tio = tport ? (struct timerequest *)CreateIORequest(tport, sizeof(struct timerequest)) : 0;
    if (!tio || OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)tio, 0)) {
        printf("fa_link : timer.device indisponible\n");
        return 0;
    }
    touvert = 1;
    return 1;
}

/* Un octet : -1 si rien ne vient avant « attente » cinquantièmes de seconde
   (0 = attendre sans fin), -2 si Ctrl-C.
   1.5 : une seule lecture par trame. serial.device remplit « lu » jusqu'au $7E qui termine
   chaque trame de fa_send 1.5 (SERF_EOFMODE) et ne réveille fa_link qu'à ce moment-là : la tour
   attend alors notre réponse et la ligne est muette. (Une lecture d'un octet, terminée à chaque
   octet, faisait perdre des octets sur la THEA1200 : ils arrivent sans pause.) */
static int octet(ULONG attente)
{
    ULONG sig, sport, stemps = 0, reste = attente, pas = 0;
    int casse = 0;
    if (poslu < nlu) return lu[poslu++];
    ira->IOSer.io_Command = CMD_READ;
    ira->IOSer.io_Data = lu;
    ira->IOSer.io_Length = sizeof lu;
    SendIO((struct IORequest *)ira);
    sport = 1UL << port->mp_SigBit;
    /* 1.6 : avec TIR, le minuteur sonne tous les dixièmes pour regarder les boutons ;
       le délai demandé est alors compté par tranches. */
    if (attente || tir) {
        stemps = 1UL << tport->mp_SigBit;
        pas = tir ? (attente && attente < 5 ? attente : 5) : attente;
        tio->tr_node.io_Command = TR_ADDREQUEST;
        tio->tr_time.tv_secs = pas / 50;
        tio->tr_time.tv_micro = (pas % 50) * 20000;
        SendIO((struct IORequest *)tio);
    }
    for (;;) {
        if (CheckIO((struct IORequest *)ira)) break;            /* trame (ou tampon) reçue */
        if (stemps && CheckIO((struct IORequest *)tio)) {
            WaitIO((struct IORequest *)tio);
            if (tir) {
                if (!bouton()) tir_libre = 1;
                else if (tir_libre) { casse = 1; stemps = 0; break; }
            }
            if (attente) {
                if (reste <= pas) { stemps = 0; break; }  /* délai écoulé */
                reste -= pas;
            }
            tio->tr_node.io_Command = TR_ADDREQUEST;
            tio->tr_time.tv_secs = pas / 50;
            tio->tr_time.tv_micro = (pas % 50) * 20000;
            SendIO((struct IORequest *)tio);
            continue;
        }
        sig = Wait(sport | stemps | SIGBREAKF_CTRL_C);
        if (sig & SIGBREAKF_CTRL_C) { casse = 1; break; }
    }
    if (!CheckIO((struct IORequest *)ira)) AbortIO((struct IORequest *)ira);
    WaitIO((struct IORequest *)ira);            /* un seul WaitIO par requête */
    if (stemps) {                               /* minuteur encore en route */
        if (!CheckIO((struct IORequest *)tio)) AbortIO((struct IORequest *)tio);
        WaitIO((struct IORequest *)tio);
    }
    nlu = (LONG)ira->IOSer.io_Actual;           /* même interrompue, la lecture garde ses octets */
    poslu = 0;
    if (casse) return -2;
    if (nlu > 0) return lu[poslu++];
    return -1;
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
    for (;;) {
        c = octet(n ? 100 : 0);                 /* 2 s sans rien au milieu d'une trame */
        if (c == -2) return -2;
        if (c < 0) { printf("trame %c incomplete : %u/%u octets\n", n ? trame[0] : '?', (unsigned)n, (unsigned)attendus); return -1; }
        if (c == 0x7E) {                        /* début (fa_send 1.4) ou fin (1.5) de trame */
            if (n == 0) continue;
            printf("trame %c incomplete : %u/%u octets\n", trame[0], (unsigned)n, (unsigned)attendus);
            return -1;
        }
        if (c == 0x7D) { esc = 1; continue; }
        if (esc) { c ^= 0x20; esc = 0; }
        if (n >= sizeof trame) return -1;
        trame[n++] = (UBYTE)c;
        if (n == 3) {
            total = (UWORD)((trame[1] << 8) | trame[2]);
            if (total > MAX_DONNEES) return -1;
            attendus = (UWORD)(total + 5);
        }
        if (n == attendus) break;               /* le $7E final, s'il vient, sera ignoré */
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

/* ------------------------------------------------------------------ disquette (1.4) */
#define PISTE (11 * 512)                     /* une face d'un cylindre DD : 5 632 octets */
#define NPISTES 160
static struct MsgPort *dport;
static struct IOExtTD *dio;
static int dunite = -1;
static UBYTE *piste_buf;
static char dnom[8];

static LONG td(UWORD commande, ULONG offset, ULONG longueur, APTR donnees)
{
    dio->iotd_Req.io_Command = commande;
    dio->iotd_Req.io_Offset = offset;
    dio->iotd_Req.io_Length = longueur;
    dio->iotd_Req.io_Data = donnees;
    dio->iotd_Req.io_Flags = 0;
    return DoIO((struct IORequest *)dio);
}

static void disque_fermer(void)
{
    if (dunite < 0) return;
    td(CMD_UPDATE, 0, 0, NULL);
    td(TD_MOTOR, 0, 0, NULL);
    CloseDevice((struct IORequest *)dio);
    Inhibit((STRPTR)dnom, DOSFALSE);          /* le DOS relit la disquette */
    printf("%s : disquette rendue au DOS.\n", dnom);
    dunite = -1;
}

static const char *disque_ouvrir(int u)
{
    disque_fermer();
    if (u < 0 || u > 3) return "unite";
    if (!dport && !(dport = CreateMsgPort())) return "memoire";
    if (!dio && !(dio = (struct IOExtTD *)CreateIORequest(dport, sizeof(struct IOExtTD)))) return "memoire";
    if (!piste_buf && !(piste_buf = (UBYTE *)AllocMem(PISTE, MEMF_CHIP | MEMF_CLEAR))) return "memoire";
    if (OpenDevice((STRPTR)TD_NAME, (ULONG)u, (struct IORequest *)dio, 0)) return "pas de lecteur";
    sprintf(dnom, "DF%d:", u);
    td(TD_CHANGESTATE, 0, 0, NULL);
    if (dio->iotd_Req.io_Actual) { CloseDevice((struct IORequest *)dio); return "pas de disquette"; }
    td(TD_PROTSTATUS, 0, 0, NULL);
    if (dio->iotd_Req.io_Actual) { CloseDevice((struct IORequest *)dio); return "protegee"; }
    Inhibit((STRPTR)dnom, DOSTRUE);           /* le DOS ne touche plus à la disquette */
    dunite = u;
    printf("%s : ecriture d'une image de disquette...\n", dnom);
    return NULL;
}

static ULONG crc32_bloc(ULONG c, const UBYTE *p, ULONG n)
{
    while (n--) c = table_crc32[(c ^ *p++) & 0xff] ^ (c >> 8);
    return c;
}

/* CRC-32 de chaque piste (K) ou de toute la disquette (Z) */
static int relire(UBYTE *crcs, ULONG *total)
{
    ULONG t, c, tout = 0xFFFFFFFFUL;
    for (t = 0; t < NPISTES; t++) {
        if (td(CMD_READ, t * PISTE, PISTE, piste_buf)) return 0;
        tout = crc32_bloc(tout, piste_buf, PISTE);
        if (crcs) {
            c = crc32_bloc(0xFFFFFFFFUL, piste_buf, PISTE) ^ 0xFFFFFFFFUL;
            crcs[t * 4] = (UBYTE)(c >> 24); crcs[t * 4 + 1] = (UBYTE)(c >> 16);
            crcs[t * 4 + 2] = (UBYTE)(c >> 8); crcs[t * 4 + 3] = (UBYTE)c;
        }
    }
    td(TD_MOTOR, 0, 0, NULL);
    *total = tout ^ 0xFFFFFFFFUL;
    return 1;
}

/* À l'ouverture : quels lecteurs, et quelle disquette dedans ? */
static void montrer_lecteurs(void)
{
    int u;
    struct MsgPort *mp = CreateMsgPort();
    struct IOExtTD *io = mp ? (struct IOExtTD *)CreateIORequest(mp, sizeof(struct IOExtTD)) : NULL;
    if (!io) return;
    for (u = 0; u < 4; u++) {
        if (OpenDevice((STRPTR)TD_NAME, (ULONG)u, (struct IORequest *)io, 0)) continue;
        io->iotd_Req.io_Command = TD_CHANGESTATE;
        DoIO((struct IORequest *)io);
        printf("  DF%d: %s", u, io->iotd_Req.io_Actual ? "vide" : "disquette");
        if (!io->iotd_Req.io_Actual) {
            io->iotd_Req.io_Command = TD_PROTSTATUS;
            DoIO((struct IORequest *)io);
            printf(io->iotd_Req.io_Actual ? " (protegee)" : " (inscriptible)");
        }
        printf("\n");
        CloseDevice((struct IORequest *)io);
    }
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(mp);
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
    for (i = 1; i < argc; i++) if (!strcmp(argv[i], "TIR") || !strcmp(argv[i], "tir")) tir = 1;
    printf("%s - port serie, unite %ld, %lu bauds. Ctrl-C pour quitter.\n", VERSION, (long)unite, vitesse);
    init_crc32();
    if (!ouvrir(unite, vitesse)) { fermer(); return 20; }
    printf("Lecteurs de disquettes :\n");
    montrer_lecteurs();
    if (tir) printf("Tir (manette) ou clic gauche : retour.\n");
    printf("En attente de la tour...\n");

    while (!fin) {
        int n = recevoir();
        if (n == -2) { printf(tir ? "Retour.\n" : "Ctrl-C : fin.\n"); break; }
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
        case 'A': {                                /* unité : ouvrir un lecteur pour l'écrire */
            const char *err = disque_ouvrir(trame[3]);
            if (err) refuser(err); else envoyer('k', NULL, 0);
            break;
        }
        case 'K': {                                /* CRC-32 des pistes présentes */
            static UBYTE crcs[NPISTES * 4];
            ULONG total;
            if (dunite < 0) { refuser("pas de lecteur ouvert"); break; }
            if (!relire(crcs, &total)) { refuser("lecture"); break; }
            envoyer('k', crcs, sizeof crcs);
            break;
        }
        case 'P': {                                /* piste (2) + position (2) + données */
            UWORD t = (UWORD)((trame[3] << 8) | trame[4]), o = (UWORD)((trame[5] << 8) | trame[6]);
            int m = n - 4;
            if (dunite < 0) { refuser("pas de lecteur ouvert"); break; }
            if (t >= NPISTES || m < 0 || (ULONG)o + m > PISTE) { refuser("piste"); break; }
            memcpy(piste_buf + o, trame + 7, (size_t)m);
            if ((ULONG)o + m == PISTE) {           /* piste complète : on l'écrit (le même envoi */
                if (td(TD_FORMAT, (ULONG)t * PISTE, PISTE, piste_buf)) { refuser("ecriture piste"); break; }
                printf("\r  piste %3u/160", (unsigned)t + 1);   /* deux fois ne gêne pas) */
                fflush(stdout);
            }
            envoyer('k', NULL, 0);
            break;
        }
        case 'Z': {                                /* fin : relire et rendre le CRC-32 */
            ULONG total;
            UBYTE c[4];
            if (dunite < 0) { refuser("pas de lecteur ouvert"); break; }
            td(CMD_UPDATE, 0, 0, NULL);
            td(CMD_CLEAR, 0, 0, NULL);             /* oublier le tampon : relire le disque */
            if (!relire(NULL, &total)) { refuser("relecture"); break; }
            printf("\n");
            disque_fermer();
            c[0] = (UBYTE)(total >> 24); c[1] = (UBYTE)(total >> 16); c[2] = (UBYTE)(total >> 8); c[3] = (UBYTE)total;
            envoyer('k', c, 4);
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
    disque_fermer();
    if (piste_buf) FreeMem(piste_buf, PISTE);
    if (dio) DeleteIORequest((struct IORequest *)dio);
    if (dport) DeleteMsgPort(dport);
    fermer();
    return 0;
}
