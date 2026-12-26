; shows scr.bin: MMC5, CHR RAM, extended attributes. 32 KB program
        .setcpu "6502"
        .segment "HDR"
        .byte "NES",$1A, 2, 0, $52, $08, 0, 0, $A0, $09, 0,0,0,0     ; NES 2.0, mapper 5, battery; 128 KB save RAM, 32 KB CHR RAM
        .segment "D0"
        .incbin "scr.bin"
        .segment "D1"
att:    .incbin "att.bin"
        .segment "CODE"
rst:    sei
        cld
        ldx #$FF
        txs
        inx
        stx $2000
        stx $2001
        lda #$40
        sta $4017
:       bit $2002
        bpl :-
:       bit $2002
        bpl :-
        lda #3
        sta $5100               ; 8 KB program banks
        lda #0
        sta $5101               ; CHR 8 KB at once
        lda #$80
        sta $5114
        lda #$81
        sta $5115
        lda #$82
        sta $5116
        lda #0
        sta $5130
        sta $5105               ; one nametable
; the picture: 16 KB and the sprites', 8 KB at a time
        lda #0
        ldx #0
        jsr up
        lda #$20
        ldx #1
        jsr up
        lda #1                  ; the last 4 KB: sprites, page 4 of 4 KB
        sta $5101
        lda #4
        sta $5123
        lda #$C0
        sta 1
        lda #0
        sta 0
        sta $2006
        sta $2006
        ldx #16
        jsr cpyp
; nametable: 0..255 again and again, the rest is in the attributes
        lda #$20
        sta $2006
        lda #0
        sta $2006
        tay
        ldx #4
:       sty $2007
        iny
        bne :-
        dex
        bne :-
        lda #2                  ; extended RAM as memory, filled with the screen off
        sta $5104
        ldx #0
:       lda att,x
        sta $5C00,x
        lda att+256,x
        sta $5D00,x
        lda att+512,x
        sta $5E00,x
        lda att+768,x
        sta $5F00,x
        inx
        bne :-
        lda #1
        sta $5104
        lda #$3F
        sta $2006
        lda #0
        sta $2006
        tax
:       lda att+1024,x
        sta $2007
        inx
        cpx #32
        bne :-
        ldx #0
:       lda att+1024+32,x
        sta $200,x
        inx
        bne :-
        lda #0
        sta $2006
        sta $2006
:       bit $2002
        bpl :-
        lda #0
        sta $2005
        sta $2005
        sta $2003
        lda #2
        sta $4014
        lda #$10                ; background from the upper half (unused by the extended mode), sprites from the lower
        sta $2000
        lda #$1E
        sta $2001
stop:   jmp stop
; a: offset page / $20, x: CHR bank of 8 KB
up:     clc
        adc #$80
        sta 1
        lda #0
        sta 0
        stx $5127
        sta $2006
        sta $2006
        ldx #32
cpyp:   ldy #0
:       lda (0),y
        sta $2007
        iny
        bne :-
        inc 1
        dex
        bne :-
        rts
nmi:    rti
        .segment "VEC"
        .word nmi, rst, nmi
