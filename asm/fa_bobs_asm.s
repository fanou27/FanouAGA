; FanouAGA - fa_bobs_asm.s : préparer les blits de toute une liste de BOBs (fa_bobs_draw_list).
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
;
; Même travail que fa_bobs_draw (découpage, adresses, décalage), pour n objets, sans appel de
; fonction : les blits vont dans la file (fa_bobs.c la fait avancer par l'interruption du
; blitter) et les rectangles à effacer dans les listes du tampon.
;
;   fa__bobs_liste(objets, n, ctx)
;     objets : n x { bob.l, x.w, y.w }
;     ctx : 0 cx0 2 cy0 4 cx1 6 cy1 8 depth 10 dmots 12 rowbytes 14 -  16 modulo.l
;           20 planes.l 24 file.l 28 fin.w 30 fmax.w 32 rx.l 36 ry.l 40 rw.l 44 rh.l
;           48 rn.w 50 rmax.w 52 reste.w
;     fa_bob : 0 width 2 height 4 words 6 ax 8 ay 10 data.l 14 mask.l
;     blit   : 0 con0 2 con1 4 alwm 6 amod 8 cmod 10 sizv 12 sizh 14 apt 18 bpt 22 cdpt (26)

        machine 68020
        section code,code

        xdef    _fa__bobs_liste
_fa__bobs_liste:
        movem.l d2-d7/a2-a6,-(sp)       ; arguments à 4+44 = 48
        move.l  48(sp),a0
        move.l  56(sp),a5
        move.l  52(sp),d0
        move.w  d0,52(a5)
        beq     .fin
.objet: move.l  (a0)+,a1                ; le BOB
        move.w  (a0)+,d0                ; x
        move.w  (a0)+,d1                ; y
        move.w  48(a5),d2               ; place dans les listes ?
        cmp.w   50(a5),d2
        bhs     .suivant
        move.w  28(a5),d2
        cmp.w   30(a5),d2
        bhs     .suivant
        sub.w   6(a1),d0                ; gauche
        sub.w   8(a1),d1                ; haut
        move.w  2(a1),d2                ; h
        moveq   #0,d3                   ; saut
        cmp.w   2(a5),d1
        bge.s   .h1
        move.w  2(a5),d3
        sub.w   d1,d3
        sub.w   d3,d2
        move.w  2(a5),d1
.h1:    move.w  d1,d4
        add.w   d2,d4
        cmp.w   6(a5),d4
        ble.s   .h2
        move.w  6(a5),d2
        sub.w   d1,d2
.h2:    tst.w   d2
        ble     .suivant
        cmp.w   4(a5),d0                ; gauche >= cx1 ?
        bge     .suivant
        move.w  d0,d4
        add.w   (a1),d4
        cmp.w   (a5),d4                 ; gauche + largeur <= cx0 ?
        ble     .suivant
; l'entrée de la file (a2) et l'indice des rectangles (a4)
        move.w  28(a5),d4
        mulu.w  #26,d4
        move.l  24(a5),a2
        add.l   d4,a2
        move.w  48(a5),d4
        add.w   d4,d4
        move.w  d4,a4
        move.l  36(a5),a3
        move.w  d1,(a3,a4.w)            ; r_y = haut
        move.l  44(a5),a3
        move.w  d2,(a3,a4.w)            ; r_h = h
        move.w  d2,d4
        mulu.w  8(a5),d4
        move.w  d4,10(a2)               ; sizv = h x plans
        move.w  4(a1),d4
        add.w   d4,d4                   ; ligne_src
        move.w  d4,6(a2)
        mulu.w  d4,d3
        mulu.w  8(a5),d3                ; s = saut x ligne_src x plans
        mulu.w  18(a5),d1               ; o = haut x modulo
; horizontal
        move.w  4(a1),d5
        addq.w  #1,d5                   ; mots
        move.w  d0,d4
        and.w   #15,d4                  ; décalage
        tst.w   d0
        bge.s   .g1
        move.w  d0,d2                   ; à gauche de 0 : srcg mots sautés
        neg.w   d2
        add.w   #15,d2
        lsr.w   #4,d2
        cmp.w   d5,d2
        bhs     .suivant
        sub.w   d2,d5
        moveq   #0,d6
        move.w  d2,d6
        add.l   d6,d6
        add.l   d6,d3                   ; s += srcg x 2
        lsl.w   #4,d2
        add.w   d2,d0                   ; gauche += srcg x 16
.g1:    move.w  d0,d2                   ; à droite : coupe
        asr.w   #4,d2
        add.w   d5,d2
        sub.w   10(a5),d2
        moveq   #0,d6
        tst.w   d2
        ble.s   .c2
        cmp.w   d5,d2
        bhs     .suivant
        sub.w   d2,d5
        moveq   #-1,d6
.c2:    move.w  d6,4(a2)                ; alwm
        move.w  d0,d2
        asr.w   #4,d2
        ext.l   d2
        add.l   d2,d2
        add.l   d2,d1                   ; o += (gauche >> 4) x 2
        move.l  14(a1),d2
        add.l   d3,d2
        move.l  d2,14(a2)               ; A : masque
        move.l  10(a1),d2
        add.l   d3,d2
        move.l  d2,18(a2)               ; B : image
        move.l  20(a5),d2
        add.l   d1,d2
        move.l  d2,22(a2)               ; C et D : l'écran
        move.w  d4,d2
        ror.w   #4,d2
        move.w  d2,2(a2)                ; con1
        or.w    #$0fca,d2
        move.w  d2,(a2)                 ; con0
        move.w  d5,d2
        add.w   d2,d2
        move.w  6(a2),d6
        sub.w   d2,d6
        move.w  d6,6(a2)                ; amod
        move.w  12(a5),d6
        sub.w   d2,d6
        move.w  d6,8(a2)                ; cmod
        move.w  d5,12(a2)               ; sizh
        move.w  d0,d2
        and.w   #$fff0,d2
        move.l  32(a5),a3
        move.w  d2,(a3,a4.w)            ; r_x
        move.l  40(a5),a3
        move.w  d5,(a3,a4.w)            ; r_w
        addq.w  #1,28(a5)               ; fin de la file
        addq.w  #1,48(a5)               ; un rectangle de plus
.suivant:
        subq.w  #1,52(a5)
        bne     .objet
.fin:   movem.l (sp)+,d2-d7/a2-a6
        rts
