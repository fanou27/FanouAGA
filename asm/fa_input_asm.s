; FanouAGA - fa_input_asm.s : interruption du clavier (niveau 2, port série du CIA-A).
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
;
; Le clavier envoie chaque touche sur le port série du CIA-A, octet inversé et
; décalé d'un bit ; bit 7 = 1 quand la touche est relâchée. Après chaque octet, il
; attend une « poignée de main » : la ligne KDAT tirée à 0 pendant au moins 85 µs.

        section code,code

        xdef    _fa_l2_handler
        xref    _fa_keys
        xref    _fa_hits

INTREQR = $01e
INTREQ  = $09c
VHPOSR  = $006
CIAA_SDR = $bfec01
CIAA_ICR = $bfed01
CIAA_CRA = $bfee01

_fa_l2_handler:
        movem.l d0-d2/a0/a5,-(sp)
        lea     $dff000,a5
        move.w  INTREQR(a5),d0
        btst    #3,d0                   ; PORTS
        beq.s   .sortie
        move.b  CIAA_ICR,d0             ; lire l'ICR l'efface
        btst    #3,d0                   ; SP : un octet est arrivé du clavier
        beq.s   .acquitte
        move.b  CIAA_SDR,d0
        or.b    #$40,CIAA_CRA           ; port série en sortie : KDAT à 0
        not.b   d0
        ror.b   #1,d0                   ; d0 = code de la touche, bit 7 = relâchée
        moveq   #0,d1
        move.b  d0,d1
        and.w   #$7f,d1
        lea     _fa_keys,a0
        tst.b   d0
        bmi.s   .relache
        move.b  #1,(a0,d1.w)
        lea     _fa_hits,a0
        move.b  #1,(a0,d1.w)
        bra.s   .attente
.relache:
        clr.b   (a0,d1.w)
.attente:                               ; 3 lignes de balayage, environ 190 µs
        moveq   #3-1,d2
.ligne: move.b  VHPOSR(a5),d1
.meme:  cmp.b   VHPOSR(a5),d1
        beq.s   .meme
        dbf     d2,.ligne
        and.b   #$bf,CIAA_CRA           ; port série en entrée : fin de la poignée de main
.acquitte:
        move.w  #$0008,INTREQ(a5)
        move.w  #$0008,INTREQ(a5)
.sortie:
        movem.l (sp)+,d0-d2/a0/a5
        nop
        rte
