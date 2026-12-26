; ---------------------------------------------------------------- the list of plays
place:  lda wanted
        cmp #1
        bne pmany
        RAMB 0
        ldx #23
:       lda Q,x
        sta top_,x
        dex
        bpl :-
        lda #1
        sta ntop
        lda Q
        sta thresh
        lda Q+1
        sta thresh+1
prest:  lda i6                          ; the bank that from uses
        RAMBA
        rts
pmany:  RAMB 0
        lda ntop
        cmp wanted
        bcs :+
        inc ntop
:       ldx ntop
        dex
        stx i1
; up from the last: those worth less go down one
pm1:    ldx i1
        lda T24L,x
        sta q0
        lda T24H,x
        sta q0+1
        cpx #0
        beq pm3
        lda q0
        sec
        sbc #24
        sta q1
        lda q0+1
        sbc #0
        sta q1+1
        ldy #0
        lda (q1),y
        cmp Q
        iny
        lda (q1),y
        sbc Q+1
        bvc *+4
        eor #$80
        bpl pm3                         ; at least as good: here
        ldy #23
:       lda (q1),y
        sta (q0),y
        dey
        bpl :-
        dec i1
        jmp pm1
pm3:    ldy #23
:       lda Q,y
        sta (q0),y
        dey
        bpl :-
        ldx ntop
        cpx wanted
        bne prest
        dex
        lda T24L,x
        sta q0
        lda T24H,x
        sta q0+1
        ldy #0
        lda (q0),y
        sta thresh
        iny
        lda (q0),y
        sta thresh+1
        jmp prest
T24L:   .repeat 16, I
        .byte <(top_+24*I)
        .endrepeat
T24H:   .repeat 16, I
        .byte >(top_+24*I)
        .endrepeat
