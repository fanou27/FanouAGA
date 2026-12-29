; FanouAGA - fa_spmux_asm.s : remplir les listes des sprites multiplexés (fa_spmux_list).
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
;
; Sur un A1200 sans mémoire fast, le processeur lit son code en mémoire chip : une boucle
; en C qui appelle une fonction par objet ne tient pas dans le cache d'instructions du
; 68020 (256 octets) et se relit à chaque tour. Cette boucle-ci y tient.
;
;   fa__spmux_liste(objets, n, etat)
;     objets : n x { img.l, x.w, y.w, h.w, ok.w }  (ok : écrit 1 si placé, 0 sinon)
;     etat   : { ecrit[4].l, fin[4].l, libre[4].w, canaux.w }   (2 ou 4 canaux)
; Une ligne en lecture 64 bits : [A 0 0 0][B 0 0 0] ; les mots de contrôle de même.

        machine 68020
        section code,code

        xdef    _fa__spmux_liste

_fa__spmux_liste:
        movem.l d2-d7/a2-a6,-(sp)       ; 11 registres : arguments à 4+44 = 48
        move.l  48(sp),a0               ; objets
        move.l  52(sp),d7               ; n
        move.l  56(sp),a5               ; etat
        move.w  40(a5),d6
        subq.w  #1,d6                   ; canaux - 1
        subq.l  #1,d7
        bmi.s   .fin
.objet: move.l  (a0)+,a1                ; image
        move.w  (a0)+,d0                ; x
        move.w  (a0)+,d1                ; y
        move.w  (a0)+,d2                ; h
        clr.w   (a0)                    ; ok = 0
        tst.w   d1
        bmi.s   .suivant
        move.w  d2,d3
        lsl.w   #4,d3
        add.w   #16,d3
        ext.l   d3                      ; octets : contrôle + h lignes
        moveq   #0,d5                   ; canal
.canal: cmp.w   32(a5,d5.w*2),d1        ; libre à cette ligne ?
        blt.s   .autre
        move.l  (a5,d5.w*4),a6
        lea     (a6,d3.l),a2
        cmp.l   16(a5,d5.w*4),a2
        bls.s   .ecrire
.autre: addq.w  #1,d5
        cmp.w   d6,d5
        bls.s   .canal
        bra.s   .suivant                ; aucun canal : à dessiner autrement
.ecrire:
        bsr.s   .dessine
        move.l  a6,(a5,d5.w*4)
        move.w  d1,d3
        add.w   d2,d3
        addq.w  #1,d3                   ; une ligne de libre ensuite
        move.w  d3,32(a5,d5.w*2)
        move.w  #1,(a0)
.suivant:
        addq.l  #2,a0
        dbf     d7,.objet
.fin:   movem.l (sp)+,d2-d7/a2-a6
        rts

; d0 = x  d1 = y  d2 = h  a1 = image  a6 = où écrire (avancé) ; d3, d4, a2 détruits
.dessine:
        movem.l d5-d7,-(sp)
        move.w  d0,d3
        add.w   #$80,d3                 ; hs
        move.w  d1,d4
        add.w   #$2c,d4                 ; vs
        move.w  d4,d7
        add.w   d2,d7                   ; ve
        move.w  d7,d5                   ; CTL = (ve<<8) | vs8<<2 | ve8<<1 | hs0
        lsl.w   #8,d5
        move.w  d4,d6
        lsr.w   #6,d6
        and.w   #4,d6
        or.w    d6,d5
        move.w  d7,d6
        lsr.w   #7,d6
        and.w   #2,d6
        or.w    d6,d5
        move.w  d3,d6
        and.w   #1,d6
        or.w    d6,d5
        move.w  d4,d6                   ; POS = (vs<<8) | (hs>>1)
        lsl.w   #8,d6
        lsr.w   #1,d3
        and.w   #$ff,d3
        or.w    d3,d6
        moveq   #0,d4
        move.w  d6,(a6)+
        move.w  d4,(a6)+
        move.l  d4,(a6)+
        move.w  d5,(a6)+
        move.w  d4,(a6)+
        move.l  d4,(a6)+
        move.w  d2,d7
        subq.w  #1,d7
.ligne: move.w  (a1)+,(a6)+
        move.w  d4,(a6)+
        move.l  d4,(a6)+
        move.w  (a1)+,(a6)+
        move.w  d4,(a6)+
        move.l  d4,(a6)+
        dbf     d7,.ligne
        movem.l (sp)+,d5-d7
        rts
