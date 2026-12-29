; FanouAGA - fa_mini_asm.s : dessin et effacement des petits objets (fa_mini), en assembleur.
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
;
; Sous 8 plans AGA, chaque accès du processeur à la mémoire chip coûte cher, et le
; code de vbcc pour ces petites boucles aussi : tout est donc ici. On ne touche
; qu'aux plans dont l'image se sert, sans découpe : le dessin fait un OU, l'effacement
; un ET avec le masque inversé ; les octets de masque nul sont sautés.
;
; Données préparées d'une image, pour un décalage : 5 blocs de h x oc octets
; (le masque, puis les plans 0, 1, 2 et 3).
;
;   fa__mini_dessine(o, d, h, oc, plans, rb, mod)
;   fa__mini_efface(lo, ld, lh, lp, n, rb, mod)   tous les objets d'une liste :
;       lo[i] = où, ld[i] = données, lh[i] = h x 256 + oc (mot), lp[i] = plans (octet)
; Arguments sur la pile, 32 bits chacun.

        machine 68020
        section code,code

        xdef    _fa__mini_dessine
        xdef    _fa__mini_efface

; ---------------------------------------------------------------- dessin d'un objet
; a0 = o (plan 0)   a1 = masque   d7 = h   d6 = oc   d5 = plans   d4 = rb   d3 = mod
; a4 = taille d'un bloc (h x oc)
_fa__mini_dessine:
        movem.l d2-d7/a2-a4,-(sp)       ; 9 registres : arguments à 4+36 = 40
        move.l  40(sp),a0
        move.l  44(sp),a1
        move.l  48(sp),d7
        move.l  52(sp),d6
        move.l  56(sp),d5
        move.l  60(sp),d4
        move.l  64(sp),d3
        move.w  d7,d0
        mulu.w  d6,d0
        move.l  d0,a4                   ; a4 = h x oc
        move.l  a1,a2                   ; a2 = données du plan courant
        subq.w  #1,d7                   ; h - 1 pour dbf
        subq.w  #1,d6                   ; oc - 1 pour dbf
.plan:  add.l   a4,a2                   ; bloc suivant (plan 0 au premier tour)
        lsr.b   #1,d5
        bcc.s   .rien_plan
        move.l  a0,-(sp)
        move.l  a1,a3                   ; masque
        move.l  a2,-(sp)
        move.w  d7,d2
.ligne: move.w  d6,d1
        move.l  a0,-(sp)
.octet: tst.b   (a3)+
        beq.s   .saute
        move.b  (a2),d0
        or.b    d0,(a0)
.saute: addq.l  #1,a2
        addq.l  #1,a0
        dbf     d1,.octet
        move.l  (sp)+,a0
        add.l   d3,a0
        dbf     d2,.ligne
        move.l  (sp)+,a2
        move.l  (sp)+,a0
.rien_plan:
        add.l   d4,a0                   ; plan suivant de l'écran
        tst.b   d5
        bne.s   .plan
        movem.l (sp)+,d2-d7/a2-a4
        rts

; ---------------------------------------------------------------- effacement d'une liste
_fa__mini_efface:
        movem.l d2-d7/a2-a6,-(sp)       ; 11 registres : arguments à 4+44 = 48
        move.l  48(sp),a4               ; lo
        move.l  52(sp),a5               ; ld
        move.l  56(sp),a6               ; lh
        move.l  60(sp),d7               ; lp (adresse)
        move.l  64(sp),d0               ; n
        move.l  68(sp),d4               ; rb
        move.l  72(sp),d3               ; mod
        subq.w  #1,d0
        bmi     .fin
        move.l  d7,a3                   ; a3 = lp
.objet: move.w  d0,-(sp)
        move.l  (a4)+,a0                ; o
        move.l  (a5)+,a1                ; masque
        move.w  (a6)+,d6
        moveq   #0,d7
        move.w  d6,d7
        lsr.w   #8,d7                   ; h
        and.w   #255,d6                 ; oc
        move.b  (a3)+,d5                ; plans
        subq.w  #1,d7
        subq.w  #1,d6
.plan:  lsr.b   #1,d5
        bcc.s   .rien_plan
        move.l  a0,a2
        move.l  a1,-(sp)
        move.w  d7,d2
.ligne: move.w  d6,d1
        move.l  a2,-(sp)
.octet: move.b  (a1)+,d0
        beq.s   .saute
        not.b   d0
        and.b   d0,(a2)
.saute: addq.l  #1,a2
        dbf     d1,.octet
        move.l  (sp)+,a2
        add.l   d3,a2
        dbf     d2,.ligne
        move.l  (sp)+,a1
.rien_plan:
        add.l   d4,a0
        tst.b   d5
        bne.s   .plan
        move.w  (sp)+,d0
        dbf     d0,.objet
.fin:   movem.l (sp)+,d2-d7/a2-a6
        rts

; ---------------------------------------------------------------- toute une liste à dessiner
;   fa__mini_liste(objets, n, ctx)   (fa_mini_draw_list : même travail que fa_mini_draw)
;     objets : n x { mini.l, x.w, y.w }
;     ctx    : 0 cx0  2 cy0  4 cx1  6 cy1  8 haut  10 n  12 max  14 off_decal
;              16 ligne  20 planes  24 rb  28 mod  32 lo  36 ld  40 lh  44 lp
; fa_mini : 0 w  2 h  4 ax  6 ay  8 octets  12 plans (octet)
        xdef    _fa__mini_liste
_fa__mini_liste:
        movem.l d2-d7/a2-a6,-(sp)       ; arguments à 4+44 = 48
        move.l  48(sp),a4
        move.l  52(sp),d7
        move.l  56(sp),a5
        subq.l  #1,d7
        bmi     .lfin
.lobj:  move.l  (a4)+,a1                ; l'image
        move.w  (a4)+,d0                ; x
        move.w  (a4)+,d1                ; y
        sub.w   4(a1),d0
        sub.w   6(a1),d1
        cmp.w   (a5),d0
        blt     .lsuiv
        cmp.w   2(a5),d1
        blt     .lsuiv
        move.w  d0,d2
        add.w   (a1),d2
        cmp.w   4(a5),d2
        bgt     .lsuiv
        move.w  d1,d2
        add.w   2(a1),d2
        cmp.w   6(a5),d2
        bgt     .lsuiv
        cmp.w   8(a5),d1
        bhs     .lsuiv
        move.w  10(a5),d2               ; n
        cmp.w   12(a5),d2
        bhs     .lsuiv
        move.l  16(a5),a0               ; o = planes + ligne[y] + x / 8
        move.l  (a0,d1.w*4),d3
        move.l  20(a5),a0
        add.l   d3,a0
        moveq   #0,d3
        move.w  d0,d3
        lsr.w   #3,d3
        add.l   d3,a0
        and.w   #7,d0                   ; d = decal[x & 7]
        move.w  14(a5),d3
        lea     (a1,d3.w),a2
        move.l  (a2,d0.w*4),a2
        move.l  32(a5),a3               ; la liste d'effacement de ce tampon
        move.l  a0,(a3,d2.w*4)
        move.l  36(a5),a3
        move.l  a2,(a3,d2.w*4)
        move.w  2(a1),d3
        lsl.w   #8,d3
        or.w    8(a1),d3
        move.l  40(a5),a3
        move.w  d3,(a3,d2.w*2)
        move.b  12(a1),d5               ; plans
        move.l  44(a5),a3
        move.b  d5,(a3,d2.w)
        addq.w  #1,d2
        move.w  d2,10(a5)
        move.w  2(a1),d6                ; taille d'un bloc : h x octets
        mulu.w  8(a1),d6
        move.l  d6,a6
        move.w  2(a1),d4
        subq.w  #1,d4                   ; h - 1
        move.w  8(a1),d3
        subq.w  #1,d3                   ; octets - 1
        move.l  a2,a1                   ; a1 = masque
        move.l  a1,a3                   ; a3 = données du plan courant
.lplan: add.l   a6,a3
        lsr.b   #1,d5
        bcc.s   .lrien
        movem.l a0/a3,-(sp)
        move.l  a1,a2
        move.w  d4,d2
.llig:  move.w  d3,d1
        move.l  a0,d0
.loct:  tst.b   (a2)+
        beq.s   .lsaut
        move.b  (a3),d6
        or.b    d6,(a0)
.lsaut: addq.l  #1,a3
        addq.l  #1,a0
        dbf     d1,.loct
        move.l  d0,a0
        add.l   28(a5),a0
        dbf     d2,.llig
        movem.l (sp)+,a0/a3
.lrien: add.l   24(a5),a0
        tst.b   d5
        bne.s   .lplan
.lsuiv: dbf     d7,.lobj
.lfin:  movem.l (sp)+,d2-d7/a2-a6
        rts
