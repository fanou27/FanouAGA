/*
 * fa_serie - test du port série de la THEA1200 (FanouAGA).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
 *
 * Ouvre serial.device (unité 0, 9600 bauds par défaut, 8N1, sans contrôle de flux),
 * affiche tout ce qui arrive et envoie « bonjour ici TheA1200 #n » toutes les 10 s.
 * Tourne jusqu'à Ctrl-C.  Usage : fa_serie [bauds] [unite]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <devices/serial.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>

static const char version[] = "$VER: fa_serie 1.0 (20.12.2026)";

int main(int argc, char **argv)
{
    ULONG vitesse = argc > 1 ? strtoul(argv[1], NULL, 10) : 9600;
    ULONG unite = argc > 2 ? strtoul(argv[2], NULL, 10) : 0;
    struct MsgPort *port;
    struct IOExtSer *io;
    char tampon[257], msg[64];
    ULONG n = 0, recus = 0;
    LONG tic = 0, err;
    (void)version;

    printf("\n=== fa_serie 1.0 : test du port serie (FanouAGA) ===\n");
    printf("serial.device unite %lu, %lu bauds, 8N1, sans controle de flux\n",
           (unsigned long)unite, (unsigned long)vitesse);
    printf("Envoi de \"bonjour ici TheA1200\" toutes les 10 s. Ctrl-C pour quitter.\n\n");

    port = CreateMsgPort();
    io = port ? (struct IOExtSer *)CreateIORequest(port, sizeof(struct IOExtSer)) : NULL;
    if (!io) { printf("ERREUR : plus de memoire\n"); return 20; }

    io->io_SerFlags = SERF_XDISABLED | SERF_SHARED;
    err = OpenDevice((STRPTR)"serial.device", unite, (struct IORequest *)io, 0);
    if (err) {
        printf("ERREUR : OpenDevice serial.device unite %lu -> code %ld\n",
               (unsigned long)unite, (long)err);
        DeleteIORequest((struct IORequest *)io); DeleteMsgPort(port);
        Delay(500);
        return 20;
    }
    printf("serial.device ouvert.\n");

    io->IOSer.io_Command = SDCMD_SETPARAMS;
    io->io_Baud = vitesse;
    io->io_RBufLen = 4096;
    io->io_ReadLen = io->io_WriteLen = 8;
    io->io_StopBits = 1;
    io->io_SerFlags = SERF_XDISABLED | SERF_SHARED;   /* ni XON/XOFF ni RTS/CTS */
    err = DoIO((struct IORequest *)io);
    printf("Reglage %lu bauds : %s (code %ld)\n\n", (unsigned long)vitesse,
           err ? "REFUSE" : "ok", (long)err);

    for (;;) {
        if (SetSignal(0, 0) & SIGBREAKF_CTRL_C) break;

        /* ce qui est arrivé : on le lit et on l'affiche tel quel */
        io->IOSer.io_Command = SDCMD_QUERY;
        DoIO((struct IORequest *)io);
        while (io->IOSer.io_Actual > 0) {
            ULONG k = io->IOSer.io_Actual > 256 ? 256 : io->IOSer.io_Actual;
            io->IOSer.io_Command = CMD_READ;
            io->IOSer.io_Data = tampon;
            io->IOSer.io_Length = k;
            DoIO((struct IORequest *)io);
            k = io->IOSer.io_Actual;
            tampon[k] = 0;
            for (ULONG i = 0; i < k; i++)        /* rend visibles les octets de contrôle */
                if ((UBYTE)tampon[i] < 32 && tampon[i] != '\n') tampon[i] = '.';
            recus += k;
            printf("<- %s", tampon);
            if (k && tampon[k - 1] != '\n') printf("\n");
            io->IOSer.io_Command = SDCMD_QUERY;
            DoIO((struct IORequest *)io);
        }

        /* toutes les 10 s : un message */
        if (tic == 0) {
            sprintf(msg, "bonjour ici TheA1200 #%lu\r\n", (unsigned long)++n);
            io->IOSer.io_Command = CMD_WRITE;
            io->IOSer.io_Data = msg;
            io->IOSer.io_Length = strlen(msg);
            err = DoIO((struct IORequest *)io);
            printf("-> envoi #%lu %s  (recus jusqu'ici : %lu octets)\n", (unsigned long)n,
                   err ? "ECHEC" : "ok", (unsigned long)recus);
        }
        tic = (tic + 1) % 100;
        Delay(5);                                 /* 1/10 s */
    }

    printf("\nArret demande. %lu messages envoyes, %lu octets recus.\n",
           (unsigned long)n, (unsigned long)recus);
    CloseDevice((struct IORequest *)io);
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
    return 0;
}
