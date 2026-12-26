; The NES screen, bank 127: start, interrupt, pads, calls between banks, and the drawing. See SCREEN.md.
; The picture is a bitmap of 960 cells kept in RAM banks 6 and 7 ("the shadow"), 16 bytes a cell as the picture unit wants them; what has changed goes up in the
; vertical blank, 8 cells a frame. Everything else here is about not showing a half-drawn or torn picture.
        .include "banks.inc"
        .include "nes.inc"
        .set WHOLE, 0x7FDE      ; bank 7: that column, or 0
        .set FLIPS, 58

        .section .fix,"ax",@progbits
; ------------------------------------------------------------------ start
        .globl reset, nmi, irq
reset:  sei
        cld
        ldx #0xFF
        txs
        inx
        stx 0x2000
        stx 0x2001
        stx 0x4010
        stx 0x4015
        stx 0x5204              ; no scanline interrupt
        stx 0x5130
        stx 0x5105              ; one name table
        stx 0x5200              ; no split
        lda #0x40
        sta 0x4017
        lda #1                  ; pictures' banks of 4 KB
        sta 0x5101
        lda #3
        sta 0x5100              ; program in 8 KB windows
        lda #2                  ; the cartridge's RAM may be written
        sta 0x5102
        lda #1
        sta 0x5103
        bit 0x2002              ; the flag may be set from the power on: an old one, that would cut the first count short
1:      bit 0x2002
        bpl 1b
; is this 50 or 60 a second? count between two blanks: 7 cycles a step of x, 256 a step of y
        ldx #0
        ldy #0
2:      bit 0x2002              ; 4
        bmi 3f                  ; 2
        inx                     ; 2
        bne 2b                  ; 3
        iny
        bne 2b
3:      cpy #13                 ; the blank was missed, as can happen
        bcs 1b
        lda #60
        cpy #11                 ; NTSC 29780 / 11 = 2707 = 10.6 * 256, PAL 33247: 11.8
        bcc 4f
        lda #50
4:      pha
        lda #0
        tax
5:      sta 0,x
        sta 0x200,x
        sta 0x300,x
        sta 0x400,x
        sta 0x500,x
        sta 0x600,x
        sta 0x700,x
        inx
        bne 5b
; RAM bank 0 belongs to C: cleared. The other banks outlive the power
        stx 0x5113
        stx ap
        lda #0x60
        sta ap+1
        lda #0
        tay
6:      sta (ap),y
        iny
        bne 6b
        inc ap+1
        ldx ap+1
        cpx #0x80
        bne 6b
        lda #0x80 + BANK_CONST
        sta 0x5116
        ldx #0
7:      lda DATAROM,x           ; what C's variables start with
        sta __data_start,x
        inx
        bne 7b
        .ifndef GAME
        lda #CRAM               ; the constants to RAM: see build.py
        sta 0x5113
        lda #0x60
        sta ap+1
        lda #0xC0
        sta vec+1
        ldy #0
        sty ap
        sty vec
        ldx #0x20
10:     lda (vec),y
        sta (ap),y
        iny
        bne 10b
        inc ap+1
        inc vec+1
        dex
        bne 10b
        stx 0x5113
        lda #CRAM
        sta 0x5116
        .endif
        pla
        sta hz
        lda #0x80 + BANK_MAIN    ; the bank that main is in
        sta curg
        sta 0x5114
        lda #0x81 + BANK_MAIN
        sta 0x5115
        ldx #0
        lda #0xF8               ; no sprites
8:      sta OAM,x
        inx
        bne 8b
        stx __rc0
        .ifdef GAME             ; C's own stack: page 2, down
        lda #3
        .else                   ; down from 0xE000 in the demo's RAM bank: its move search is C and calls itself, more than page 2 can hold
        lda #0xE0
        .endif
        sta __rc1
        jsr ppu_start
        jsr main
9:      jmp 9b
irq:    rti

; the name table: 0 to 255 over and over; the last row shows an empty cell, since its own cells hold the sprites' pictures. Extended RAM: each cell's bank
ppu_start:
        lda #1
        sta blast
        lda #0x20
        sta 0x2006
        lda #0
        sta 0x2006
        ldx #3
        tay
1:      sty 0x2007
        iny
        bne 1b
        dex
        bne 1b
2:      sty 0x2007
        iny
        cpy #160
        bne 2b
        ldx #32
        lda #159
3:      sta 0x2007
        dex
        bne 3b
        ldx #64
        lda #0
4:      sta 0x2007
        dex
        bne 4b
        lda #2
        sta 0x5104
        ldx #0
5:      lda #0
        sta 0x5C00,x
        lda #1
        sta 0x5D00,x
        lda #2
        sta 0x5E00,x
        lda #3
        sta 0x5F00,x
        inx
        bne 5b
        lda #1
        sta 0x5104
; the sprites that never change: cells 960 on, the last 64 tiles of 4 KB bank 3
        lda #3
        sta 0x5123              ; sprites, for good; the other half is for writing
        lda #0x0C
        sta 0x2006
        lda #0
        sta 0x2006
        lda #mos16lo(fontspr)
        sta ap
        lda #mos16hi(fontspr)
        sta ap+1
        ldx #0
        ldy #0
6:      lda (ap),y
        sta 0x2007
        iny
        bne 7f
        inc ap+1
7:      inx
        bne 6b
8:      lda (ap),y
        sta 0x2007
        iny
        cpy #19*16 - 256
        bne 8b
        lda #0x90               ; interrupt on, sprites from the lower half
        sta 0x2000
        rts

; ------------------------------------------------------------------ the interrupt
; Everything for the picture unit comes first: 2273 cycles at most, and test/run says how many it took
nmi:    pha
        txa
        pha
        tya
        pha
        lda blast
        beq 8f
        jmp nopic               ; the picture is off and somebody else is writing to it
8:
        sta 0x5113              ; a is 0: the lists are in C's bank
        ldx dma
        beq 1f
        ldy hold                ; a whole new screen is being made: the old one keeps its sprites
        bne 1f
        sta dma
        sta 0x2003
        lda #mos16hi(OAM)
        sta 0x4014
1:      lda bufn
        beq up_pal
        bmi up_flip
        asl
        tax
        lda uptab-2,x
        sta vec
        lda uptab-1,x
        sta vec+1
        jmp (vec)
up_attr:
        lda bufn
        asl
        tax
        lda attab-2,x
        sta vec
        lda attab-1,x
        sta vec+1
        lda #0
        sta ap
        lda #2                  ; the cells' banks and palettes: only like this may they be written outside the picture
        sta 0x5104
        jmp (vec)
up_done:
        lda #1
        sta 0x5104
        lda #0
        sta bufn
        beq up_end
up_flip:                        ; bytes of extended RAM alone: 26 cycles each
        and #0x7F
        tax
        dex
        lda #0
        sta ap
        lda #2
        sta 0x5104
1:      ldy 0x7E00,x
        lda 0x7E00+FLIPS,x
        sta ap+1
        lda 0x7E00+2*FLIPS,x
        sta (ap),y
        dex
        bpl 1b
        bmi up_done
up_pal: lda palf
        beq up_end
        lda #0
        sta palf
        lda #0x3F
        sta 0x2006
        lda #0
        sta 0x2006
        tax
2:      lda PALS,x
        sta 0x2007
        inx
        cpx #32
        bne 2b
up_end: lda #0
        sta 0x5127              ; the first two cells of the picture's top line are fetched before the MMC5 knows that a picture has begun, from this bank: cells 0 and on, which are empty
        sta 0x2006
        sta 0x2006
        sta 0x2005
        sta 0x2005
        lda #0x90
        sta 0x2000
        lda maskv
        sta 0x2001
        .globl nmi_drawn
nmi_drawn:
nopic:  inc frames
        bne 3f
        inc frames+1
3:      lda #1                  ; the pad: a player's second controller counts as well
        sta 0x4016
        lsr
        sta 0x4016
        ldx #8
4:      lda 0x4016
        and #3
        cmp #1
        rol ap
        dex
        bne 4b
        .ifdef GAME
        lda #0
        sta 0x5113
        lda padv                ; pressed since the last frame: kept until v_pad has seen it, however long that takes
        eor #0xFF
        and ap
        ora 0x67B5
        sta 0x67B5
        .endif
        lda ap
        sta padv
        ora taps
        sta taps
        .ifdef GAME
        lda taps                ; also those pressed and let go between two searches
        jsr e_tick              ; a search's time limit, and the buttons that stop it
        jsr ck_tick
        .endif
; the dots that say the machine is at work
        lda busyv
        beq 6f
        inc bt
        lda bt
        and #7
        bne 6f
        sta 0x5113
        lda bt
        lsr
        lsr
        lsr
        and #3
        tay
        ldx #0
5:      lda #0xF8
        dey
        bmi 7f
        lda doty
7:      sta OAM+4*DOTS,x
        inx
        inx
        inx
        inx
        cpx #12
        bne 5b
        lda #1
        sta dma
6:      lda ramb
        sta 0x5113
        pla
        tay
        pla
        tax
        pla
        rti
        .include "nmi_up.inc"
        .section .fix,"ax",@progbits

; ------------------------------------------------------------------ calls from one bank of C into another
; farcall: y is twice the number of the function in the tables that build.py makes. a, x and the registers in zero page pass through both ways
        .globl farcall
farcall:
        sta fa
        lda curg
        pha
        lda fargrp,y
        cmp curg
        beq 1f
        sta curg
        sta 0x5114
        clc
        adc #1
        sta 0x5115
1:      lda faradr,y
        sta fv
        lda faradr+1,y
        sta fv+1
        lda fa
        jsr 2f
        sta fa
        pla
        cmp curg
        beq 3f
        sta curg
        sta 0x5114
        clc
        adc #1
        sta 0x5115
3:      lda fa
        rts
2:      jmp (fv)

; ------------------------------------------------------------------ time
        .globl wait_frame, get_ticks, get_pad, get_taps
wait_frame:
        lda frames
1:      cmp frames
        beq 1b
        rts
get_ticks:
        ldx frames+1
        lda frames
        cpx frames+1
        bne get_ticks
        rts
get_pad:
        lda padv
        rts
get_taps:
        lda taps
        rts

; ------------------------------------------------------------------ drawing in the shadow
; where the byte of point x, y is: bank 6 + (y >> 7), 0x6000 + (y & 0x78) * 64 + (x & 0xF8) * 2 + (y & 7)
        .macro ADDR             ; dx, dy -> p0 (without y & 7), the bank
        lda dy
        and #0x78
        lsr
        lsr
        ora #0x60
        sta p0+1
        lda dx
        and #0xF8
        asl
        sta p0
        lda #0
        adc p0+1
        sta p0+1
        lda dy
        asl
        lda #6
        adc #0
        sta ramb
        sta 0x5113
        .endm
; the color's number to the two planes, and its hue. y: the number
        .macro COLOR
        lda colmap,y
        sta code
        lsr
        tay
        lda #0
        sbc #0                  ; carry set: 0; clear: 0xFF
        sta iv0                 ; iv: the inverse of the plane's bit
        tya
        lsr
        lda #0
        sbc #0
        sta iv1
        .endm

; void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c)
        .globl g_fill
g_fill: sta dx
        lda __rc2
        sta dy
        ldy __rc6
        COLOR
        lda __rc5
        bne 1f
        rts
1:      sta dh
        clc                     ; the last column and row
        adc dy
        sec
        sbc #1
        lsr
        lsr
        lsr
        sta cy1
        lda dx
        clc
        adc __rc3
        sec
        sbc #1
        sta t0
        lsr
        lsr
        lsr
        sta cx1
        lda t0
        and #7
        tay
        lda lastmask,y
        sta m1
        lda dx
        and #7
        tay
        lda firstmask,y
        sta m0
        lda dx
        lsr
        lsr
        lsr
        sta cx0
        lda dy
        lsr
        lsr
        lsr
        sta cy0
        sta t1                  ; the row of cells
fl_row: ADDR
        lda dy
        and #7
        sta r0
        eor #7                  ; rows left in this cell: 8 - r0
        clc
        adc #1
        cmp dh
        bcc 2f
        lda dh
2:      sta n0
        clc
        adc r0
        sta r1                  ; one past the last
        ldx cx0
        lda m0
        sta mk
fl_col: cpx cx1
        bne 3f
        lda mk
        and m1
        sta mk
3:      lda p0
        ora #8
        sta p1
        lda p0+1
        sta p1+1
        ldy r0
        lda mk
        cmp #0xFF
        beq 5f
4:      lda (p0),y
        eor iv0
        ora mk
        eor iv0
        sta (p0),y
        lda (p1),y
        eor iv1
        ora mk
        eor iv1
        sta (p1),y
        iny
        cpy r1
        bne 4b
        beq 7f
5:      lda n0                  ; a whole cell, the usual thing
        cmp #8
        bne 55f
        lda iv0
        eor #0xFF
        ldy #0
        .rept 8
        sta (p0),y
        iny
        .endr
        lda iv1
        eor #0xFF
        .rept 7
        sta (p0),y
        iny
        .endr
        sta (p0),y
        bne 7f
        beq 7f
55:     lda iv0
        eor #0xFF
        sta t0
6:      lda t0
        sta (p0),y
        lda iv1
        eor #0xFF
        sta (p1),y
        iny
        cpy r1
        bne 6b
7:      lda #0xFF
        sta mk
        cpx cx1
        beq 8f
        inx
        lda p0
        clc
        adc #16
        sta p0
        bcc 9f
        inc p0+1
9:      jmp fl_col
8:      lda dy
        clc
        adc n0
        sta dy
        lda dh
        sec
        sbc n0
        sta dh
        beq mark
        jmp fl_row

; the cells cx0..cx1, cy0..cy1 have changed; those with a hue take it
mark:   lda #7
        sta ramb
        sta 0x5113
        ldx cy0
1:      lda #1
        sta ROWD,x
        txa                     ; 0x7C00 + 32 * row
        lsr
        lsr
        lsr
        ora #0x7C
        sta p0+1
        txa
        asl
        asl
        asl
        asl
        asl
        sta p0
        ldy cx0
        lda code
        and #0x10
        beq 3f
        lda code
        lsr
        lsr
        and #3
        ora #0x80
        sta mk
2:      lda (p0),y
        and #0x0C               ; which of its two pictures is shown stays
        ora mk
        sta (p0),y
        iny
        cpy cx1
        bcc 2b
        beq 2b
        bcs 4f
3:      lda (p0),y
        ora #0x80
        sta (p0),y
        iny
        cpy cx1
        bcc 3b
        beq 3b
4:      cpx cy1
        inx
        bcc 1b
        lda #1
        sta anyd
        lda #0
        sta ramb
        sta 0x5113
        rts

; void g_bits(u16 x, u8 y, const u8 *rows, u8 h, u8 c): h rows of 8 points, at most 16; the rows in ROM or below 0x800
        .globl g_bits
g_bits: sta dx
        lda __rc2
        sta dy
        ldy __rc6
        COLOR
        lda __rc4
        sta sp0
        lda __rc5
        sta sp0+1
        lda __rc3
        sta dh
        clc
        adc dy
        sec
        sbc #1
        lsr
        lsr
        lsr
        sta cy1
        lda dy
        lsr
        lsr
        lsr
        sta cy0
        lda dx
        lsr
        lsr
        lsr
        sta cx0
        sta cx1
        lda dx
        and #7
        asl
        tay
        lda shtab,y             ; the shift: into a chain of them
        sta vec2
        lda shtab+1,y
        sta vec2+1
        ldx #0                  ; x: the row of the letter
gb_cell:
        ADDR
        lda p0
        ora #8
        sta p1
        clc
        adc #8
        sta q0
        ora #8
        sta q1
        lda p0+1
        sta p1+1
        adc #0                  ; the carry of the addition before: ora does not touch it
        sta q0+1
        sta q1+1
        lda dy
        and #7
        sta r0                  ; the row in the cell
gb_row: txa
        tay
        lda (sp0),y
        beq gb_next
        ldy #0
        sty mk
        jmp (vec2)
sh_done:                        ; a: in this cell, mk: in the next
        ldy r0
        sta m0
        cmp #0                  ; nothing on this side?
        beq 1f
        lda (p0),y
        eor iv0
        ora m0
        eor iv0
        sta (p0),y
        lda (p1),y
        eor iv1
        ora m0
        eor iv1
        sta (p1),y
1:      lda mk
        beq gb_next
        lda (q0),y
        eor iv0
        ora mk
        eor iv0
        sta (q0),y
        lda (q1),y
        eor iv1
        ora mk
        eor iv1
        sta (q1),y
        lda cx0
        clc
        adc #1
        sta cx1
gb_next:
        inx
        inc dy
        cpx dh
        beq gb_end
        inc r0
        lda r0
        cmp #8
        bne gb_row
        jmp gb_cell
gb_end: lda cx1
        cmp #32
        bcc 1f
        dec cx1
1:      jmp mark
        .macro SR
        lsr
        ror mk
        .endm
sh4:    SR
sh3:    SR
sh2:    SR
sh1:    SR
sh0:    jmp sh_done
; five and more: to the left out of the other end
        .macro SL
        asl
        rol mk
        .endm
sh5:    SL
sh6:    SL
sh7:    SL
        tay                     ; now a is the next cell's, mk this one's
        lda mk
        sty mk
        jmp sh_done

; void g_tile(u16 cell, const u8 *b, u8 hue): a whole cell, 16 bytes from ROM or below 0x800
        .globl g_tile
g_tile: sta t0
        stx t1
        lda __rc4
        sta code
        lda __rc2
        sta sp0
        lda __rc3
        sta sp0+1
        txa                     ; bank 6 for cells 0 to 511
        lsr
        clc
        adc #6
        sta ramb
        sta 0x5113
        lda t0
        asl
        asl
        asl
        asl
        sta p0
        lda t0
        lsr
        lsr
        lsr
        lsr
        sta p0+1
        lda t1
        and #1
        asl
        asl
        asl
        asl
        ora p0+1
        ora #0x60
        sta p0+1
        ldy #15
1:      lda (sp0),y
        sta (p0),y
        dey
        bpl 1b
        lda #7
        sta ramb
        sta 0x5113
        lda t0
        sta p0
        lda t1
        clc
        adc #0x7C
        sta p0+1
        lda code
        and #3
        ora #0x80
        sta mk
        iny                     ; 0
        lda (p0),y
        and #0x0C
        ora mk
        sta (p0),y
        lda t0                  ; row = cell / 32
        lsr
        lsr
        lsr
        lsr
        lsr
        sta t0
        lda t1
        asl
        asl
        asl
        ora t0
        tax
        lda #1
        sta ROWD,x
        sta anyd
        lda #0
        sta ramb
        sta 0x5113
        rts

; void g_hue(u16 cell, u8 hue): the cell's color, whatever was drawn last
        .globl g_hue
g_hue:  sta p0
        txa
        clc
        adc #0x7C
        sta p0+1
        lda __rc2
        sta t1
        lda #7
        sta ramb
        sta 0x5113
        ldy #0
        lda (p0),y
        and #3
        cmp t1
        beq 1f
        lda (p0),y
        and #0x0C
        ora t1
        ora #0x80
        sta (p0),y
        lda p0
        lsr
        lsr
        lsr
        lsr
        lsr
        sta t0
        txa
        asl
        asl
        asl
        ora t0
        tax
        lda #1
        sta ROWD,x
        sta anyd
1:      lda #0
        sta ramb
        sta 0x5113
        rts

; void g_peek(u16 cell, u8 *to): the 16 bytes of a cell, to below 0x800
        .globl g_peek
g_peek: sta t0
        stx t1
        txa
        lsr
        clc
        adc #6
        sta ramb
        sta 0x5113
        lda t0
        asl
        asl
        asl
        asl
        sta p0
        lda t0
        lsr
        lsr
        lsr
        lsr
        sta p0+1
        lda t1
        and #1
        asl
        asl
        asl
        asl
        ora p0+1
        ora #0x60
        sta p0+1
        ldy #15
1:      lda (p0),y
        sta (__rc2),y
        dey
        bpl 1b
        lda #0
        sta ramb
        sta 0x5113
        rts

; ------------------------------------------------------------------ to the screen
; void scr_step(void): makes the list for the next blank: up to 8 cells. First those whose sum of bytes says that they look different; when there are none left, the rest,
; so that a menu redrawn with one line changed shows it at once, and a sum that lies costs a moment and not the truth.
; While the engine works its tables are where the sums are kept: then there are none (busyv)
        .globl scr_step
scr_step:
        lda bufn
        bne 9f                  ; the last list is still waiting
        sta cnt
        lda anyd
        beq 2f
        ldx #0x80
        stx want
        lda #0
        sta anyd                ; set again if there is something left
        jsr scan
        jsr flips
        lda cnt
        cmp #8
        bcs 3f
2:      lda anydf
        beq 3f
        ldx #0x40
        stx want
        lda #0
        sta anydf
        .ifdef GAME             ; there it is in RAM bank 0
        sta ramb
        sta 0x5113
        .endif
        ldx rowfrom
        jsr scan1
3:      lda #0
        sta ramb
        sta 0x5113
        lda cnt
        sta bufn                ; now the interrupt may have it
9:      rts

scan:   ldx #0
scan1:
sc_row: lda #7
        sta ramb
        sta 0x5113
        lda want
        bmi 1f
        lda ROWF,x
        bne 2f
        beq sc_nextrow
1:      lda ROWD,x
        beq sc_nextrow
2:      stx row
        txa
        lsr
        lsr
        lsr
        ora #0x7C
        sta p0+1
        txa
        asl
        asl
        asl
        asl
        asl
        sta p0
        txa
        and #15
        asl
        ora #0x60
        sta rowhi
        cpx #16
        lda #6
        adc #0
        sta rowbank
        ldy #0
sc_cell:
        lda (p0),y
        and want
        bne sc_hit
sc_go:  iny
        cpy #32
        bne sc_cell
        ldx row                 ; all of this row is done
        lda #0
        bit want
        bmi 3f
        sta ROWF,x
        beq sc_nextrow
3:      sta ROWD,x
sc_nextrow:
        inx
        cpx #30
        bne sc_row
        rts
sc_full:                        ; the list is full: this row is not done
        lda #1
        bit want
        bmi 1f
        sta anydf
        rts
1:      sta anyd
        rts
sc_hit: lda cnt
        cmp #8
        bcs sc_full
        sty col
        jsr celladdr
        bit want
        bpl 1f
        lda busyv
        beq 2f
1:      jmp sc_take
2:
; the sum
        lda ramb
        sta 0x5113
        ldy #0                  ; a CRC, polynomial A9: on real pictures one different cell in 429 has the same; eor and rol: one in 61 (test/sums.py)
        tya
        .rept 16
        asl
        bcc 1f
        eor #0xA9
1:      eor (p1),y
        iny
        .endr
        sta t0
        ldy col                 ; the hue is part of what it looks like
        ldx #7
        stx ramb
        stx 0x5113
        lda (p0),y
        and #3
        eor t0
        sta t0
        lda p0                  ; the sums: 0x300 + cell
        sta q0
        lda p0+1
        sec
        sbc #0x79
        sta q0+1
        lda (q0),y
        cmp t0
        bne 4f
        lda (p0),y              ; it looks the same: later
        and #0x0F
        ora #0x40
        sta (p0),y
        ldx row
        lda #1
        sta ROWF,x
        sta anydf
        jmp sc_go
4:      lda t0
        sta (q0),y
        jsr celladdr
sc_take:                        ; into the list, from its end
        lda ramb
        sta 0x5113
        ldy #15
5:      lda (p1),y
        sta __rc2,y
        dey
        bpl 5b
        lda #7
        sta ramb
        sta 0x5113
        ldy col
        lda (p0),y
        and #0x0F
        sta t1
        and #8                  ; its other picture is being made already
        bne 7f
        lda WHOLE
        beq 7f
        cpy WHOLE
        bcc 7f
        ldx row                 ; the last row's cells are the sprites
        cpx #29
        beq 7f
        lda t1
        ora #8
        sta t1
7:      lda t1
        sta (p0),y
        sta mk
        and #4                  ; the picture shown, or the other
        sta m1
        lda mk
        and #8
        lsr
        eor m1
        sta m1
        lda mk
        lsr
        ror
        ror
        and #0xC0
        sta t0                  ; the hue in the top two bits
        lda #0
        sta ramb
        sta 0x5113
        lda cnt
        eor #0xFF
        clc
        adc #8                  ; 7 - cnt
        tax
        lda slotof,x
        tax
        lda p1                  ; the address in the picture's memory: the cell times 16
        sta 0x7E02,x
        lda p0+1
        and #3
        ora m1
        sta 0x7E00,x
        lda p1+1                ; the bank is seen at 0x1000
        and #0x0F
        ora #0x10
        sta 0x7E01,x
        lda p0+1
        and #3
        ora m1
        ora t0
        sta 0x7E15,x            ; bank and palette
        lda mk
        and #8                  ; not to be seen yet: that byte goes where it does nothing
        beq 8f
        lda #0x5F
        sta 0x7E14,x
        lda #0xFF
        sta 0x7E13,x
        bne 9f
8:
        lda p0+1
        sec
        sbc #0x20
        sta 0x7E14,x
        tya
        clc
        adc p0
        sta 0x7E13,x
9:      ldy #0
6:      lda __rc2,y
        sta 0x7E03,x
        inx
        iny
        cpy #16
        bne 6b
        inc cnt
        lda #7
        sta ramb
        sta 0x5113
        ldy col
        jmp sc_go
; Two pictures. The memory for pictures holds the screen twice, in its banks 0-3 and 4-7, and a cell's byte of extended RAM says which one it shows. A panel drawn anew is
; made in the picture not shown (bit 3 of the cell's state; bit 2: the one shown) and turned over at once when all of it is there, 58 cells a blank: so old and new words are never mixed.
; void scr_whole(u8 col): from now until all is up, the cells from this column on. flips: a list of bytes instead of cells, bufn negative
        .globl scr_whole
scr_whole:
        ldx #7
        stx ramb
        stx 0x5113
        sta WHOLE
        lda #0
        sta ramb
        sta 0x5113
        rts
flips:  lda #7
        sta ramb
        sta 0x5113
        lda WHOLE
        beq fl_no
        lda anyd
        bne fl_no
        lda cnt
        beq 1f
        lda #1                  ; first what is in this list, then all together
        sta anyd
fl_no:  rts
1:      ldx #0
fl_rows:
        stx row
        txa
        lsr
        lsr
        lsr
        ora #0x7C
        sta p0+1
        txa
        asl
        asl
        asl
        asl
        asl
        sta p0
        ldy WHOLE
2:      lda (p0),y
        and #8
        bne fl_one
3:      iny
        cpy #32
        bne 2b
        ldx row
        inx
        cpx #29
        bne fl_rows
        lda #0                  ; that was all
        sta WHOLE
        beq fl_out
fl_one: ldx cnt
        cpx #FLIPS
        bne 4f
        lda #1
        sta anyd
fl_out: lda cnt
        beq fl_no
        lda #0
        sta ramb
        sta 0x5113
        lda cnt
        ora #0x80
        sta cnt
        rts
4:      lda (p0),y
        eor #0x0C               ; the other one is shown now, and none is being made
        sta (p0),y
        sta mk
        and #4
        sta m1
        lda p0+1
        and #3
        ora m1
        sta m1
        lda mk
        lsr
        ror
        ror
        and #0xC0
        ora m1
        sta m1
        lda #0
        sta ramb
        sta 0x5113
        lda m1
        sta 0x7E00+2*FLIPS,x
        tya
        clc
        adc p0
        sta 0x7E00,x
        lda p0+1
        sec
        sbc #0x20
        sta 0x7E00+FLIPS,x
        inc cnt
        lda #7
        sta ramb
        sta 0x5113
        jmp 3b

; the shadow's address of the cell y of this row: p1, and its bank in ramb (not yet switched)
celladdr:
        tya
        asl
        asl
        asl
        asl
        sta p1                  ; the carry: columns 16 and up
        lda rowhi
        adc #0
        sta p1+1
        lda rowbank
        sta ramb
        rts

; void scr_forget(void): the sums are the engine's after it has worked, and mostly 0, just what an empty cell has: a value that few cells have
        .globl scr_forget
scr_forget:
        ldx #0
        lda #0xA5
6:      sta 0x300,x
        sta 0x400,x
        sta 0x500,x
        cpx #192
        bcs 7f
        sta 0x600,x
7:      inx
        bne 6b
        rts
; void scr_blast(void): everything at once with the picture off, some 7 frames. The page's color stays on the screen meanwhile
        .globl scr_blast
scr_blast:
1:      lda bufn
        bne 1b
        lda #0
        sta maskv
        sta hold
        lda #1
        sta dma
        jsr wait_frame          ; the interrupt has now switched the picture off
        lda #1
        sta blast
        lda #0x3F
        sta 0x2006
        lda #0
        sta 0x2006
        lda PALS+32
        sta 0x2007
        lda #0                  ; 8 KB, then 7
        sta 0x5123
        sta 0x2006
        sta 0x2006
        lda #1
        sta 0x5127
        ldx #6
        jsr half
        lda #2
        sta 0x5123
        lda #0
        sta 0x2006
        sta 0x2006
        lda #3
        sta 0x5127
        ldx #7
        jsr half
        lda #3
        sta 0x5123
        jsr scr_forget          ; the sums know nothing of this
; the palettes: every cell clean
        lda #2
        sta 0x5104
        lda #7
        sta ramb
        sta 0x5113
        ldy #0
        ldx #0
2:      .irp q,0,1,2,3
        lda 0x7C00 + 256 * \q,x
        and #3
        .if \q == 3
        cpx #192
        bcs 5f
        .endif
        sta 0x7C00 + 256 * \q,x
5:      lsr
        ror
        ror
        ora #\q
        sta 0x5C00 + 256 * \q,x
        .endr
        inx
        bne 2b
        lda #1
        sta 0x5104
        ldx #29
        lda #0
4:      sta ROWD,x
        sta ROWF,x
        dex
        bpl 4b
        sta anyd
        sta anydf
        sta WHOLE
        sta ramb
        sta 0x5113
        sta blast
        lda #1
        sta palf
        sta dma                 ; the sprites again as well: their memory in the picture unit fades when nothing is drawn for a few thousandths of a second
        lda #0x1E
        sta maskv
        jmp wait_frame
half:   stx ramb
        stx 0x5113
        lda #0x60
        sta p0+1
        ldy #0
        sty p0
        cpx #7                  ; the last KB of bank 7 is not picture
        beq 2f
        ldx #0x80
        bne 1f
2:      ldx #0x7C
1:      lda (p0),y
        sta 0x2007
        iny
        lda (p0),y
        sta 0x2007
        iny
        bne 1b
        inc p0+1
        cpx p0+1
        bne 1b
        rts
; ------------------------------------------------------------------ between RAM banks
; void bk_copy(u8 frombank, const void *from, u8 tobank, void *to, u16 n)
;              a            rc2,3             x           rc4,5     rc6,7
        .ifdef GAME             ; a page at a time by way of 0x0700, which is free while the engine does not search
        .set BUF, 0x0700
        .globl bk_copy
bk_copy:
        sta t0
        stx t1
        jsr pages
        lda __rc4               ; from both addresses what y begins with
        sec
        sbc q0
        sta __rc4
        bcs 1f
        dec __rc5
1:      ldx t0
        stx ramb
        stx 0x5113
        ldy q0
2:      lda (__rc2),y
        sta BUF,y
        iny
        bne 2b
        ldx t1
        stx ramb
        stx 0x5113
        ldy q0
3:      lda BUF,y
        sta (__rc4),y
        iny
        bne 3b
        sty q0
        inc __rc3
        inc __rc5
        dec __rc7
        bne 1b
        sty ramb
        sty 0x5113
        rts
; rc6, rc7 bytes from rc2: q0 where y begins in the first page, rc7 the pages, rc2 less by so much
pages:  lda #0
        sec
        sbc __rc6
        sta q0
        beq 1f
        inc __rc7
1:      lda __rc2
        sec
        sbc q0
        sta __rc2
        bcs 2f
        dec __rc3
2:      rts
        .else
        .globl bk_copy
bk_copy:
        sta t0
        stx t1
        ldy #0
        lda __rc6
        beq 1f
        inc __rc7
1:      lda __rc6
        ora __rc7
        beq 4f
2:      ldx t0
        stx ramb
        stx 0x5113
        lda (__rc2),y
        ldx t1
        stx ramb
        stx 0x5113
        sta (__rc4),y
        iny
        bne 3f
        inc __rc3
        inc __rc5
3:      dec __rc6
        bne 2b
        dec __rc7
        bne 2b
4:      lda #0
        sta ramb
        sta 0x5113
        rts
        .endif
        .ifdef GAME
; ------------------------------------------------------------------ MAGPIE's clock while it thinks
; The search leaves C no time to draw, so the interrupt does it, once a second: the seconds are counted down here, only to be shown (clock_run in app.c keeps the time).
; The digits stand where panel.c, clock1, puts them. The search has all of the zero page: what the drawing uses goes aside
        .set CKON, 0x67B1       ; bank 0: 1 while it runs
        .set CKFR, 0x67B2       ; frames to the next second
        .set CKS, 0x67B3        ; 2: seconds left
        .set CKSAVE, 0x67C0     ; 18 + 36
        .set CKX, 200
        .set CKY, 46
ck_tick:
        lda #0
        sta 0x5113
        lda CKON
        beq 9f
        dec CKFR
        bne 9f
        lda hz
        sta CKFR
        lda CKS
        bne 1f
        dec CKS+1
1:      dec CKS
        lda CKS+1
        bmi 9f
        lda ramb
        pha
        ldx #17
2:      lda 0,x
        sta CKSAVE,x
        dex
        bpl 2b
        ldx #35
3:      lda 0xD0,x
        sta CKSAVE+18,x
        dex
        bpl 3b
        jsr ck_draw
        jsr scr_step            ; eight cells: in the next blank
        lda #0
        sta 0x5113
        ldx #17
4:      lda CKSAVE,x
        sta 0,x
        dex
        bpl 4b
        ldx #35
5:      lda CKSAVE+18,x
        sta 0xD0,x
        dex
        bpl 5b
        pla
        sta ramb
9:      rts
ck_draw:
        ldx #CKY
        stx __rc2
        lda #25
        sta __rc3
        lda #0
        sta __rc4
        lda #7
        sta __rc5
        lda #4                  ; X_SEL
        sta __rc6
        lda #CKX
        ldx #0
        jsr g_fill
        lda CKS                 ; minutes and seconds
        ldy CKS+1
        ldx #0xFF
1:      inx
        sec
        sbc #60
        bcs 1b
        dey
        bpl 1b
        adc #60
        pha
        lda #CKX
        cpx #10                 ; ten minutes and more: two digits
        bcc 4f
        txa
        ldx #0
3:      inx
        sbc #10
        cmp #10
        bcs 3b
        pha
        lda #CKX
        jsr ck_ch
        tay
        pla
        tax
        tya
4:      jsr ck_ch
        ldx #10
        jsr ck_ch
        tay
        pla
        ldx #0xFF
2:      inx
        sec
        sbc #10
        bcs 2b
        adc #10
        pha
        tya
        jsr ck_ch
        tay
        pla
        tax
        tya
; the character x (10 is the colon) at column a; then the next column in a
ck_ch:  pha
        txa
        pha
        asl
        asl
        asl
        clc
        adc #mos16lo(ck_font)
        sta __rc4
        lda #0
        adc #mos16hi(ck_font)
        sta __rc5
        lda #8
        sta __rc3
        lda #CKY
        sta __rc2
        lda #5                  ; X_STEXT
        sta __rc6
        tsx
        lda 0x102,x
        ldx #0
        jsr g_bits
        pla
        tax
        pla
        clc
        adc ck_wid,x
        rts
        .section .rodata.fix,"a",@progbits
        .include "ckfont.inc"
        .section .fix,"ax",@progbits
        .else
; void rom_copy(u8 rombank, const void *from, u8 rambank, void *to, u16 n): from 0xC000 up, as bk_copy
        .globl rom_copy
rom_copy:
        ora #0x80
        sta 0x5116
        stx ramb
        stx 0x5113
        ldy #0
        lda __rc6
        beq 1f
        inc __rc7
1:      lda (__rc2),y
        sta (__rc4),y
        iny
        bne 2f
        inc __rc3
        inc __rc5
2:      dec __rc6
        bne 1b
        dec __rc7
        bne 1b
        lda #CRAM
        sta 0x5116
        lda #0
        sta ramb
        sta 0x5113
        rts
        .endif
; u16 bk_sum(u8 bank, const void *p, u16 n): Fletcher's
        .ifdef GAME
        .globl bk_sum
bk_sum: sta ramb
        sta 0x5113
        stx __rc6               ; n: low in x, high in rc4
        lda __rc4
        sta __rc7
        jsr pages
        ldy q0
        lda #0
        sta t0
        sta t1
        clc
1:      lda (__rc2),y           ; each carry goes into the next sum
        adc t0
        sta t0
        adc t1
        sta t1
        iny
        bne 1b
        inc __rc3
        dec __rc7
        bne 1b
        sty ramb
        sty 0x5113
        lda t0
        ldx t1
        rts
        .else
        .globl bk_sum
bk_sum: sta ramb
        sta 0x5113
        stx __rc5               ; n: low in x, high in rc4
        lda #0
        sta t0
        sta t1
        tay
        lda __rc5
        beq 1f
        inc __rc4
1:      lda (__rc2),y
        clc
        adc t0
        adc #0
        sta t0
        clc
        adc t1
        adc #0
        sta t1
        iny
        bne 2f
        inc __rc3
2:      dec __rc5
        bne 1b
        dec __rc4
        bne 1b
        lda #0
        sta ramb
        sta 0x5113
        lda t0
        ldx t1
        rts
        .endif

        .ifndef GAME
; ------------------------------------------------------------------ the demo's word graph: 16-bit addresses in ROM banks from BANK_LEX
; u16 lex_rd(u32 a)
        .globl lex_rd
lex_rd: sta p1
        txa
        pha
        and #0x1F
        ora #0xC0
        sta p1+1
        pla
        lsr
        lsr
        lsr
        lsr
        lsr
        clc
        adc #0x80 + BANK_LEX
        sta 0x5116
        ldy #0
        lda (p1),y
        tax
        iny
        lda (p1),y
        ldy #CRAM
        sty 0x5116
        rts
        .endif

        .section .rodata.fix,"a",@progbits
firstmask: .byte 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01
lastmask:  .byte 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF
shtab:  .word sh0, sh1, sh2, sh3, sh4, sh5, sh6, sh7
        .section .vec,"a",@progbits
        .word nmi, reset, irq
