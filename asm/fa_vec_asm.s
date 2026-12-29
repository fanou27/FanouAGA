; FanouAGA - fa_vec_asm.s : les arêtes des polygones de fa_vec, un point par ligne.
; (c) 2026 ALONSO Stéphane [Fanou] - aidé par Claude - licence MIT, voir LICENSE.
;
;   fa__vec_poly : les arêtes d'un polygone, un point par ligne (OU exclusif, BFCHG : le pixel x est
;   le bit x de la ligne), et sa boîte ; fa__vec_partie : les blits d'une partie.
; Le tampon d'un plan a 16 octets par ligne (128 pixels), comme une ligne de sprite en 64 bits.

        machine 68020
        section code,code

; fa__vec_partie(a0 = contexte) : les blits d'une partie, sans repasser par le C (tout tient dans le
; cache d'instructions du 68020 ; sans mémoire fast, chaque instruction lue en chip coûte cher).
;   contexte : 0 tampon.l  4 plans.l x 4 (données des sprites gauche pair, gauche impair, droit pair,
;              droit impair, ligne 0)  20 plans à poser.w  22 couleur.w  24 x0.w 26 x1.w (mots, 0-7)
;              28 y0.w 30 y1.w (lignes)
; 1. remplissage du rectangle (descendant, inclusif) ; 2. chaque plan, moitié gauche puis droite :
; D = A OU C (bit de la couleur à 1) ou NON A ET C (à 0) ; 3. effacement du rectangle du tampon.
BLTCON0 = $040
BLTCON1 = $042
BLTAFWM = $044
BLTCPT  = $048
BLTAPT  = $050
BLTDPT  = $054
BLTSIZV = $05C
BLTSIZH = $05E
BLTCMOD = $060
BLTAMOD = $064
BLTDMOD = $066
BLTBMOD = $062
BLTADAT = $074
BLTBDAT = $072
DMACONR = $002

attendre macro
        tst.w   DMACONR(a5)
.\@:    btst    #6,DMACONR(a5)
        bne.s   .\@
        endm

        xdef    _fa__vec_partie
_fa__vec_partie:
        movem.l d2-d7/a2-a5,-(sp)
        lea     $dff000,a5
        move.w  28(a0),d4               ; y0
        move.w  30(a0),d5
        sub.w   d4,d5
        addq.w  #1,d5                   ; d5 = lignes
        move.w  24(a0),d2               ; x0 (mot)
        move.w  26(a0),d3               ; x1
        move.l  (a0),a1                 ; tampon
        move.w  d4,d0
        lsl.w   #4,d0
        lea     (a1,d0.w),a2            ; a2 = tampon, ligne y0
        ; --- 1. remplir : depuis le dernier mot (ligne y1, mot x1)
        move.w  d3,d6
        sub.w   d2,d6
        addq.w  #1,d6                   ; d6 = mots
        moveq   #16,d7
        sub.w   d6,d7
        sub.w   d6,d7                   ; d7 = modulo
        move.w  30(a0),d0
        lsl.w   #4,d0
        move.w  d3,d1
        add.w   d1,d1
        add.w   d1,d0
        lea     (a1,d0.w),a3
        attendre
        move.l  #$ffffffff,BLTAFWM(a5)
        move.w  #$09f0,BLTCON0(a5)
        move.w  #$000a,BLTCON1(a5)
        move.l  a3,BLTAPT(a5)
        move.l  a3,BLTDPT(a5)
        move.w  d7,BLTAMOD(a5)
        move.w  d7,BLTDMOD(a5)
        move.w  d5,BLTSIZV(a5)
        move.w  d6,BLTSIZH(a5)
        ; --- 2. poser, moitié gauche (mots 0-3) puis droite (4-7)
        moveq   #0,d1                   ; d1 = moitié (0, puis 4)
.moitie:
        move.w  d2,d6                   ; wa = max(x0, moitié)
        cmp.w   d1,d6
        bge.s   .a1
        move.w  d1,d6
.a1:    move.w  d1,d0
        addq.w  #3,d0                   ; wb = min(x1, moitié + 3)
        cmp.w   d3,d0
        ble.s   .a2
        move.w  d3,d0
.a2:    sub.w   d6,d0
        bmi     .suite                  ; rien dans cette moitié
        addq.w  #1,d0                   ; d0 = mots
        moveq   #16,d7
        sub.w   d0,d7
        sub.w   d0,d7                   ; d7 = modulo
        move.w  d6,a4                   ; wa
        lea     (a2,a4.w),a3
        lea     (a3,a4.w),a3            ; a3 = tampon + y0*16 + wa*2
        sub.w   d1,d6
        add.w   d6,d6                   ; d6 = (wa - moitié) * 2
        move.w  d4,a4
        move.l  a4,d4
        lsl.l   #4,d4                   ; d4.l = y0 * 16
        add.w   d6,d4                   ; + décalage dans la moitié
        swap    d0                      ; d0 haut = mots
        clr.w   d0                      ; d0 bas = plan
.plan:  btst    d0,21(a0)               ; plans à poser (octet bas)
        beq.s   .plan_suivant
        move.w  d1,d6
        lsr.w   #1,d6                   ; moitié 4 -> 2 (sprites droits)
        move.w  d0,a4
        exg     d0,a4
        lsr.w   #1,d0
        add.w   d0,d6                   ; sprite = moitié/2 + plan/2
        exg     d0,a4
        lsl.w   #2,d6
        move.l  4(a0,d6.w),a1           ; données du sprite, ligne 0
        add.l   d4,a1
        btst    #0,d0
        beq.s   .bas
        addq.l  #8,a1                   ; plan haut du sprite : 8 octets plus loin
.bas:   move.w  #$0b0a,d6               ; NON A ET C
        btst    d0,23(a0)               ; bit du plan dans la couleur
        beq.s   .zero
        move.w  #$0bfa,d6               ; A OU C
.zero:  attendre
        move.w  d6,BLTCON0(a5)
        move.w  #0,BLTCON1(a5)
        move.l  a3,BLTAPT(a5)
        move.l  a1,BLTCPT(a5)
        move.l  a1,BLTDPT(a5)
        move.w  d7,BLTAMOD(a5)
        move.w  d7,BLTCMOD(a5)
        move.w  d7,BLTDMOD(a5)
        move.w  d5,BLTSIZV(a5)
        swap    d0
        move.w  d0,BLTSIZH(a5)
        swap    d0
.plan_suivant:
        addq.w  #1,d0
        cmp.w   #4,d0
        blo.s   .plan
        move.w  28(a0),d4               ; y0 de nouveau
.suite: addq.w  #4,d1
        cmp.w   #8,d1
        blo     .moitie
        ; --- 3. effacer le rectangle du tampon
        move.w  d3,d6
        sub.w   d2,d6
        addq.w  #1,d6
        moveq   #16,d7
        sub.w   d6,d7
        sub.w   d6,d7
        lea     (a2,d2.w),a3
        lea     (a3,d2.w),a3
        attendre
        move.w  #$0100,BLTCON0(a5)
        move.w  #0,BLTCON1(a5)
        move.l  a3,BLTDPT(a5)
        move.w  d7,BLTDMOD(a5)
        move.w  d5,BLTSIZV(a5)
        move.w  d6,BLTSIZH(a5)
        movem.l (sp)+,d2-d7/a2-a5
        rts

; d0 = fa__vec_poly(a0 = contexte) : les arêtes d'un polygone convexe dans le tampon, et sa boîte.
;   contexte : 0 sommets.l (n x (x signé, y vers le haut) en octets)  4 n.w  6 miroir.w  8 hauteur.w
;              10 tampon.l  14 inverses.l (65536 / dy, dy de 0 à 255)
;              18 x0.w 20 x1.w (mots)  22 y0.w 24 y1.w (lignes) : la boîte, écrite en sortie
; Rend 0 si le polygone n'a aucune ligne (plat ou hors de la figure). Ancre : colonne 56 (71 en miroir).
ANCRE   = 56
        xdef    _fa__vec_poly
_fa__vec_poly:
        movem.l d2-d7/a2-a6,-(sp)
        move.l  a0,a6
        lea     -128(sp),sp             ; 32 sommets x (x.w, y.w)
        move.l  sp,a2
        move.l  (a6),a0
        move.w  4(a6),d7
        cmp.w   #32,d7
        bls.s   .n_ok
        moveq   #32,d7
.n_ok:  subq.w  #1,d7
        bmi     .vide
        move.w  8(a6),d6
        subq.w  #1,d6                   ; d6 = hauteur - 1
        move.w  #127,d4                 ; xmin
        moveq   #0,d5                   ; xmax
        swap    d4
        move.w  d6,d4                   ; d4 = xmin:ymin
        swap    d5
        clr.w   d5                      ; d5 = xmax:ymax
        move.l  a2,a1
        move.w  d7,d3
.sommet:
        move.b  (a0)+,d0
        ext.w   d0
        tst.w   6(a6)
        beq.s   .droit
        neg.w   d0
        add.w   #127-ANCRE,d0
        bra.s   .cx
.droit: add.w   #ANCRE,d0
.cx:    bpl.s   .cx1
        moveq   #0,d0
.cx1:   cmp.w   #127,d0
        ble.s   .cx2
        moveq   #127,d0
.cx2:   moveq   #0,d1
        move.b  (a0)+,d1
        neg.w   d1
        add.w   d6,d1                   ; y = hauteur - 1 - y
        bpl.s   .cy1
        moveq   #0,d1
.cy1:   cmp.w   d6,d1
        ble.s   .cy2
        move.w  d6,d1
.cy2:   move.w  d0,(a1)+
        move.w  d1,(a1)+
        cmp.w   d4,d1                   ; ymin
        bge.s   .m1
        move.w  d1,d4
.m1:    cmp.w   d5,d1                   ; ymax
        ble.s   .m2
        move.w  d1,d5
.m2:    swap    d4
        cmp.w   d4,d0
        bge.s   .m3
        move.w  d0,d4
.m3:    swap    d4
        swap    d5
        cmp.w   d5,d0
        ble.s   .m4
        move.w  d0,d5
.m4:    swap    d5
        dbra    d3,.sommet
        cmp.w   d4,d5
        ble     .vide                   ; ymax <= ymin
        ; --- les arêtes (au processeur : un BFCHG par ligne ; essayé au blitter en mode ligne : plus lent,
        ; à cause de la mise en place de chaque arête)
        move.l  10(a6),a3               ; tampon
        move.l  14(a6),a4               ; inverses
        move.l  a2,a1                   ; sommet i
        move.w  d7,d3                   ; n - 1
.arete: lea     4(a1),a0                ; sommet j = i + 1, ou le premier
        tst.w   d3
        bne.s   .j_ok
        move.l  a2,a0
.j_ok:  move.w  (a1),d0                 ; xa
        move.w  2(a1),d1                ; ya
        move.w  (a0),d2                 ; xb
        move.w  2(a0),d6                ; yb
        cmp.w   d1,d6
        beq.s   .arete_suivante
        bgt.s   .ordre
        exg     d0,d2
        exg     d1,d6
.ordre: sub.w   d1,d6                   ; d6 = dy (> 0)
        sub.w   d0,d2                   ; d2 = dx (pixels)
        ext.l   d2
        move.w  d6,d7
        add.w   d7,d7
        add.w   d7,d7
        muls.l  (a4,d7.w),d2            ; pente en 16.16
        swap    d0
        clr.w   d0
        add.l   #$8000,d0               ; x en 16.16
        move.w  d1,d7
        lsl.w   #4,d7
        lea     (a3,d7.w),a5            ; ligne ya
        subq.w  #1,d6
.point: move.l  d0,d7
        swap    d7                      ; partie entière de x
        move.w  d7,d1
        lsr.w   #3,d1                   ; l'octet
        not.w   d7                      ; le bit : 7 - (x & 7) (BCHG en mémoire : numéro modulo 8)
        bchg    d7,(a5,d1.w)            ; un octet lu et écrit (BFCHG sur 32 bits coûtait plus cher en chip)
        add.l   d2,d0
        lea     16(a5),a5
        dbra    d6,.point
.arete_suivante:
        addq.l  #4,a1
        dbra    d3,.arete
        ; --- la boîte
        move.l  d4,d0
        swap    d0
        lsr.w   #4,d0
        move.w  d0,18(a6)               ; x0
        move.l  d5,d0
        swap    d0
        lsr.w   #4,d0
        move.w  d0,20(a6)               ; x1
        move.w  d4,22(a6)               ; y0
        subq.w  #1,d5
        move.w  d5,24(a6)               ; y1 = ymax - 1
        moveq   #1,d0
        bra.s   .sortie
.vide:  moveq   #0,d0
.sortie:
        lea     128(sp),sp
        movem.l (sp)+,d2-d7/a2-a6
        rts

; fa__vec_zero(a0 = adresse, d0 = octets, multiple de 16) : met une zone de mémoire chip à zéro au
; processeur. Sur l'A1200, le 68020 écrit 32 bits d'un coup dans la mémoire chip : deux fois plus de
; données par accès que le blitter (16 bits), et sans mise en place.
        xdef    _fa__vec_zero
_fa__vec_zero:
        movem.l d2-d4,-(sp)
        moveq   #0,d1
        moveq   #0,d2
        moveq   #0,d3
        moveq   #0,d4
        lsr.l   #4,d0                   ; blocs de 16 octets
        subq.l  #1,d0
        bmi.s   .fin
.bloc:  move.l  d1,(a0)+
        move.l  d2,(a0)+
        move.l  d3,(a0)+
        move.l  d4,(a0)+
        dbra    d0,.bloc
.fin:   movem.l (sp)+,d2-d4
        rts
