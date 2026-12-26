; hw.s (llvm-mos assembler): the picture. Every point of the screen has its own place in the video RAM (a cell of 8 x 8 for each of 40 x 28 or 32 x 28), 4 planes. Drawing reads, changes and writes back; nothing of it is kept in RAM.
; Not while a search runs: the search has the VDC's pointers and this zero page
        .set DX, 0x50           ; 2: g_ax ..: what C hands over
        .set DY, 0x52
        .set DW, 0x53           ; 2
        .set DH, 0x55
        .set DC, 0x56
        .set DP, 0x57           ; 2: rows
        .set pc, 0x59           ; 4: planes of the color, 0 or $FF
        .set ad, 0x5D           ; 2: where in the video RAM
        .set mk, 0x5F
        .set m1, 0x60
        .set sh, 0x61
        .set cn, 0x62
        .set la, 0x63           ; 2: the line's first word
        .set ml, 0x65
        .set mr, 0x66
        .set nc, 0x67           ; cells across
        .set lo, 0x68
        .set hi, 0x69
        .globl g_fillr, g_bitsr, vdc_reg, vce_set, vce_col, pad_read, pad_now, rowlo, rowhi
        .section .hw,"ax",@progbits
; A register, rc2/rc3 not used: X value low, rc2 value high
vdc_reg: Psta 0x0000
        Pstx 0x0002
        lda __rc2
        Psta 0x0003
        rts
vce_set: Psta 0x0400
        rts
; vce_col(u16 number, u16 grb)
vce_col: sei                    ; the interrupt writes colors too
        Psta 0x0402
        Pstx 0x0403
        lda __rc2
        Psta 0x0404
        lda __rc3
        Psta 0x0405
        cli
        rts
planes: lda mos8(DC)
        ldx #0
1:      lsr a
        tay
        lda #0
        bcc 2f
        dec a
2:      sta mos8(pc),x
        tya
        inx
        cpx #4
        bne 1b
        rts
; the line DY: la = its first word, with DX's cell
line:   lda mos8(DY)
        lsr a
        lsr a
        lsr a
        tay
        lda mos8(DX)
        and #0xF8
        asl a
        sta mos8(la)
        lda mos8(DX+1)
        rol a
        sta mos8(la+1)
        lda mos8(DY)
        and #7
        clc
        adc rowlo,y
        adc mos8(la)
        sta mos8(la)
        lda rowhi,y
        adc mos8(la+1)
        sta mos8(la+1)
        rts
        .macro POINT reg
        lda #\reg
        Psta 0x0000
        lda mos8(ad)
        Psta 0x0002
        lda mos8(ad+1)
        Psta 0x0003
        .endm
        .macro WORD p
        POINT 1                 ; to read
        lda #2
        Psta 0x0000
        Plda 0x0002
        sta mos8(lo)
        Plda 0x0003
        sta mos8(hi)
        POINT 0
        lda #2
        Psta 0x0000
        lda mos8(lo)
        eor mos8(pc+\p)
        and mos8(mk)
        eor mos8(lo)
        Psta 0x0002
        lda mos8(hi)
        eor mos8(pc+\p+1)
        and mos8(mk)
        eor mos8(hi)
        Psta 0x0003
        .endm
; mask mk of a cell's line at ad. Keeps X, Y
plot:   lda mos8(mk)
        cmp #0xFF
        bne 1f
        jmp full
1:      WORD 0
        smb3 mos8(ad)           ; the other two planes are 8 words on
        WORD 2
        rmb3 mos8(ad)
        rts
full:   POINT 0
        lda #2
        Psta 0x0000
        lda mos8(pc)
        Psta 0x0002
        lda mos8(pc+1)
        Psta 0x0003
        smb3 mos8(ad)
        POINT 0
        lda #2
        Psta 0x0000
        lda mos8(pc+2)
        Psta 0x0002
        lda mos8(pc+3)
        Psta 0x0003
        rmb3 mos8(ad)
        rts
next:   clc
        lda mos8(ad)
        adc #16
        sta mos8(ad)
        bcc 1f
        inc mos8(ad+1)
1:      rts
; DH rows of 8 at DP, color DC, at DX, DY
g_bitsr: jsr planes
        jsr line
        lda mos8(DX)
        and #7
        sta mos8(sh)
        stz mos8(cn)
1:      ldy mos8(cn)
        lda (DP+0x2000),y
        beq 5f
        stz mos8(m1)
        ldx mos8(sh)
        beq 3f
2:      lsr a
        ror mos8(m1)
        dex
        bne 2b
3:      sta mos8(mk)
        ldx mos8(la)
        stx mos8(ad)
        ldx mos8(la+1)
        stx mos8(ad+1)
        tax
        beq 4f
        jsr plot
4:      lda mos8(m1)
        beq 5f
        sta mos8(mk)
        jsr next
        jsr plot
5:      inc mos8(DY)
        jsr down
        inc mos8(cn)
        dec mos8(DH)
        bne 1b
        rts
; la: a line down
down:   lda mos8(DY)
        and #7
        beq 1f
        inc mos8(la)
        rts
1:      jmp line
; DW x DH of color DC at DX, DY
g_fillr: jsr planes
        jsr line
        lda mos8(DX)
        and #7
        tax
        lda lmask,x
        sta mos8(ml)
        clc                     ; the last point's place in its cell, and how many cells on that is
        txa
        adc mos8(DW)
        sta mos8(nc)
        lda mos8(DW+1)
        adc #0
        sta mos8(hi)
        lda mos8(nc)
        bne 1f
        dec mos8(hi)
1:      dec a
        pha
        and #7
        tax
        lda rmask,x
        sta mos8(mr)
        pla
        lsr mos8(hi)
        ror a
        lsr a
        lsr a
        sta mos8(nc)
2:      lda mos8(la)
        sta mos8(ad)
        lda mos8(la+1)
        sta mos8(ad+1)
        lda mos8(ml)
        ldx mos8(nc)
        bne 3f
        and mos8(mr)
3:      sta mos8(mk)
        jsr plot
        ldx mos8(nc)
        beq 5f
4:      jsr next
        lda #0xFF
        dex
        bne 6f
        lda mos8(mr)
6:      sta mos8(mk)
        jsr plot
        cpx #0
        bne 4b
5:      inc mos8(DY)
        jsr down
        dec mos8(DH)
        bne 2b
        rts
; the pad, twice: one with six buttons answers every other time with all four directions at once and its other buttons, and that answer is left alone. A: 1 I, 2 II, 4 SELECT, 8 RUN, 16 up, 32 right, 64 down, 128 left
pad_now: jsr pad1
        sta __rc2
        phx
        jsr pad1
        plx
        cpx #0                  ; the first was good
        bne 1f
        sta __rc2
1:      lda __rc2
        rts
pad_read: jmp pad_now
; X: 0 if all four directions were down
pad1:   lda #1                  ; the directions
        Psta 0x1000
        lda #3
        Psta 0x1000
        lda #1
        Psta 0x1000
        pha
        pla
        nop
        nop
        Plda 0x1000
        and #0x0F
        tax                     ; low when pressed
        asl a
        asl a
        asl a
        asl a
        sta __rc3
        lda #0                  ; the buttons
        Psta 0x1000
        pha
        pla
        nop
        nop
        Plda 0x1000
        and #0x0F
        ora __rc3
        eor #0xFF
        rts
lmask:  .byte 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 7, 3, 1
rmask:  .byte 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF
        .section .bss.rows,"aw",@nobits
rowlo:  .fill 28
rowhi:  .fill 28
