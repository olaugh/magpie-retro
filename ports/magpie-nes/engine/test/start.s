; bank 127 of the engine's own ROM: start, interrupt, calls between the two groups of C. No picture. SCREEN's hw.s does this in the cartridge
        .include "bank127.s"
        .set frames, 0x95
        .set held, 0x97
        .set fa, 0x92
        .set fv, 0x93
        .section .fix,"ax",@progbits
        .globl t_init, reset, nmi, v_ticks, farcall, t_go
; the harness starts here with the number of a function of test/play.c in A
t_go:   pha
        jsr setup
        pla
        ldx #0
        jsr t_run
        .byte 2
t_init: jsr zero
        .byte 2
; the variables at the start
zero:   jsr setup
        ldx #0
        stx __rc2
        lda #0x60
        sta __rc3
        ldy #0
        tya
1:      sta (__rc2),y
        iny
        bne 1b
        inc __rc3
        ldx __rc3
        cpx #0x80
        bne 1b
        ldx #0
2:      lda 0xDF00,x
        sta 0x6800,x
        inx
        bne 2b
        rts
reset:  jsr zero
        jsr main
1:      jmp 1b
setup:  lda #0
        sta ramb
        sta 0x5113
        lda #0x80 + BANK_G0
        sta curg
        sta 0x5114
        lda #0x81 + BANK_G0
        sta 0x5115
        lda #0x80 + BANK_CONST
        sta 0x5116
        lda #2
        sta 0x5102
        lda #1
        sta 0x5103
        lda #3
        sta 0x5100
        lda #0
        sta __rc0
        lda #3
        sta __rc1               ; C's stack: page 2, down
        lda 0x2002
        lda #0x80               ; the frames count
        sta 0x2000
        sei
        rts
nmi:    pha
        txa
        pha
        tya
        pha
        inc frames
        bne 1f
        inc frames+1
1:      lda held
        jsr e_tick
        pla
        tay
        pla
        tax
        pla
irq:    rti
v_ticks: ldx frames+1
        lda frames
        cpx frames+1
        bne v_ticks
        rts
farcall: sta fa
        lda curg
        pha
        lda fargrp,y
        sta curg
        sta 0x5114
        clc
        adc #1
        sta 0x5115
        lda faradr,y
        sta fv
        lda faradr+1,y
        sta fv+1
        lda fa
        jsr 2f
        sta fa
        pla
        sta curg
        sta 0x5114
        clc
        adc #1
        sta 0x5115
        lda fa
        rts
2:      jmp (fv)
        .section .vec,"a",@progbits
        .word nmi, reset, irq
