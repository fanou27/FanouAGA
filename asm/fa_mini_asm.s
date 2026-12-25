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
