; ---------------------------------------------------------------- the line kept in bank 5, from square first on
.macro  ROWS d
        .repeat 15, I
        lda rTL+256*d+I,x
        sta TL+I
        lda rSQM+256*d+I,x
        sta SQM+I
        lda rPT+256*d+I,x
        sta PT+I
        lda rB8L+256*d+I,x
        sta B8L+I
        lda rB8H+256*d+I,x
        sta B8H+I
        lda rBW+256*d+I,x
        sta BW+I
        lda BONUS+I,x
        sta BO+I
        lda LMROW+I,x
        sta LM+I
        .endrepeat
.endmacro
loadrow: ldy first
        sty ldf
        ldx line
        lda D
        bne :+
        lda LR0H,y
        pha
        lda LR0L,y
        pha
        rts
:       lda LR1H,y
        pha
        lda LR1L,y
        pha
        rts
lrow0:  ROWS 0
        jmp lrow2
lrow1:  ROWS 1
lrow2:  lda blk
        beq lrow4
; the letters that fit, for the blank
        lda line
        sta q2
        sta q3
        sta q4
        sta q5
        lda D
        clc
        adc #>crs_
        sta q2+1
        adc #2
        sta q3+1
        adc #2
        sta q4+1
        adc #2
        sta q5+1
        ldy first
:       lda BW,y
        beq :+
        lda (q2),y
        sta SETS,y
        lda (q3),y
        sta SETS+16,y
        lda (q4),y
        sta SETS+32,y
        lda (q5),y
        sta SETS+48,y
:       iny
        cpy #15
        bcc :--
        lda #0
        sta q2
        sta q3
        sta q4
        sta q5
lrow4:  rts
LR0L:   .repeat 15, I
        .byte <(lrow0+48*I-1)
        .endrepeat
LR0H:   .repeat 15, I
        .byte >(lrow0+48*I-1)
        .endrepeat
LR1L:   .repeat 15, I
        .byte <(lrow1+48*I-1)
        .endrepeat
LR1H:   .repeat 15, I
        .byte >(lrow1+48*I-1)
        .endrepeat
        .include "ends.s"
endsf:  ENDS 1
; ---------------------------------------------------------------- the search, once set.s has made all ready
; the best bounds first
run:    lda #255
        sta curln
        sta i7                          ; the list
rn1:    RAMB 5
        ldy i7
        ldx sthead,y
        cpx #255
        beq rn3
rn2:    lda stopped
        bne srend
        stx sx
        lda thresh
        cmp stbl,x
        lda thresh+1
        sbc stbh,x
        bvc :+
        eor #$80
:       bpl :+
        lda i7
        pha
        jsr start
        pla
        sta i7
        RAMB 5
:       ldx sx
        lda stnext,x
        tax
        cpx #255
        bne rn2
rn3:    lda i7
        beq srend
        ldy #0                          ; list * 16 <= thresh: enough
        sty t
        asl
        rol t
        asl
        rol t
        asl
        rol t
        asl
        rol t
        sta e
        lda thresh
        cmp e
        lda thresh+1
        sbc t
        bvc :+
        eor #$80
:       bpl srend
        dec i7
        jmp rn1
srend:  RAMB 0
        lda #0
        sta left
        sta left+1
        lda thresh
        sta thresh_
        lda thresh+1
        sta thresh_+1
        lda ntop
        sta ntop_
        lda stopped
        beq :++
        cmp #2
        bcc :+
        sta simcut_
:       inc short_
:
        .include "zp.s"
; ---------------------------------------------------------------- tables
        .align 256
BK:     .repeat 256, I
        .byte I >> 5
        .endrepeat
PG:     .repeat 256, I
        .byte (I & 31) | $80
        .endrepeat
X8L:    .repeat 256, I
        .byte <(I*8)
        .endrepeat
X8H:    .repeat 256, I
        .byte >(I*8)
        .endrepeat
BONUS:
        .byte 4,0,0,1,0,0,0,4,0,0,0,1,0,0,4,0
        .byte 0,3,0,0,0,2,0,0,0,2,0,0,0,3,0,0
        .byte 0,0,3,0,0,0,1,0,1,0,0,0,3,0,0,0
        .byte 1,0,0,3,0,0,0,1,0,0,0,3,0,0,1,0
        .byte 0,0,0,0,3,0,0,0,0,0,3,0,0,0,0,0
        .byte 0,2,0,0,0,2,0,0,0,2,0,0,0,2,0,0
        .byte 0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0
        .byte 4,0,0,1,0,0,0,3,0,0,0,1,0,0,4,0
        .byte 0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0
        .byte 0,2,0,0,0,2,0,0,0,2,0,0,0,2,0,0
        .byte 0,0,0,0,3,0,0,0,0,0,3,0,0,0,0,0
        .byte 1,0,0,3,0,0,0,1,0,0,0,3,0,0,1,0
        .byte 0,0,3,0,0,0,1,0,1,0,0,0,3,0,0,0
        .byte 0,3,0,0,0,2,0,0,0,2,0,0,0,3,0,0
        .byte 4,0,0,1,0,0,0,4,0,0,0,1,0,0,4,0
        .byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
LMROW:
        .byte 0,0,0,32,0,0,0,0,0,0,0,32,0,0,0,0
        .byte 0,0,0,0,0,64,0,0,0,64,0,0,0,0,0,0
        .byte 0,0,0,0,0,0,32,0,32,0,0,0,0,0,0,0
        .byte 32,0,0,0,0,0,0,32,0,0,0,0,0,0,32,0
        .byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        .byte 0,64,0,0,0,64,0,0,0,64,0,0,0,64,0,0
        .byte 0,0,32,0,0,0,32,0,32,0,0,0,32,0,0,0
        .byte 0,0,0,32,0,0,0,0,0,0,0,32,0,0,0,0
        .byte 0,0,32,0,0,0,32,0,32,0,0,0,32,0,0,0
        .byte 0,64,0,0,0,64,0,0,0,64,0,0,0,64,0,0
        .byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        .byte 32,0,0,0,0,0,0,32,0,0,0,0,0,0,32,0
        .byte 0,0,0,0,0,0,32,0,32,0,0,0,0,0,0,0
        .byte 0,0,0,0,0,64,0,0,0,64,0,0,0,0,0,0
        .byte 0,0,0,32,0,0,0,0,0,0,0,32,0,0,0,0
        .byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
K0:     .repeat 8
        .byte 0, 2, 0, 0, 0, 1, 0, 0, 0, 4, 0, 0, $80, 0, $10, 8, 0, 0, $20, 0, $40, 0, 0, 0, 0, 0, 0, 0,0,0,0,0
        .endrepeat
K1:     .repeat 8
        .byte 0, 0, $80, $80, 4, 0, $40, 8, $10, 0, 8, $20, 0, $20, 0, 0, $40, 8, 0, 1, 0, 2, $20, $40, $10, $80, $10, 0,0,0,0,0
        .endrepeat
CNT:    .repeat 128, I
        .byte (I&1)+(I>>1&1)+(I>>2&1)+(I>>3&1)+(I>>4&1)+(I>>5&1)+(I>>6&1)
        .endrepeat
LOW:    .repeat 128, I
        .byte I & (128-I)
        .endrepeat
BITS:   .byte 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128
BYTE:   .byte 0,0,0,0,0,0,0,0, 16,16,16,16,16,16,16,16, 32,32,32,32,32,32,32,32, 48,48,48,48,48,48,48,48
VOWEL:  .byte 0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0
BW8:    .byte 8,8,8,16,24
NEXTR:  .repeat 24, I
        .byte $80 | (((I >> 3) + 1) .mod REGS) * 8
        .endrepeat
        .include "switch.s"
        .segment "SW1"
        SWITCH torun, tostart
