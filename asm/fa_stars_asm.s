; FanouAGA - fa_stars_asm.s : effacer, avancer et dessiner les étoiles (fa_stars_draw).
; (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
;
; La boucle tient dans le cache d'instructions du 68020 (256 octets) : sans mémoire fast,
; c'est ce qui compte le plus. Une étoile qui sort à gauche revient à droite à la même
; ligne ; son numéro est noté, et fa_stars.c lui tire une nouvelle ligne pour la suite.
;
;   fa__stars(ctx)
;   ctx : 0 base.l  4 rb.l  8 rb2.l  12 rb3.l  16 ex.l  20 eoff.l  24 eattr.l
;         28 n.w  30 sh.w  32 (libre)  36 t0.l  40 t1.l  44 larg.l
;         48 trace_o.l  52 trace_mc.l  56 ntrace.w (sortie)  58 nsortie.w (sortie)
;         60 sorties.l (numéros, mots)  64 n_effacer.w  66 (libre)  68 pas[4].l

        machine 68020
        section code,code

        xdef    _fa__stars
_fa__stars:
        movem.l d2-d7/a2-a6,-(sp)       ; argument à 4+44 = 48
        move.l  48(sp),a5
        move.l  4(a5),d4                ; rb, 2 rb, 3 rb : les plans 1 à 3
        move.l  8(a5),d5
        move.l  12(a5),d6
; ---- effacer ce que ce tampon montrait
        move.l  48(a5),a0
        move.l  52(a5),a1
        move.w  64(a5),d7
        subq.w  #1,d7
        bmi.s   .dessin
.eff:   move.l  (a0)+,a2
        move.w  (a1)+,d0
        move.w  d0,d1
        lsr.w   #8,d1
        not.b   d1
        lsr.b   #1,d0
        bcc.s   .e1
        and.b   d1,(a2)
.e1:    lsr.b   #1,d0
        bcc.s   .e2
        and.b   d1,(a2,d4.l)
.e2:    lsr.b   #1,d0
        bcc.s   .e3
        and.b   d1,(a2,d5.l)
.e3:    lsr.b   #1,d0
        bcc.s   .e4
        and.b   d1,(a2,d6.l)
.e4:    dbf     d7,.eff
; ---- avancer et dessiner
.dessin:
        move.l  48(a5),a0               ; traces (réécrites)
        move.l  52(a5),a1
        move.l  16(a5),a2               ; ex
        move.l  20(a5),a3               ; eoff
        move.l  24(a5),a4               ; eattr
        clr.w   58(a5)
        move.w  28(a5),d7
        subq.w  #1,d7
        bmi     .fin
.etoile:
        move.l  (a2),d0                 ; x en 1/256
        moveq   #0,d1
        move.b  (a4)+,d1                ; couche x 16 + couleur
        move.w  d1,d2
        lsr.w   #4,d2
        sub.l   68(a5,d2.w*4),d0        ; - le pas de la couche
        bcc.s   .dedans
        add.l   44(a5),d0               ; sortie à gauche : revient à droite
        move.l  a2,d2
        sub.l   16(a5),d2
        lsr.l   #2,d2                   ; son numéro
        move.l  60(a5),a6
        move.w  58(a5),d3
        move.w  d2,(a6,d3.w*2)
        addq.w  #1,58(a5)
.dedans:
        move.l  d0,(a2)+
        move.l  (a3)+,d2                ; décalage de la ligne
        and.w   #15,d1                  ; la couleur
        beq.s   .suite
        cmp.l   36(a5),d2               ; bande réservée (message) ?
        blo.s   .dessine
        cmp.l   40(a5),d2
        bls.s   .suite
.dessine:
        lsr.l   #8,d0
        add.w   30(a5),d0               ; x en pixels dans le bitmap (depuis base)
        move.l  (a5),a6
        add.l   d2,a6
        moveq   #0,d3
        move.w  d0,d3
        lsr.w   #3,d3
        add.l   d3,a6                   ; a6 = l'octet (plan 0)
        and.w   #7,d0
        move.w  #$80,d3
        lsr.w   d0,d3                   ; d3 = le bit
        move.b  d1,d0
        lsr.b   #1,d0
        bcc.s   .p1
        or.b    d3,(a6)
.p1:    lsr.b   #1,d0
        bcc.s   .p2
        or.b    d3,(a6,d4.l)
.p2:    lsr.b   #1,d0
        bcc.s   .p3
        or.b    d3,(a6,d5.l)
.p3:    lsr.b   #1,d0
        bcc.s   .p4
        or.b    d3,(a6,d6.l)
.p4:    move.l  a6,(a0)+
        lsl.w   #8,d3
        or.w    d1,d3
        move.w  d3,(a1)+
.suite: dbf     d7,.etoile
.fin:   move.l  a0,d0
        sub.l   48(a5),d0
        lsr.l   #2,d0
        move.w  d0,56(a5)
        movem.l (sp)+,d2-d7/a2-a6
        rts
