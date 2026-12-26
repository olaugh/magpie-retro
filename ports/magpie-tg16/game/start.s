; bank 0 of the game: src/bank0.s (calls between banks, the engine's), src/hw.s (drawing, pad), and here the start and the blank's interrupt: frames, pad, the glow of the message, the running clock.
; In front of it build.py puts the numbers of the banks and the table of far calls
        .include "bank0.s"
        .section .fix,"ax",@progbits
        .globl reset, v_word, v_peek, pad_taps, taps, busy, pulse, ckon, ckfr, ckd, ckdirty, ckcol
reset:  sei
        csh
        cld
        lda #0xFF
        tam #1
        lda #0xF8
        tam #2
        ldx #0xFF
        txs
        lda #7                  ; no interrupts yet
        Psta 0x1402
        lda #5
        Psta 0x0000
        lda #0
        Psta 0x0002
        Psta 0x0003
        lda #0                  ; the variables: RAM from $2000
        sta 0x2000
        .byte 0x73                      ; tii 0x2000, 0x2001, 0x1F00
        .word 0x2000, 0x2001, 0x1FFF
        ldx #0xFF
        txs
        lda #BANK_MAIN
        jsr setg
        lda #BANK_CONST
        tam #0x40
        lda #0xA5               ; how deep the stacks go: the robot looks
        clx
1:      sta 0x2200,x
        inx
        bne 1b
        ldx #0x9A               ; below it stands a table of the search
2:      sta 0x2100,x
        inx
        cpx #0xF0
        bne 2b
        lda #0
        sta __rc0
        lda #0x23
        sta __rc1               ; C's stack: $22FF down
        lda #127
        Psta 0x0C00
        lda #1
        Psta 0x0C01
        lda #1                  ; interrupts: not IRQ2
        Psta 0x1402
        Psta 0x1403
        Plda 0x0000
        cli
        jsr app
1:      bra 1b
virq:   pha
        phx
        phy
        Plda 0x0000       ; the VDC's own number of a register is not changed by this
        inc mos8(frames)
        bne 1f
        inc mos8(frames+1)
1:      lda __rc2
        pha
        lda __rc3
        pha
        jsr pad_now
        tay                     ; what has just gone down is kept until it is asked for
        eor mos8(held)
        sty mos8(held)
        and mos8(held)
        ora taps
        sta taps
        lda busy                ; the glow: color 14 of palette 2, a step every 8 frames
        beq 1f
        lda mos8(frames)
        lsr a
        lsr a
1:      and #6
        tax
        lda #0x2E
        Psta 0x0402
        lda #0
        Psta 0x0403
        lda pulse,x
        Psta 0x0404
        lda pulse+1,x
        Psta 0x0405
        lda ckon                ; the clock: a second down?
        beq 2f
        dec ckfr
        bne 2f
        lda #60
        sta ckfr
        jsr second
2:      lda ckdirty
        beq 3f
        jsr light
3:      pla
        sta __rc3
        pla
        sta __rc2
        lda taps                ; a search stops for what has been pressed since the last question, not for what is held
        jsr e_tick
        ply
        plx
        pla
        rti
; ckd: tens of minutes (10: none), minutes, tens of seconds, seconds. At 0:00 it stands
second: ldx #3
1:      lda ckd,x
        beq 2f
        cmp #10
        bne 3f
2:      dex
        bpl 1b
        rts
3:      dec ckd,x
        lda from,x
        tsb ckdirty
4:      inx                     ; those after it begin again
        cpx #4
        beq 5f
        lda most,x
        sta ckd,x
        bra 4b
5:      lda ckd                 ; 09:59 is written 9:59
        bne 6f
        lda #10
        sta ckd
6:      rts
from:   .byte 15, 14, 12, 8
most:   .byte 2, 9, 5, 9
bitx:   .byte 1, 2, 4, 8
; the figures that are other than they were: two palettes each, all in one blank (some 1,000 clocks a figure of its 17,000)
light:  ldx #3
1:      lda ckdirty
        and bitx,x
        bne 2f
        dex
        bpl 1b
        stz ckdirty
        rts
2:      trb ckdirty
        txa                     ; palettes 3 + 2 x, from color 1
        asl a
        clc
        adc #3
        asl a
        asl a
        asl a
        asl a
        inc a
        sta ckpal
        lda ckd,x
        asl a
        asl a
        tay
        jsr half                ; the upper cell, and the lower one
        lda ckpal
        clc
        adc #16
        sta ckpal
        jsr half
        bra light
half:   lda ckpal
        Psta 0x0402
        lda #0
        Psta 0x0403
        lda cklit,y
        sta __rc2
        iny
        lda cklit,y
        sta __rc3
        iny
        ldx #12
1:      lsr __rc3
        ror __rc2
        bcs 2f
        lda ckcol+2             ; not lit: the ground
        Psta 0x0404
        lda ckcol+3
        bra 4f
2:      lda ckd                 ; under a minute: red
        cmp #10
        bne 3f
        lda ckd+1
        bne 3f
        lda ckcol+4
        Psta 0x0404
        lda ckcol+5
        bra 4f
3:      lda ckcol
        Psta 0x0404
        lda ckcol+1
4:      Psta 0x0405
        dex
        bne 1b
        rts
v_word: sei
        Pstz 0x0000
        Psta 0x0002
        Pstx 0x0003
        lda #2
        Psta 0x0000
        lda __rc2
        Psta 0x0002
        lda __rc3
        Psta 0x0003
        cli
        rts
v_peek: sei
        ldy #1
        .byte 0x8C                      ; sty $0000: the ports are never written by name (bank0.s)
        .word 0
        Psta 0x0002
        Pstx 0x0003
        lda #2
        Psta 0x0000
        Plda 0x0002
        pha
        Plda 0x0003
        tax
        pla
        cli
        rts
pad_taps: sei
        lda taps
        stz taps
        cli
        rts
        .section .rodata.fix,"a",@progbits
        .include "ckfont.inc"
        .section .vec,"a",@progbits
        .word irq, virq, tirq, irq, reset
        .section .bss.taps,"aw",@nobits
taps:   .fill 1
busy:   .fill 1
pulse:  .fill 8
ckon:   .fill 1
ckfr:   .fill 1
ckd:    .fill 4
ckdirty: .fill 1
ckcol:  .fill 6
ckpal:  .fill 1
        .include "hw.s"
        .include "bram.s"
