; ---------------------------------------------------------------- the bounds of the words that start at first
; full = 1: every end's bound in EL, EH, best from there on; lim; and what statics() has. Carry if there is any. 0: the best alone in i4, i5
.macro  ENDS all
        .local el, notile, cross, free, val, next, skip, done, none, back, b1, b2, b3, fr2, nw, w2
        ldx first
        lda #0
        sta nn
        sta i2                          ; open squares
        sta n2
        sta n3
        sta main
        sta any
        sta sbl
        sta sbl+1
        sta limp
.if all
        sta lim
        sta bp
        sta spl
        sta spl+1
.else
        sta i4
        lda #$83
        sta i5
.endif
        lda #MULP                       ; the page of the products by 8, by 16 ..
        sta w8
el:     lda SQM,x
        beq notile
        lda nn
        cmp nrack
        beq done
        inc nn
        ldy BO,x
        cpy #3
        bcc nw
        bne w2
        ldy w8
        lda MDBL-MULP,y
        sta w8
        ldy BO,x
        bra nw
w2:     ldy w8
        lda MTRP-MULP,y
        sta w8
        ldy BO,x
nw:     lda TL,x
        beq free
cross:  inc any
        lda main
        clc
        adc PT,x
        sta main
        lda sbl
        clc
        adc B8L,x
        sta sbl
        lda sbl+1
        adc B8H,x
        sta sbl+1
.if all
        lda BW8,y
        sta mt+1
        inc a
        sta mth+1
        ldy PT,x
        lda (mt),y
        clc
        adc spl
        sta spl
        lda (mth),y
        adc spl+1
        sta spl+1
.endif
        jmp val
notile: lda TL,x
        bmi done                        ; crossed, and nothing fits
        lda PT,x
        clc
.if all
        tay
        adc bp
        sta bp
        tya
        clc
.endif
        adc main
        sta main
        inc any
        jmp val
done:   jmp none
free:   lda main
        cpy #1
        bcc fr2
        cpy #3
        bcs fr2
        cpy #2
        ldy n2
        inc n2
        bcs :+
        adc DESC,y
        jmp fr2
:       clc
        adc DESC,y
        ldy n3
        inc n3
        clc
        adc DESC,y
fr2:    ldy i2
        inc i2
        clc
        adc DESC,y
        sta main
        cpx cen
        bne val
        inc any
val:
.if all
        lda w8
        sta W8S,x
.endif
        lda any
        beq skip
        lda nn
        beq skip
        lda TL+1,x
        and #$1F
        bne skip
.if all
        lda w8                          ; what is there whatever is laid
        sta mw+1
        inc a
        sta mwh+1
        ldy bp
        lda (mwh),y
        sta e
        lda (mw),y
        clc
        adc sbl
        sta G8L,x
        tay
        lda e
        adc sbl+1
        sta G8H,x
        tya
        sec
        sbc spl
        sta CEL,x
        lda G8H,x
        sbc spl+1
        sta CEH,x
.endif
.if !all
        lda w8
        sta mw+1
        inc a
        sta mwh+1
.endif
        ldy main
        lda (mw),y
        clc
        adc sbl
        sta e
        lda (mwh),y
        ldy nn
        adc sbl+1
        sta e+1
        lda e
        clc
        adc KVL,y
.if all
        sta EL,x
        lda e+1
        adc KVH,y
        sta EH,x
        inx
        stx limp
        dex
        stx lim
        jmp next
.else
        sta e
        lda e+1
        adc KVH,y
        sta e+1
        lda i4
        cmp e
        lda i5
        sbc e+1
        bvc :+
        eor #$80
:       bpl next
        lda e
        sta i4
        lda e+1
        sta i5
        jmp next
.endif
skip:
.if all
        lda #0
        sta EL,x
        lda #$83
        sta EH,x
.endif
next:   inx
        cpx #15
        bcs none
        jmp el
none:
.if all
        ldx limp
        bne :+
        clc
        rts
:       dex                             ; the best from here on
back:   cpx first
        beq b3
        lda EL-1,x
        cmp EL,x
        lda EH-1,x
        sbc EH,x
        bvc b1
        eor #$80
b1:     bpl b2
        lda EL,x
        sta EL-1,x
        lda EH,x
        sta EH-1,x
b2:     dex
        bpl back
b3:     sec
.endif
        rts
.endmacro
