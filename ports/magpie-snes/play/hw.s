; Super NES: start-up, the search, the drawing and the screen, in fast ROM. The C code runs in ROM bank $FD with its data in bank $7E, and calls in through the table.
; The search is common/engine.c's left, right, tiles and lay.
        .p816
        .smart -
; ---- low memory, shared by both sides
LET     = $0200         ; a page for each letter, 0 the blank: words CNT, UB, PTS x 3, bit masks. Page 0 also holds the line and the state. D points here
FIN     = $1D00         ; value of what is left, by tiles used
PAR     = $1E00         ; what C passes
ASTACK  = $1FFF
; page fields
CNT     = $00           ; tiles left of the letter
UB      = $02           ; 2 << its first bit
MASKLO  = $0A
MASKHI  = $0C
MAY     = $0E           ; not 0 if a blank may be the letter. Not for page 0
FEW     = $04           ; page 0: 1 if a blank is kept to those
; state, in page 0
MS      = $0E
CS      = $10
WM      = $12
USED    = $14           ; FIN - LET + 2 * tiles used
CC      = $16           ; the square, times 2, like the next three
LEFTC   = $18
ACOL    = $1A
FROM    = $1C
THR     = $1E
; the line, words by square; its 16th entries are spare but for the wall's
TILE    = $20
LB      = $40           ; letter bonus: 4, 6, 8, the offset of the points
SETLO   = $60
SETHI   = $80
CROSS   = $A0           ; points across, -1 none; or the points of the tile there
WB      = $C0
LAID    = $E0
NLEFT   = LB+30
T1      = WB+30
EQ      = CROSS+30
TOC     = LAID+30
; parameters
P0      = PAR+0         ; address, 24 bits
P3      = PAR+4         ; result or argument words
P4      = PAR+6
P5      = PAR+8
P6      = PAR+10
P7      = PAR+12
P8      = PAR+14
OLDS    = PAR+32
ASMS    = PAR+34
FRAMES  = PAR+36
BUSY    = PAR+38
PADS    = PAR+40
TAPS    = PAR+54          ; buttons since C last cleared it; the drawing has 42 to 53 and 62 on
        .segment "CODE"
; the table, $C08000, four bytes each
        jmp reset               ; 0
        .byte 0
        jmp genleft             ; 1
        .byte 0
        jmp genright            ; 2
        .byte 0
        jmp nodeword            ; 3: P3 = the word at P0
        .byte 0
        jmp arc                 ; 4: P0 = child of letter P3 in the list at P0, P4 = accepts
        .byte 0
        jmp collect             ; 5: P3,P4 = letters in the list at P0 whose word has the bits P5
        .byte 0
        jmp fill                ; 6
        .byte 0
        jmp bits                ; 7
        .byte 0
        jmp send                ; 8
        .byte 0
        jmp far_copy            ; 9
        .byte 0
        jmp palette             ; 10
        .byte 0
        jmp shadow              ; 11
        .byte 0
        jmp leaves              ; 12: leaves_c
        .byte 0
        jmp svio                ; 13: a record of the battery RAM
        .byte 0
        jmp svload              ; 14
        .byte 0

        .macro ENTER            ; from C: 8-bit registers, D 0, DBR $7E
        phb
        phd
        rep #$38
        .a16
        .i16
        .endmacro
        .macro LEAVE
        rep #$20
        pld
        plb
        sep #$30
        rtl
        .endmacro

; ---- the search. Y: node, DBR: its bank. X: scratch, a letter's page in a loop's hit
        .macro GENSTART
        ENTER
        lda #LET
        tcd
        tsc
        sta f:OLDS
        lda #ASTACK
        tcs
        sep #$20
        .a8
        lda f:P0+2
        pha
        plb
        rep #$20
        .a16
        lda f:P0
        tay
        .endmacro
genleft:
        GENSTART
        jsr left
        bra gendone
genright:
        GENSTART
        jsr right
gendone:
        .a16
        lda f:OLDS
        tcs
        LEAVE
        .a16
        .i16
; the loops: past each node, a letter on the rack goes to `hit` with X its page
        .macro LOOP hit
        .local go, next, far, blank, bnext, bfar, few, fnext, ffar, ret
        lda NLEFT
        beq ret
        lda CNT
        beq go
        lda FEW
        beq blank
        jmp few
go:     lda a:$0000,y
        and #$1F00
        tax
        lda CNT,x
        bne :+
next:   lda a:$0000,y
        asl a
        bcs far
        iny
        iny
        asl a
        bcc go
ret:    rts
:       jsr hit
        bra next
far:    iny
        iny
        iny
        iny
        asl a
        bcc go
        rts
blank:  lda a:$0000,y           ; a blank: every letter
        and #$1F00
        beq bnext
        tax
        jsr hit
bnext:  lda a:$0000,y
        asl a
        bcs bfar
        iny
        iny
        asl a
        bcc blank
        rts
bfar:   iny
        iny
        iny
        iny
        asl a
        bcc blank
        rts
few:    lda a:$0000,y           ; a blank kept to a few letters: only those are looked at
        and #$1F00
        beq fnext
        tax
        lda MAY,x
        beq fnext
        jsr hit
fnext:  lda a:$0000,y
        asl a
        bcs ffar
        iny
        iny
        asl a
        bcc few
        rts
ffar:   iny
        iny
        iny
        iny
        asl a
        bcc few
        rts
        .endmacro
        .macro SAVE
        pei (MS)
        pei (CS)
        pei (WM)
        pei (USED)
        pei (CC)
        phb
        phy
        phx
        .endmacro
        .macro RESTORE
        plx
        ply
        plb
        pla
        sta CC
        pla
        sta USED
        pla
        sta WM
        pla
        sta CS
        pla
        sta MS
        .endmacro
        .macro HIT go
        .local fits, noreal, done
        stx T1
        lda MASKLO,x
        ldx CC
        and SETLO,x
        bne fits
        ldx T1
        lda MASKHI,x
        ldx CC
        and SETHI,x
        bne fits
        rts
fits:   ldx T1
        lda CNT,x
        beq noreal
        SAVE
        jsr taken
        jsr go
        RESTORE
        inc CNT,x
        inc NLEFT
noreal: lda CNT
        beq done
        SAVE
        jsr blanked
        jsr go
        RESTORE
        inc CNT
        inc NLEFT
done:   rts
        .endmacro

; lays the letter of page X on the square
taken:  dec NLEFT
        dec CNT,x
        ldy CNT,x
        lda UB,x
        cpy #0
        beq :++
:       asl a
        dey
        bne :-
:       clc
        adc USED
        sta USED
        txa
        phx
        xba
        ldx CC
        sta LAID,x
        lda LB,x
        clc
        adc 1,s
        plx
        tax
        lda $00,x
        bra score
blanked:
        dec NLEFT
        dec CNT
        ldy CNT
        lda UB
        cpy #0
        beq :++
:       asl a
        dey
        bne :-
:       clc
        adc USED
        sta USED
        txa
        xba
        ora #$80
        ldx CC
        sta LAID,x
        lda #0
score:  sta T1                  ; its points: the main word, the word across, the word bonus
        clc
        adc MS
        sta MS
        lda 5,s                 ; the node again
        tay
        ldx CC
        lda WB,x
        bne @bonus
        lda CROSS,x
        bmi @none
        clc
        adc T1
        clc
        adc CS
        sta CS
@none:  rts
@bonus: lsr a
        bne @triple
        asl WM
        lda CROSS,x
        bmi @none
        clc
        adc T1
        asl a
        clc
        adc CS
        sta CS
        rts
@triple:
        lda WM
        asl a
        adc WM
        sta WM
        lda CROSS,x
        bmi @none
        clc
        adc T1
        sta T1
        asl a
        adc T1
        clc
        adc CS
        sta CS
        rts

; the word from FROM to TOC is one: is it worth more than the last play kept?
finish: lda #0
        ldx WM
        clc
:       adc MS
        dex
        bne :-
        clc
        adc CS
        ldx USED
        clc
        adc $00,x
        sta EQ
        sec
        sbc THR
        beq @no
        bvc :+
        eor #$8000
:       bmi @no
        phb
        phy
        tsc
        sta f:ASMS
        lda f:OLDS
        tcs
        phd
        lda #0
        tcd
        sep #$30
        .a8
        .i8
        lda #$7E
        pha
        plb
        jsl $FD0100             ; C takes it
        rep #$30
        .a16
        .i16
        pld
        lda f:ASMS
        tcs
        ply
        plb
@no:    rts

; Y = the children of node Y; Z if none
child:  lda a:$0000,y
        bmi @far
        and #$00FF
        beq @none
        asl a
        sta T1
        tya
        clc
        adc T1
        tay
        lda #1
@none:  rts
@far:   ldx a:$0002,y
        sep #$20
        .a8
        lda a:$0000,y
        pha
        plb
        rep #$20
        .a16
        txy
        lda #1
        rts

goright:
        lda a:$0000,y
        bit #$2000
        beq :+
        ldx CC
        lda TILE+2,x
        bne :+
        stx TOC
        jsr finish
:       jsr child
        bne :+
        rts
:       inc CC
        inc CC
right:  ldx CC
        cpx #30
        bne :+
        rts
:
        lda TILE,x
        beq :+
        jmp through
:
        LOOP hitr
rret:   rts
through:
        and #$1F                ; the board has a tile here
        xba
        sta T1
@find:  lda a:$0000,y
        and #$1F00
        cmp T1
        beq @is
        lda a:$0000,y
        asl a
        bcc :+
        iny
        iny
:       iny
        iny
        asl a
        bcc @find
        rts
@is:    lda CROSS,x
        clc
        adc MS
        sta MS
        jmp goright
hitr:   HIT goright

goleft: lda a:$0000,y
        bit #$2000
        beq :+
        ldx ACOL
        lda TILE+2,x
        bne :+
        stx TOC
        lda CC
        sta FROM
        jsr finish
:       jsr child
        beq @ret
        lda CC
        cmp LEFTC
        beq :+
        pha
        phb
        phy
        dec CC
        dec CC
        jsr left
        ply
        plb
        pla
        sta CC
:       lda a:$0000,y           ; the separator, always first in its list
        and #$1F00
        bne @ret
        jsr child
        beq @ret
        lda CC
        sta FROM
        lda ACOL
        inc a
        inc a
        sta CC
        jmp right
@ret:   rts
left:   LOOP hitl
hitl:   HIT goleft

; ---- the word graph for C
        .macro POINT            ; DBR:Y = P0
        sep #$20
        .a8
        lda f:P0+2
        pha
        plb
        rep #$20
        .a16
        lda f:P0
        tay
        .endmacro
; ---- the bounds: shadow_c, sright, grow and bound of common/engine.c in one. P3 the anchor's place * 8, P4 the leftmost, P5 tiles on the
; rack * 2; P3 the bound. A square of FIT: kind (byte), word multiplier (byte), points, points across, spare. Page 0's line is free meanwhile
FIT     = $0310
SKEEP   = $0390
DSUM    = $03A0
S0      = $20           ; the state: fixed points, points across, word multiplier, 2 * tiles left, 2 * free tiles, on DL or better, on TL
SP0     = S0+0
SB0     = S0+2
SW0     = S0+4
SK0     = S0+6
S1      = S0+8
S2      = S0+10
S3      = S0+12
SV      = S0+14
SBEST   = S0+16         ; its top bit turned over, to compare as unsigned
SLEFT   = S0+18
SAT     = S0+20
SRIGHT  = S0+22
        .macro GROW             ; takes the square at X
        .local w1, w2, free, end
        dec SK0
        dec SK0
        lda FIT,x
        and #$FF00
        cmp #$0200
        bcc w1
        beq w2
        lda SW0
        asl a
        adc SW0
        sta SW0
        bra w1
w2:     asl SW0
w1:     lda FIT,x
        and #$00FF
        cmp #5
        bne free
        lda FIT+2,x
        clc
        adc SP0
        sta SP0
        lda FIT+4,x
        clc
        adc SB0
        sta SB0
        bra end
free:   inc S1
        inc S1
        cmp #3
        bcc end
        inc S2
        inc S2
        cmp #4
        bcc end
        inc S3
        inc S3
end:
        .endmacro
shadow: ENTER
        .a16
        .i16
        lda #LET
        tcd
        stz SP0
        stz SB0
        stz S1
        stz S2
        stz S3
        lda #1
        sta SW0
        lda #$0300              ; -32000, turned over
        sta SBEST
        lda f:P5
        sta SK0
        lda f:P4
        sta SLEFT
        lda f:P3
        sta SAT
        tax
        clc
        adc #8
        sta SRIGHT
        lda FIT,x
        and #$00FF
        bne :+
        jmp sout
:       GROW
@before:
        cpx #0                  ; tiles before the anchor are fixed
        beq souter
        lda FIT-8,x
        and #$00FF
        cmp #1
        bne souter
        txa
        sec
        sbc #8
        tax
        sta SAT
        sta SLEFT
        lda FIT+2,x
        clc
        adc SP0
        sta SP0
        bra @before
souter: pei (SP0)
        pei (SB0)
        pei (SW0)
        pei (SK0)
        pei (S1)
        pei (S2)
        pei (S3)
        ldx SRIGHT
swalk:  lda FIT,x
        and #$00FF
        cmp #1
        bne sbound
        lda FIT+2,x
        clc
        adc SP0
        sta SP0
        txa
        clc
        adc #8
        tax
        bra swalk
sbound: ldy S1
        lda DSUM,y
        ldy S2
        clc
        adc DSUM,y
        ldy S3
        adc DSUM,y
        adc SP0
        ldy SW0
        dey
        beq @once
        sta SV
        clc
@times: adc SV
        dey
        bne @times
@once:  clc
        adc SB0
        asl a
        asl a
        asl a
        ldy SK0
        clc
        adc SKEEP,y
        eor #$8000
        cmp SBEST
        bcc @less
        sta SBEST
@less:  tya
        beq sdone
        lda FIT,x
        and #$00FF
        beq sdone
        GROW
        txa
        clc
        adc #8
        tax
        jmp swalk
sdone:  pla
        sta S3
        pla
        sta S2
        pla
        sta S1
        pla
        sta SK0
        pla
        sta SW0
        pla
        sta SB0
        pla
        sta SP0
        lda SK0
        beq sout
        lda SAT
        cmp SLEFT
        beq sout
        sec
        sbc #8
        sta SAT
        tax
        lda FIT,x
        and #$00FF
        beq sout
        GROW
        jmp souter
sout:   lda SBEST
        eor #$8000
        sta f:P3
        LEAVE
        .a16
        .i16
nodeword:
        ENTER
        POINT
        lda a:$0000,y
        sta f:P3
        LEAVE
        .a16
        .i16
arc:    ENTER
        POINT
        lda f:P3
        xba
        sta f:P5
        lda #0
        sta f:P4
@find:  lda a:$0000,y
        and #$1F00
        eor #0
        cmp f:P5
        beq @is
        lda a:$0000,y
        asl a
        bcc :+
        iny
        iny
:       iny
        iny
        asl a
        bcc @find
@none:  lda #0
        sta f:P0
        sta f:P0+2
        LEAVE
        .a16
        .i16
@is:    lda a:$0000,y
        and #$2000
        sta f:P4
        lda a:$0000,y
        bmi @far
        and #$00FF
        beq @none
        asl a
        sta f:P5
        tya
        clc
        adc f:P5
        sta f:P0                ; the bank stays
        LEAVE
        .a16
        .i16
@far:   and #$00FF
        sta f:P0+2
        lda a:$0002,y
        sta f:P0
        LEAVE
        .a16
        .i16
collect:
        ENTER
        POINT
        lda #LET
        tcd
        lda #0
        sta f:P3
        sta f:P4
@go:    lda a:$0000,y
        and f:P5
        cmp f:P5
        bne @next
        lda a:$0000,y
        and #$1F00
        beq @next
        tax
        lda f:P3
        ora MASKLO,x
        sta f:P3
        lda f:P4
        ora MASKHI,x
        sta f:P4
@next:  lda a:$0000,y
        asl a
        bcc :+
        iny
        iny
:       iny
        iny
        asl a
        bcc @go
        LEAVE
        .a16
        .i16

; ---- drawing, in bank $7F: 32 x 28 cells of 32 bytes, 4 bits a pixel. D is the parameter page here
; PAR: +16 x +18 y +20 w +22 h +24 color (fill), or +0 the rows' address in bank $7E (bits)
DX      = 16
DY      = 18
DW      = 20
DH      = 22
DC      = 24
MSK     = 26
C01     = 28
C23     = 30
KEEP    = 42            ; these four beyond FRAMES, BUSY, PADS
LASTX   = 44
OFF     = 46
ROWS    = 48
MSK2    = 50
SHIFT   = 52
KEEPROW = 62
        .assert TAPS-PAR > SHIFT+1 && TAPS-PAR+1 < KEEPROW, error, "TAPS in the drawing's words"
DLO     = 64            ; the rows' changed cells: first, last, 28 of each
DHI     = 96
masks:  .word $FFFF,$7F7F,$3F3F,$1F1F,$0F0F,$0707,$0303,$0101
ends:   .word $8080,$C0C0,$E0E0,$F0F0,$F8F8,$FCFC,$FEFE,$FFFF
col01:  .word $0000,$00FF,$FF00,$FFFF
        .macro DRAWSTART
        ENTER
        lda #PAR
        tcd
        sep #$20
        .a8
        lda #$7F
        pha
        plb
        rep #$20
        .a16
        lda DC
        and #3
        asl a
        tax
        lda f:col01,x
        sta C01
        lda DC
        and #$0C
        lsr a
        tax
        lda f:col01,x
        sta C23
        lda DY                  ; OFF = (y / 8 * 32 + x / 8) * 32 + y % 8 * 2
        and #$00F8
        xba
        lsr a
        sta OFF                 ; y/8*8*128 = y/8*1024
        lda DY
        and #7
        asl a
        adc OFF
        sta OFF
        lda DX
        and #$FFF8
        asl a
        asl a
        adc OFF
        sta OFF
        .endmacro
; marks cells A (first, 8 bit) .. of all rows from DY, DH high: KEEP first cell, LASTX last
mark:   sep #$30
        .a8
        .i8
        lda DY
        lsr a
        lsr a
        lsr a
        tax
        lda DY
        clc
        adc DH
        dec a
        lsr a
        lsr a
        lsr a
        sta SHIFT
@row:   lda KEEP
        cmp DLO,x
        bcs :+
        sta DLO,x
:       lda LASTX
        cmp DHI,x
        bcc :+
        sta DHI,x
:       cpx SHIFT
        beq @done
        inx
        bra @row
@done:  rep #$30
        .a16
        .i16
        rts
fill:   DRAWSTART
        lda DX
        lsr a
        lsr a
        lsr a
        sta KEEP
        lda DX
        clc
        adc DW
        dec a
        pha
        lsr a
        lsr a
        lsr a
        sta LASTX
        jsr mark
        lda DX
        and #7
        asl a
        tax
        lda f:masks,x
        sta MSK
@col:   lda KEEP
        cmp LASTX
        bne :+
        lda 1,s
        and #7
        asl a
        tax
        lda f:ends,x
        and MSK
        sta MSK
:       lda C01                 ; the colors under the mask, once
        and MSK
        sta MSK2
        lda C23
        and MSK
        sta SHIFT
        lda MSK
        eor #$FFFF
        sta ROWS                ; what stays
        ldx OFF
        ldy DH
@row:   lda a:$0000,x
        and ROWS
        ora MSK2
        sta a:$0000,x
        lda a:$0010,x
        and ROWS
        ora SHIFT
        sta a:$0010,x
        inx
        inx
        txa
        and #$000F
        bne :+
        txa
        clc
        adc #1024-16
        tax
:       dey
        bne @row
        lda #$FFFF
        sta MSK
        lda OFF
        clc
        adc #32
        sta OFF
        lda KEEP
        inc KEEP
        cmp LASTX
        bne @col
        pla
        LEAVE
        .a16
        .i16
bits:   DRAWSTART
        lda DX
        lsr a
        lsr a
        lsr a
        sta KEEP
        sta LASTX
        lda DX
        and #7
        beq :+
        inc LASTX
:       jsr mark
        lda DX
        and #7
        eor #7
        inc a                   ; shift left by 8 - x % 8: the high byte is this cell's, the low the next one's
        sta SHIFT
        ldy P0-PAR
        ldx OFF
@row:   phx
        tyx
        lda f:$7E0000,x
        plx
        iny
        phy
        and #$00FF
        beq @skip
        ldy SHIFT
:       asl a
        dey
        bne :-
        sta MSK2
        xba
        and #$00FF
        sta MSK
        xba
        ora MSK
        sta MSK                 ; the mask in both bytes
        jsr @put
        lda KEEP                ; nothing past the right edge
        cmp #31
        beq @skip
        lda MSK2
        and #$00FF
        beq @skip
        sta MSK
        xba
        ora MSK
        sta MSK
        txa
        clc
        adc #32
        tax
        jsr @put
        txa
        sec
        sbc #32
        tax
@skip:  ply
        inx
        inx
        txa
        and #$000F
        bne :+
        txa
        clc
        adc #1024-16
        tax
:       dec DH
        bne @row
        LEAVE
        .a16
        .i16
@put:   lda a:$0000,x
        eor C01
        and MSK
        eor a:$0000,x
        sta a:$0000,x
        lda a:$0010,x
        eor C23
        and MSK
        eor a:$0010,x
        sta a:$0010,x
        rts

; ---- waits for the next blank and sends changed rows, as many as it has time for
send:   ENTER
        lda #PAR
        tcd
        sep #$30
        .a8
        .i8
        lda #0
        pha
        plb
        lda FRAMES-PAR
:       cmp FRAMES-PAR
        beq :-
        rep #$20
        .a16
        lda #4400               ; bytes there is time for
        sta ROWS
        sep #$20
        .a8
        ldx KEEPROW
        ldy #28
@row:   lda DLO,x
        cmp DHI,x
        beq @go
        bcs @next
@go:    phy
        stx MSK                 ; the row's cells DLO..DHI
        stz MSK+1
        rep #$30
        .a16
        .i16
        lda DLO,x
        and #$00FF
        sta KEEP
        lda DHI,x
        and #$00FF
        cmp #32
        bcc :+
        lda #31
:       sec
        sbc KEEP
        inc a
        xba
        lsr a
        lsr a
        lsr a
        sta a:$4305             ; 32 bytes a cell
        sta C01
        lda ROWS
        sec
        sbc C01
        bcc :+
        sbc #320                ; the work a row takes besides
:       bcs :+
        sep #$30
        .a8
        .i8
        ply
        ldx MSK
        bra @out
        .a16
        .i16
:       sta ROWS
        lda MSK
        xba
        asl a
        asl a
        sta OFF                 ; row * 1024
        lda KEEP
        asl a
        asl a
        asl a
        asl a
        asl a
        adc OFF
        sta a:$4302
        lsr a
        sta a:$2116
        sep #$30
        .a8
        .i8
        lda #$7F
        sta a:$4304
        lda #1
        sta a:$4300
        lda #$18
        sta a:$4301
        lda #1
        sta a:$420B
        lda #$FF
        sta DLO,x
        stz DHI,x
        ply
@next:  inx
        cpx #28
        bcc :+
        ldx #0
:       dey
        beq @out
        jmp @row
@out:   stx KEEPROW
        LEAVE

; ---- copies P5 bytes from P0 (24 bits) to P3,P4 (24 bits)
far_copy:
        ENTER
        lda f:P0
        tax
        lda f:P3
        tay
        lda f:P5
        dec a
        sta f:P6
        lda f:P0+2              ; four ways between $7E and $7F
        and #1
        asl a
        sta f:P7
        lda f:P4
        and #1
        ora f:P7
        beq @ee
        cmp #1
        beq @ef
        cmp #2
        beq @fe
        lda f:P6
        mvn #$7F, #$7F
        bra @done
@ee:    lda f:P6
        mvn #$7E, #$7E
        bra @done
@ef:    lda f:P6
        mvn #$7E, #$7F
        bra @done
@fe:    lda f:P6
        mvn #$7F, #$7E
@done:  LEAVE
; ---- 32 colors from bank $7E, address P0; call in the blank
palette:
        ENTER
        lda f:P0
        tax
        sep #$20
        .a8
        lda #0
        pha
        plb
        lda #0
        sta a:$2121
        ldy #64
:       lda f:$7E0000,x
        sta a:$2122
        inx
        dey
        bne :-
        LEAVE

; ---- the battery RAM: 32 KB, 8 KB a bank from $B0:6000 (HiROM and ExHiROM alike). sv of common/keep.h, SAVES.md. P3: kind, P4: number, P0: the record in
; bank $7E, P5: 0 test, 1 read, 2 write, P6: hd. P3 returns 1 if the record is good. Interrupts stay on: a piece of a record and the pads do not meet
SVH     = 18            ; the head: four bytes of sum, then what it is the sum of
SVG     = 2754          ; sizeof Game, KeepClock, Best, Kept: sn.c checks them
SVC     = 8
SVB     = 121
SVK     = 88
        .ifdef DICT_CSW24
SVLEX   = $4357
        .else
SVLEX   = $4E57
        .endif
SVVER   = 1             ; KV
; the frame, at D
VS      = 0             ; the record in the battery RAM, 24 bits
VR      = 3             ; what is copied, less SVH
VH      = 6             ; hd
VA      = 9             ; the sums
VB      = 11
VN      = 13            ; the record's length
VE      = 15            ; an end
VKIND   = 17
VWHAT   = 19
VFRAME  = 21
svat:   .word $6000, $7800, $6000, $7080
svstep: .word $0C00, $0040, SVH+SVB, SVH+SVK
svlen:  .word SVH+SVG, SVH+SVC, SVH+SVB, SVH+SVK
        .macro SVSUM            ; adds the word in A
        clc
        adc VA
        sta VA
        clc
        adc VB
        sta VB
        .endmacro
svio:   ENTER
        tsc
        sec
        sbc #VFRAME+1
        tcs
        inc a
        tcd
        lda f:P3
        sta VKIND
        asl a
        tax
        lda f:P5
        sta VWHAT
        lda #$7E7E
        sta VH+1
        sta VR+1
        lda f:P6
        sta VH
        lda f:P0
        sec
        sbc #SVH
        sta VR
        ldy #$B0B0              ; the two first kinds in the first bank, the others by turns in the next two
        lda f:P4
        cpx #4
        bcc :+
        lsr a
        ldy #$B1B1
        bcc :+
        ldy #$B2B2
:       sty VS+1
        tay
        lda f:svat,x
:       dey
        bmi :+
        clc
        adc f:svstep,x
        bra :-
:       sta VS
        lda f:svlen,x
        sta VN
        lda #SVLEX+SVVER
        sta VA
        lda VKIND
        xba
        ora f:P4
        clc
        adc VN
        sta VB
        lda VWHAT
        cmp #2
        bne :+
        jmp @put
        ; is it good? hd is read on the way
:       ldy #0
:       lda [VS],y
        sta [VH],y
        cpy #4
        bcc @sum
        SVSUM
@sum:   iny
        iny
        cpy #SVH
        bcc :-
        lda VN
        lsr a
        asl a
        sta VE
:       lda [VS],y
        SVSUM
        iny
        iny
        cpy VE
        bcc :-
        cpy VN
        bcs :+
        lda [VS],y              ; an odd byte
        and #$00FF
        SVSUM
:       ldy #0
        lda [VH],y
        cmp VA
        bne @bad
        iny
        iny
        lda [VH],y
        cmp VB
        bne @bad
        lda VWHAT
        beq @good
        ldy #SVH
:       lda [VS],y
        sta [VR],y
        iny
        iny
        cpy VE
        bcc :-
        cpy VN
        bcs @good
        sep #$20
        lda [VS],y
        sta [VR],y
        rep #$20
@good:  lda #1
        bra @out
@bad:   lda #0
@out:   sta f:P3
        tsc
        clc
        adc #VFRAME+1
        tcs
        LEAVE
        .a16
        .i16
@put:   lda #0                  ; no sum until all is there
        tay
        sta [VS],y
        iny
        iny
        sta [VS],y
        iny
        iny
:       lda [VH],y
        sta [VS],y
        SVSUM
        iny
        iny
        cpy #SVH
        bcc :-
        lda VN
        lsr a
        asl a
        sta VE
:       lda [VR],y
        sta [VS],y
        SVSUM
        iny
        iny
        cpy VE
        bcc :-
        cpy VN
        bcs :+
        sep #$20
        lda [VR],y
        sta [VS],y
        rep #$20
        and #$00FF
        SVSUM
:       ldy #0
        lda VA
        sta [VS],y
        iny
        iny
        lda VB
        sta [VS],y
        bra @good
; all of it zero: no record is good
svwipe: ENTER
        lda #0
        ldx #$1FFE
:       sta f:$B06000,x
        sta f:$B16000,x
        sta f:$B26000,x
        sta f:$B36000,x
        dex
        dex
        bpl :-
        LEAVE

; ---- keep_load of common/keep.c, line by line; here because the C code's bank is full. P0: a table of what it fills, P6: hd. D: a frame. The numbers are
; offsets in Game, Turn, KeepHead and KeepClock: sn.c checks them
GOVER   = 161
GN      = 162
GT      = 167
GLEFT   = 2267
GFRAC   = 2271
TSIZE   = 35
TRANK   = 32
LTAB    = 0
LG      = 2             ; the table's first four
LBST    = 4
LKPT    = 6
LHD     = 8
LGID    = 10
LKIND   = 12            ; for svdo
LRAM    = 14
LNUM    = 16            ; for svnew
LR      = 18
LC      = 20
LS      = 22
LI      = 24
LPT     = 26
LONE    = 28            ; not 0: MAGPIE against itself, a simulation for every turn, one record each
LFRAME  = 30
GWATCH  = 2281
KEPTS   = 46
; the record of number A, Y: what
svdo:   sta f:P4
        tya
        sta f:P5
        lda LKIND
        sta f:P3
        lda LRAM
        sta f:P0
        jsl svio
        rep #$30
        lda f:P3
        rts
; the newer good one of two, 2 if there is none
svnew:  lda #2
        sta LR
        stz LC
@each:  lda LNUM
        clc
        adc LC
        ldy #0
        jsr svdo
        beq @not
        ldx LHD
        lda LKIND
        beq :+
        lda a:4,x
        cmp LGID
        bne @not
:       lda LR
        cmp #2
        beq @yes
        lda a:6,x
        sec
        sbc LS
        beq @not
        bmi @not
@yes:   lda a:6,x
        sta LS
        lda LC
        sta LR
@not:   lda LONE
        beq :+
        lda LKIND
        cmp #3
        beq @only
:       inc LC
        lda LC
        cmp #2
        bne @each
@only:  rts
svload: ENTER
        tsc
        sec
        sbc #LFRAME+1
        tcs
        inc a
        tcd
        lda f:P0
        sta LTAB
        tax
        lda a:0,x
        sta LG
        sta LRAM
        lda a:2,x
        sta LBST
        lda a:4,x
        sta LKPT
        lda a:6,x
        sta LHD
        stz LKIND
        stz LNUM
        stz LONE
        jsr svnew
        lda LR
        cmp #2
        bne :+
        jsl svwipe
        rep #$30
        jmp @end
:       ldx LTAB
        ldy a:14,x
        sep #$20
        sta a:0,y               ; the slot it is in
        rep #$20
        ldy #1
        jsr svdo
        ldx LTAB
        ldy a:8,x
        ldx LHD
        lda a:4,x
        sta a:0,y
        sta LGID
        ldx LTAB
        ldy a:10,x
        ldx LHD
        lda a:6,x
        sta a:0,y
        ldx LTAB
        ldy a:12,x
        ldx LHD
        lda a:8,x
        sta a:0,y
        stz LI
:       lda LI                  ; the settings
        asl a
        clc
        adc LTAB
        tax
        ldy a:18,x
        lda LHD
        clc
        adc LI
        tax
        sep #$20
        lda a:10,x
        sta a:0,y
        rep #$20
        inc LI
        lda LI
        cmp #8
        bne :-
        ldx LG                  ; the clocks
        lda a:GOVER,x
        and #$00FF
        beq :+
        jmp @turns
:
        lda #1
        sta LKIND
        ldx LTAB
        lda a:34,x
        sta LRAM
        stz LI
@clock: lda LI
        ldy #1
        jsr svdo
        beq @next
        ldx LHD
        lda a:4,x
        cmp LGID
        bne @next
        ldy LRAM
        ldx LG
        lda a:6,y
        eor a:GN,x
        and #$00FF
        bne @next
        lda a:0,y
        sec
        sbc a:GLEFT,x
        bpl :+
        lda a:0,y
        sta a:GLEFT,x
        sep #$20
        lda a:4,y
        sta a:GFRAC,x
        rep #$20
        jsr @which
:       lda a:2,y
        sec
        sbc a:GLEFT+2,x
        bpl @next
        lda a:2,y
        sta a:GLEFT+2,x
        sep #$20
        lda a:5,y
        sta a:GFRAC+1,x
        rep #$20
        jsr @which
@next:  inc LI
        lda LI
        cmp #2
        beq @turns
        jmp @clock
@which: phx
        ldx LTAB
        lda a:36,x
        tax
        sep #$20
        lda LI
        sta a:0,x
        rep #$20
        plx
        rts
@turns: stz LI                  ; the plays and simulations
        lda LG
        clc
        adc #GT
        sta LPT
@turn:  ldx LG
        lda a:GN,x
        and #$00FF
        cmp LI
        bne :+
        jmp @end
:       ldx LPT
        lda a:TRANK,x
        and #$00FF
        beq @plays
        lda #2
        sta LKIND
        lda LBST
        sta LRAM
        lda LI
        ldy #1
        jsr svdo
        beq :+
        ldx LHD
        lda a:4,x
        cmp LGID
        beq @plays
:       sep #$20                ; not there: the turn is as if never analyzed
        .a8
        lda #0
        ldx LBST
        sta a:0,x
        ldx LPT
        sta a:TRANK,x
        rep #$20
        .a16
@plays: ldx LG
        lda a:GWATCH,x
        and #$00FF
        sta LONE
        beq :+
        lda LI
        cmp #KEPTS
        bcs @odd
        bra @one
:       lda LI
        lsr a
        bcs @odd
@one:
        lda #3
        sta LKIND
        lda LI
        sta LNUM
        jsr svnew
        lda LR
        cmp #2
        beq :+
        ldx LTAB
        lda LI
        lsr a
        clc
        adc a:16,x
        tax
        sep #$20
        lda LR
        sta a:0,x
        rep #$20
        lda LKPT
        sta LRAM
        lda LI
        clc
        adc LR
        ldy #1
        jsr svdo
:       lda LKPT
        clc
        adc #SVK
        sta LKPT
@odd:   lda LBST
        clc
        adc #SVB
        sta LBST
        lda LPT
        clc
        adc #TSIZE
        sta LPT
        inc LI
        jmp @turn
@end:   tsc
        clc
        adc #LFRAME+1
        tcs
        LEAVE

; ---- start-up
        .a8
        .i8
reset:  sei
        clc
        xce
        jml :+
:       rep #$38
        .a16
        .i16
        lda #$01FF
        tcs
        lda #0
        tcd
        sep #$20
        .a8
        lda #0
        pha
        plb
        lda #$80
        sta a:$2100
        stz a:$4200
        stz a:$420B             ; no transfer may start, not at the start of a line either
        stz a:$420C
        lda #1
        sta a:$420D             ; fast ROM
        ldx #$33
:       stz a:$2100,x           ; everything off, except the screen's own switch
        dex
        bne :-
        stz a:$2107
        lda #$80
        sta a:$2115
        ; work RAM: all zero
        rep #$20
        .a16
        lda #0
        ldx #0
:       sta f:$7E0000,x
        sta f:$7F0000,x
        inx
        inx
        bne :-
        ; the program's data
        ldx #0
:       lda f:$FC8000,x
        sta f:$7E2000,x
        inx
        inx
        cpx #$7800
        bne :-
        ; the map: cell n is tile n, the panel's columns in palette 1
        lda #$3C00
        sta a:$2116
        ldx #0
:       txa
        and #31
        cmp #25
        txa
        bcc :+
        ora #$0400
:       sta a:$2118
        inx
        cpx #1024
        bne :--
        sep #$20
        .a8
        lda #1
        sta a:$2105             ; mode 1
        lda #$3C
        sta a:$2107
        stz a:$210B
        lda #1
        sta a:$212C
        lda #$FF
        sta a:$210E             ; one line up: the first is never shown
        sta a:$210E
        ldx #0
:       stz PAR+DLO,x           ; the whole picture is to be sent
        lda #31
        sta PAR+DHI,x
        inx
        cpx #28
        bne :-
        lda #$81
        sta a:$4200
        lda #$0F
        sta a:$2100
        sep #$30
        .a8
        .i8
        lda #$7E
        pha
        plb
        cli
        jml $FD0104

; ---- every frame: count, pads, the dots while thinking
nmi:    jml :+
:       rep #$38
        .a16
        .i16
        pha
        phx
        phd
        phb
        lda #0
        tcd
        sep #$20
        .a8
        lda #0
        pha
        plb
        lda a:$4210
        lda f:BUSY
        beq @pads
        lda FRAMES              ; three dots, one lit after another
        lsr a
        lsr a
        lsr a
        and #3
        sta f:BUSY+1
        lda #29
        sta a:$2121
        ldx #0
@dot:   txa
        cmp f:BUSY+1
        bcs @dark
        lda #$34
        sta a:$2122
        lda #$67
        sta a:$2122
        bra :+
@dark:  lda #$E7
        sta a:$2122
        lda #$20
        sta a:$2122
:       inx
        cpx #3
        bne @dot
@pads:  lda a:$4212
        and #1
        bne @pads
        rep #$20
        .a16
        lda a:$4218
        sta f:PADS
        ora f:TAPS
        sta f:TAPS
        lda f:FRAMES
        inc a
        sta f:FRAMES
        plb
        pld
        plx
        pla
        rti
irq:    rti


; ---- the leaves of a rack: leaves_c of common/engine.c. P3: 1 to move them for what is unseen, P4: tiles on the rack, P5: the leaves' first bank.
; In bank $7E, shared with C: the tiles, their number and the weights in, the leaves and the best of each size out. D: the unused end of a letter's page.
; Products of a word and a signed byte come from the screen's multiplier. A leave is found by its address; m, times 2 in M2, is the set of tiles left
WLVAL   = $7EF400
WSHIFT  = $7EF500
WPL     = $7EF600       ; addresses by set, low and high
WPH     = $7EF700
WBEST   = $7EF800
WTILE   = $7EF810
WFULL   = $7EF818
WPOOLW  = $7EF820
LV      = $10           ; the 27 leaves with one tile more
LSUM    = $88           ; earlier, where LHT is later: sums by tile not in the set and size, 7 x 6
LV27    = $FA
LWL     = $46           ; the weights' low bytes, signed
LACC    = $62
LPTR    = $66
LP4     = $6A
LM2     = $6E
LN2     = $70
LFULL2  = $72
LT      = $74
LDUP    = $76
LEND    = $78
LHAD    = $7A           ; the set's tiles, times 2, and an end
LHN     = $86           ; weights that need a high byte: how many, times 2; which; it
LHT     = $88
LHW     = $C0
LPOOL   = $F6
LBITS   = $F8
LBNK    = $FC
LROW    = $FE
        .macro ASR                      ; signed half of A
        cmp #$8000
        ror a
        .endmacro
        .macro ADDPROD                  ; from and to 8-bit A
        rep #$20
        .a16
        lda a:$2134
        clc
        adc LACC
        sta LACC
        sep #$20
        .a8
        lda a:$2136
        adc LACC+2
        sta LACC+2
        .endmacro
leaves: ENTER
        lda #$0400
        tcd
        sep #$20
        .a8
        lda #$80
        pha
        plb
        rep #$20
        .a16
        lda f:P3
        sta LPOOL
        lda f:P4
        sta LEND
        lda f:P5
        sta LBNK
        sta f:WPH
        lda f:WFULL
        and #$FF
        asl a
        sta LFULL2
        tax
        lda #0
        sta f:WLVAL,x
        sta f:WPL
        stz LBITS               ; the tile
        lda #2                  ; as many sets end with it as came before, times 2
        sta LT
@tile:  ldx LBITS
        lda f:WTILE,x
        and #$FF
        asl a
        sta LROW
        asl a
        asl a
        adc LROW
        sta LROW
        ldx #0
@set1:  lda SIZE2,x
        cmp #10
        bcs @skip
        adc LROW
        tay
        clc
        lda f:WPL,x
        adc STEPL,y
        sta LPTR
        lda f:WPH,x
        adc STEPH,y
        sta LPTR+2
        stx LM2
        txa
        clc
        adc LT
        tax
        lda LPTR
        sta f:WPL,x
        lda LPTR+2
        sta f:WPH,x
        stx LN2
        sec
        lda LFULL2
        sbc LN2
        tax
        lda [LPTR]
        sta f:WLVAL,x
        ldx LM2
@skip:  inx
        inx
        cpx LT
        bcc @set1
        asl LT
        inc LBITS
        dec LEND
        bne @tile
        lda f:P4
        cmp #7
        beq :+
        jmp best
:       lda #0
        sta f:WLVAL
; the leaves of six, from weights on the sums of those of 1 to 5 in them
        ldx #82
:       stz LSUM,x
        dex
        dex
        bpl :-
        lda #2
        sta LM2
@sum:   ldx LM2
        lda SIZE2,x
        cmp #12
        bcs @snext
        tay
        txa
        lsr a
        sta LBITS
        sec
        lda #254
        sbc LM2
        tax
        lda f:WLVAL,x
        sta LV27
        tyx
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+0,x
        sta LSUM+0,x
:
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+12,x
        sta LSUM+12,x
:
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+24,x
        sta LSUM+24,x
:
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+36,x
        sta LSUM+36,x
:
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+48,x
        sta LSUM+48,x
:
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+60,x
        sta LSUM+60,x
:
        lsr LBITS
        bcs :+
        lda LV27
        clc
        adc LSUM+72,x
        sta LSUM+72,x
:
@snext: lda LM2
        inc a
        inc a
        sta LM2
        cmp #254
        bcc @sum
        lda #2
        sta LM2                 ; lval of all but tile i: 2 << i
        ldx #2                  ; i's sums, size 1
@six:   lda #$FFE8              ; -24
        sta LACC
        lda #$FFFF
        sta LACC+2
        ldy #0
        sep #$20
        .a8
@wt:    lda LSUM,x
        sta a:$211B
        lda LSUM+1,x
        sta a:$211B
        lda W6,y                ; the weight in two halves
        sta a:$211C
        ADDPROD
        lda W6+1,y
        sta a:$211C
        ADDPROD
        inx
        inx
        iny
        iny
        cpy #10
        bcc @wt
        rep #$20
        .a16
        inx
        inx
        phx
        ldx LM2
        lda LACC+1
        sta f:WLVAL,x
        plx
        asl LM2
        lda LM2
        cmp #256
        bcc @six
        lda LPOOL
        bne :+
        jmp best
; the pool shift: first the weights in bytes, and which tiles are the same as the one before
:       stz LHN
        ldx #0
        ldy #0
@w:     lda f:WPOOLW,x
        sta LT
        clc
        adc #$80
        xba                     ; what the signed low byte leaves for the high one
        and #$FF
        beq :+
        pha
        phx
        txa
        ldx LHN
        sta LHT,x
        plx
        pla
        phx
        ldx LHN
        sta LHW,x
        inx
        inx
        stx LHN
        plx
:       sep #$20
        .a8
        lda LT
        sta a:LWL+$0400,y
        rep #$20
        .a16
        inx
        inx
        iny
        cpy #27
        bcc @w
        stz LDUP
        ldx #5
@dup:   lda f:WTILE,x           ; two tiles
        xba
        eor f:WTILE,x
        and #$FF
        bne :+
        inc LDUP
:       asl LDUP
        dex
        bpl @dup
        stz LM2
set:    ldx LM2
        lda SIZE2,x
        sta LN2
        cmp #10
        bcc :+
        beq @five
        jmp next
@five:  jmp five
:       txa                     ; with the second of two the same but not the first: as the other way round
        eor #$FFFF
        sta LT
        txa
        lsr a
        sta LBITS
        and LT
        and LDUP
        beq :+
        jmp same
:       ldx LN2                 ; the place with a tile before them all
        lda LOFFL+2,x
        sta LPTR
        lda LOFFH+2,x
        clc
        adc LBNK
        sta LPTR+2
        ldx #0
        ldy #0
        lda #54
        sta LROW
        bra @more
@have:  lsr LBITS
        bcc @no
        lda f:WTILE,x
        and #$FF
        asl a
        sta a:LHAD+$0400,y
        phy
        clc
        adc LROW
        tay
        clc
        lda LPTR
        adc TRIL,y
        sta LPTR
        lda LPTR+2
        adc TRIH,y
        sta LPTR+2
        lda LROW
        adc #54
        sta LROW
        ply
        iny
        iny
@no:    inx
@more:  lda LBITS
        bne @have
        lda #52
        sta a:LHAD+$0400,y
        ldx #0                  ; the new tile, times 2
        lda LHAD+0
        sta LEND
        bra :++
:       ldy TRIL+0,x
        lda [LPTR],y
        sta LV,x
        inx
        inx
:       cpx LEND
        bcc :--
        beq :--
        lda LN2
        cmp #0
        bne :+
        jmp @mul
:       ldy LHAD+0            ; one more of the set is before the new tile
        clc
        lda LPTR
        adc TRIL+0,y
        sta LPTR
        lda LPTR+2
        adc TRIH+0,y
        sta LPTR+2
        sec
        lda LPTR
        sbc TRIL+54,y
        sta LPTR
        lda LPTR+2
        sbc TRIH+54,y
        sta LPTR+2
        lda LHAD+2
        sta LEND
        bra :++
:       ldy TRIL+54,x
        lda [LPTR],y
        sta LV,x
        inx
        inx
:       cpx LEND
        bcc :--
        beq :--
        lda LN2
        cmp #2
        bne :+
        jmp @mul
:       ldy LHAD+2            ; one more of the set is before the new tile
        clc
        lda LPTR
        adc TRIL+54,y
        sta LPTR
        lda LPTR+2
        adc TRIH+54,y
        sta LPTR+2
        sec
        lda LPTR
        sbc TRIL+108,y
        sta LPTR
        lda LPTR+2
        sbc TRIH+108,y
        sta LPTR+2
        lda LHAD+4
        sta LEND
        bra :++
:       ldy TRIL+108,x
        lda [LPTR],y
        sta LV,x
        inx
        inx
:       cpx LEND
        bcc :--
        beq :--
        lda LN2
        cmp #4
        bne :+
        jmp @mul
:       ldy LHAD+4            ; one more of the set is before the new tile
        clc
        lda LPTR
        adc TRIL+108,y
        sta LPTR
        lda LPTR+2
        adc TRIH+108,y
        sta LPTR+2
        sec
        lda LPTR
        sbc TRIL+162,y
        sta LPTR
        lda LPTR+2
        sbc TRIH+162,y
        sta LPTR+2
        lda LHAD+6
        sta LEND
        bra :++
:       ldy TRIL+162,x
        lda [LPTR],y
        sta LV,x
        inx
        inx
:       cpx LEND
        bcc :--
        beq :--
        lda LN2
        cmp #6
        bne :+
        jmp @mul
:       ldy LHAD+6            ; one more of the set is before the new tile
        clc
        lda LPTR
        adc TRIL+162,y
        sta LPTR
        lda LPTR+2
        adc TRIH+162,y
        sta LPTR+2
        sec
        lda LPTR
        sbc TRIL+216,y
        sta LPTR
        lda LPTR+2
        sbc TRIH+216,y
        sta LPTR+2
        bra @t4
:       clc
        lda LPTR
        adc TRIL+216,x
        sta LP4
        lda LPTR+2
        adc TRIH+216,x
        sta LP4+2
        lda [LP4]
        sta LV,x
        inx
        inx
@t4:    cpx #54
        bcc :-
@mul:   stz LACC
        stz LACC+1
        sep #$20
        .a8
        .repeat 27, I
        lda LV+2*I
        sta a:$211B
        lda LV+2*I+1
        sta a:$211B
        lda LWL+I
        sta a:$211C
        ADDPROD
        .endrepeat
        ldy LHN
        beq @done
@high:  dey
        dey
        ldx a:LHT+$0400,y
        lda LV,x
        sta a:$211B
        lda LV+1,x
        sta a:$211B
        tyx
        lda LHW,x
        sta a:$211C
        rep #$20
        .a16
        lda a:$2134
        clc
        adc LACC+1
        sta LACC+1
        sep #$20
        .a8
        tyx
        bne @high
@done:  rep #$20
        .a16
        lda LACC+1
        ASR
        ASR
put:    ldx LM2
        sta f:WSHIFT,x
        sta LT
        lda LN2                 ; 7 less the size, times
        lsr a
        eor #$FFFF
        clc
        adc #8
        tay
        lda #0
        clc
:       adc LT
        clc
        dey
        bne :-
add:    sta LT                  ; to the leave
        sec
        lda #254
        sbc LM2
        tax
        lda f:WLVAL,x
        clc
        adc LT
        sta f:WLVAL,x
next:
        inc LM2
        inc LM2
        lda LM2
        cmp #254
        bcs best
        jmp set
same:   sta LT                  ; the tiles to put back by one: the first of them
        eor #$FFFF
        inc a
        and LT
        sta LT
        lsr a
        eor LT
        asl a
        eor LM2
        tax
        lda f:WSHIFT,x
        jmp put
five:   stz LACC                ; from its leaves of four
        lda #128
        sta LT
:       lda LM2
        and LT
        beq :+
        eor LM2
        tax
        lda f:WSHIFT,x
        clc
        adc LACC
        sta LACC
:       lsr LT
        lda LT
        cmp #2
        bcs :--
        lda LACC                ; x 13 / 32
        asl a
        asl a
        sta LT
        asl a
        clc
        adc LT
        clc
        adc LACC
        ASR
        ASR
        ASR
        ASR
        ASR
        jmp add
; the best of each size
best:   ldx #14
        lda #$8300              ; -32000
:       sta f:WBEST,x
        dex
        dex
        bpl :-
        lda #12                 ; sizes up to 5, or 6 of 7; times 2
        sta LEND
        lda f:P4
        cmp #7
        bne :+
        inc LEND
        inc LEND
:       lda LFULL2
        sta LM2
        ldy #0
@b:     ldx LM2
        lda f:WLVAL,x
        sta LT
        lda SIZE2,y
        cmp LEND
        bcs @worse
        tax
        lda LT
        sec
        sbc f:WBEST,x
        bvc :+
        eor #$8000
:       bmi @worse
        lda LT
        sta f:WBEST,x
@worse: iny
        iny
        dec LM2
        dec LM2
        bpl @b
        LEAVE
        .a16
        .i16
W6:     .lobytes -5, 0, -90, 0, 80, 79, -104, -103, 120, 119
SIZE2:
        .word 0, 2, 2, 4, 2, 4, 4, 6, 2, 4, 4, 6, 4, 6, 6, 8, 2, 4, 4, 6, 4, 6, 6, 8, 4, 6, 6, 8, 6, 8, 8, 10
        .word 2, 4, 4, 6, 4, 6, 6, 8, 4, 6, 6, 8, 6, 8, 8, 10, 4, 6, 6, 8, 6, 8, 8, 10, 6, 8, 8, 10, 8, 10, 10, 12
        .word 2, 4, 4, 6, 4, 6, 6, 8, 4, 6, 6, 8, 6, 8, 8, 10, 4, 6, 6, 8, 6, 8, 8, 10, 6, 8, 8, 10, 8, 10, 10, 12
        .word 4, 6, 6, 8, 6, 8, 8, 10, 6, 8, 8, 10, 8, 10, 10, 12, 6, 8, 8, 10, 8, 10, 10, 12, 8, 10, 10, 12, 10, 12, 12, 14
STEPL:
        .word 0, 54, 756, 7308, 54810, 2, 56, 758, 7310, 54812, 4, 60, 764, 7318, 54822, 6, 66, 776, 7338, 54852
        .word 8, 74, 796, 7378, 54922, 10, 84, 826, 7448, 55062, 12, 96, 868, 7560, 55314, 14, 110, 924, 7728, 55734
        .word 16, 126, 996, 7968, 56394, 18, 144, 1086, 8298, 57384, 20, 164, 1196, 8738, 58814, 22, 186, 1328, 9310, 60816
        .word 24, 210, 1484, 10038, 63546, 26, 236, 1666, 10948, 1650, 28, 264, 1876, 12068, 6410, 30, 294, 2116, 13428, 12530
        .word 32, 326, 2388, 15060, 20282, 34, 360, 2694, 16998, 29972, 36, 396, 3036, 19278, 41942, 38, 434, 3416, 21938, 56572
        .word 40, 474, 3836, 25018, 8746, 42, 516, 4298, 28560, 29998, 44, 560, 4804, 32608, 55298, 46, 606, 5356, 37208, 19662
        .word 48, 654, 5956, 42408, 54762, 50, 704, 6606, 48258, 30176, 52, 756, 7308, 54810, 12142
STEPH:
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1
        .word 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 3
        .word 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0, 0, 0, 0, 5
LOFFL:
        .word 0, 0, 54, 810, 8118, 62928
LOFFH:
        .word 0, 0, 0, 0, 0, 0
TRIL:
        .word 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52
        .word 0, 2, 6, 12, 20, 30, 42, 56, 72, 90, 110, 132, 156, 182, 210, 240, 272, 306, 342, 380, 420, 462, 506, 552, 600, 650, 702
        .word 0, 2, 8, 20, 40, 70, 112, 168, 240, 330, 440, 572, 728, 910, 1120, 1360, 1632, 1938, 2280, 2660, 3080, 3542, 4048, 4600, 5200, 5850, 6552
        .word 0, 2, 10, 30, 70, 140, 252, 420, 660, 990, 1430, 2002, 2730, 3640, 4760, 6120, 7752, 9690, 11970, 14630, 17710, 21252, 25300, 29900, 35100, 40950, 47502
        .word 0, 2, 12, 42, 112, 252, 504, 924, 1584, 2574, 4004, 6006, 8736, 12376, 17136, 23256, 31008, 40698, 52668, 1762, 19472, 40724, 488, 30388, 65488, 40902, 22868
TRIH:
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 4

        .segment "HEADER"
        .byte "MAGPIE CROSSWORD     "
        .byte $31, $02, $0C, $05, $01, $00, $00        ; fast HiROM, ROM + RAM + battery, 4 MB, 32 KB
        .word $FFFF, $0000
        .word 0, 0, .loword(irq), .loword(irq), .loword(irq), .loword(nmi), 0, .loword(irq)
        .word 0, 0, .loword(irq), 0, .loword(irq), .loword(irq), .loword(reset), .loword(irq)
