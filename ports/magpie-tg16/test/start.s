; bank 0 of the engine's own ROM: no picture but a plain one, no program but test/play.c
        .include "bank0.s"
        .section .fix,"ax",@progbits
        .globl t_init, reset, t_go
        .if !SHOW
; the harness starts here with the number of a function of test/play.c in A
t_go:   pha
        jsr setup
        pla
        ldx #0
        jsr t_run
        .byte 0xDB
t_init: jsr zero
        .byte 0xDB
        .endif
; the variables at the start: RAM from $2200
zero:   jsr setup
        lda #0
        sta 0x2200
        .byte 0x73                      ; tii 0x2200, 0x2201, 0x1DFF
        .word 0x2200, 0x2201, 0x1DFF
        lda #BANK_CONST
        tam #0x40
        .byte 0x73                      ; tii 0xDF00, 0x2FB0, 64
        .word 0xDF00, 0x2FB0, 64
        rts
reset:  sei
        csh
        cld
        lda #0xFF
        tam #1
        lda #0xF8
        tam #2
        ldx #0xFF
        txs
        jsr zero
        .if !SHOW
        jsr video
        .endif
        lda #127
        Psta 0x0C00
        lda #1
        Psta 0x0C01
        lda #1                  ; interrupts: not IRQ2
        Psta 0x1402
        Psta 0x1403
        cli
        jsr main
1:      bra 1b
setup:  lda #0xFF
        tam #1
        lda #0xF8
        tam #2
        lda #BANK_G0
        jsr setg
        lda #BANK_CONST
        tam #0x40
        lda #0
        sta __rc0
        lda #0x23
        sta __rc1               ; C's stack: $22FF down
        rts
; a picture of 256 or 320 by 224 of tile 0, so that the VDC takes its share of the video RAM; blank interrupt on
video:  lda #VMODE
        Psta 0x0400
        clx
1:      lda vreg,x
        bmi 2f
        Psta 0x0000
        inx
        lda vreg,x
        Psta 0x0002
        inx
        lda vreg,x
        Psta 0x0003
        inx
        bra 1b
2:      rts
virq:   pha
        phx
        phy
        Plda 0x0000       ; the VDC's own number of a register is not changed by this
        inc mos8(frames)
        bne 1f
        inc mos8(frames+1)
1:
        .if SHOW
        lda __rc2
        pha
        lda __rc3
        pha
        jsr pad_now
        tay                     ; what has just gone down is kept until it is asked for: a short press during a sample would be lost
        eor mos8(held)
        sty mos8(held)
        and mos8(held)
        ora taps
        sta taps
        pla
        sta __rc3
        pla
        sta __rc2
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
        .endif
        lda mos8(held)
        jsr e_tick
        ply
        plx
        pla
        rti
        .section .rodata.fix,"a",@progbits
vreg:   .byte 5, 0x88+VSPR, 0, 6,0,0, 7,0,0, 8,0,0, 9, 0x10, 0
        .if VMODE
        .byte 0x0A, 0x02, 0x04, 0x0B, 0x27, 0x05
        .else
        .byte 0x0A, 0x02, 0x02, 0x0B, 0x1F, 0x04
        .endif
        .byte 0x0C, 0x02, 0x0F, 0x0D, 0xDF, 0, 0x0E, 0x03, 0, 0x0F, 0, 0, 0xFF
        .section .vec,"a",@progbits
        .word irq, virq, tirq, irq, reset
        .section .fix,"ax",@progbits
        .globl v_word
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
        .globl v_peek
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
        .if SHOW
        .globl pad_taps
pad_taps: sei
        lda taps
        stz taps
        cli
        rts
        .section .bss.taps,"aw",@nobits
taps:   .fill 1
        .globl busy, pulse
busy:   .fill 1
pulse:  .fill 8
        .endif
