; FanouAGA - fa_boxes_asm.s : collisions de boîtes en série (fa_boxes_first).
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
;
; Pour chaque objet (un tir), la première boîte (un ennemi) qui le touche. La boucle
; intérieure (4 comparaisons) tient dans le cache du 68020 : 30 tirs contre 15 ennemis
; coûtent quelques lignes d'écran, même sans mémoire fast.
;
;   fa_boxes_first(objets, n, boites, m, res)
;     objets, boites : { x0.w, y0.w, x1.w, y1.w } (bornes comprises)
;     res[i] (octet) = numéro de la première boîte touchée par l'objet i, ou -1

        machine 68020
        section code,code

        xdef    _fa_boxes_first
_fa_boxes_first:
        movem.l d2-d7/a2-a3,-(sp)       ; 8 registres : arguments à 4+32 = 36
        move.l  36(sp),a0
        move.l  40(sp),d7
        move.l  44(sp),a1
        move.l  48(sp),d6
        move.l  52(sp),a2
        subq.w  #1,d7
        bmi.s   .fin
        subq.w  #1,d6                   ; m - 1 (-1 : aucune boîte)
.objet: movem.w (a0)+,d0-d3             ; x0, y0, x1, y1
        move.l  a1,a3
        moveq   #0,d4
        move.w  d6,d5
        bmi.s   .aucune
.boite: cmp.w   4(a3),d0                ; x0 > bx1 ?
        bgt.s   .non
        cmp.w   (a3),d2                 ; x1 < bx0 ?
        blt.s   .non
        cmp.w   6(a3),d1                ; y0 > by1 ?
        bgt.s   .non
        cmp.w   2(a3),d3                ; y1 < by0 ?
        blt.s   .non
        move.b  d4,(a2)+
        bra.s   .suite
.non:   addq.l  #8,a3
        addq.w  #1,d4
        dbf     d5,.boite
.aucune:
        st      (a2)+
.suite: dbf     d7,.objet
.fin:   movem.l (sp)+,d2-d7/a2-a3
        rts
