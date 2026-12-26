; FanouAGA - fa_sys_asm.s : lecture du VBR et interruption de la trame (niveau 3).
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.

        machine 68010

        section code,code

        xdef    _fa_get_vbr
        xdef    _fa_l3_handler
        xref    _fa_frames
        xref    _fa_vbl_cb
        xref    _fa_blit_cb

INTREQR = $01e
INTREQ  = $09c

; ULONG fa_get_vbr(void) : appelée par Supervisor(), rend le VBR dans d0.
_fa_get_vbr:
        movec   vbr,d0
        rte

; Interruption de niveau 3 : trame (VERTB), et par sécurité copper et blitter.
_fa_l3_handler:
        movem.l d0-d1/a0-a1/a5,-(sp)    ; le C peut modifier d0-d1/a0-a1
        lea     $dff000,a5
        move.w  INTREQR(a5),d0
        btst    #5,d0                   ; VERTB : une nouvelle trame commence
        beq.s   .autres
        addq.l  #1,_fa_frames
        move.l  _fa_vbl_cb,d1           ; fonction du jeu à appeler, s'il y en a une
        beq.s   .acq_vbl
        move.l  d1,a0
        jsr     (a0)
        lea     $dff000,a5
.acq_vbl:
        move.w  #$0020,INTREQ(a5)       ; deux fois : le 68020 va plus vite que le bus
        move.w  #$0020,INTREQ(a5)
.autres:
        move.w  INTREQR(a5),d0
        btst    #6,d0                   ; BLIT : le blitter a fini
        beq.s   .copper
        move.w  #$0040,INTREQ(a5)       ; acquitter d'abord : le suivant peut finir vite
        move.w  #$0040,INTREQ(a5)
        move.l  _fa_blit_cb,d1          ; la file des BOBs lance le suivant (fa_bobs.c)
        beq.s   .copper
        move.l  d1,a0
        jsr     (a0)
        lea     $dff000,a5
.copper:
        move.w  INTREQR(a5),d0
        and.w   #$0010,d0               ; COPER : on l'acquitte sans rien faire
        beq.s   .sortie
        move.w  d0,INTREQ(a5)
        move.w  d0,INTREQ(a5)
.sortie:
        movem.l (sp)+,d0-d1/a0-a1/a5
        nop
        rte
