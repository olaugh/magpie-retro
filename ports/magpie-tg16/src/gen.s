; The search (search_n.h says what it does), in one bank at $C000. From magpie-nes/engine. Nothing here calls the compiler's code but e_place, for the rated players.
; Zero page and internal RAM: eng.inc. While it runs all of the zero page but $90-$AF is its own
        .setcpu "huc6280"
        .macpack longbranch
        .include "map.inc"
        .include "eng.inc"
place_c = PLACEC                        ; bank 127: nerf_place on the play in Q; the new thresh in A (low), X
        .segment "E1"
        .export hit, run, start1
        .export BONUS1 := BONUS, LMROW1 := LMROW

; ---------------------------------------------------------------- the walk
; c the square, av the tiles left, bank SB,c and page SPG,c of the list; X = c at sq, and lo the list's place in its page
sq:     lda av
        and SQM,x
        beq nofit
        ora #$80
        sta sav
        ldy lo
        jmp Z+scan
nofit:  lda TL,x
        and #$1F
        bne ontile
ret:    ldx c
ret1:   cpx base
        beq out
        dex
        lda SM,x
        beq ret1                        ; a tile of the board: further back
        cpx limp
        bcs ret1                        ; nothing here is enough any more
        cmp #$C0                        ; the last arc, and no blank to try with it
        beq ret1
        sta m
        lda SW,x
        sta arcb
        ldy SY,x
        sty dn
        lda AVS,x
        sta av
        lda SB,x
        tam W8
        lda SPG,x
        sta spage
        stx c
        lda av
        and SQM,x
        ora #$80
        sta sav
        lda m
        and blk
        bne blank
        lda m
        bmi ret1
        iny
        jmp Z+scan
out:    rts
; the board's tile: its arc has to be in the list
ontile: sta b
        lda SPG,x
        sta p+1
        ldy lo
:       lda (p),y
        and #$1F
        cmp b
        beq tfound
        lda (p),y
        bmi ret
        iny
        bne :-
tfound: lda (p),y
        sta arcb
        sty dn
        lda AA,x
        sta AA+1,x
        lda BB,x
        sta BB+1,x
        lda #0
        sta SM,x
        ldy av
        sty AVS,x
        lda arcb
        and EW,x
        beq :+
        cpy full                        ; no tile laid yet
        beq :+
        jsr word
        ldx c
:       cpx lim
        jcs ret
        jmp child
; the same arc again with a blank as its letter
blank:  lda m
        and blk
        tay
        lda LOW,y
        sta b
        lda m
        and #$80
        ora #$40
        sta m
        lda BW,x
        beq bfits
        lda arcb                        ; T does not know what the crossed square takes
        and #$1F
        tay
        lda C4,x
        ora BYTE,y
        tax
        lda SETS,x
        ldx c
        and BITS,y
        jeq aft2
bfits:  lda AA,x
        sta AA+1,x
        lda BB,x
        sta BB+1,x
        jmp laid
; an arc that fits. A: the tiles it could be, and bit 7; X the arc; Y its place
hit:    stx arcb
        sty dn
        ldx c
        sta m
        and nblk
        jeq norl
        tay
        lda LOW,y
        sta b
        lda arcb
        and #$1F
        ora LM,x
        tay
        lda PTS,y
        ldy BW,x
        jne cross
        clc
        adc AA,x
        sta AA+1,x
        lda BB,x
        sta BB+1,x
laid:   lda av
        sta AVS,x
        eor b
        sta av
        lda arcb
        and EW,x
        beq noword
        jsr word
        ldx c
noword: cpx lim
        bcs nodown
; can anything further on be enough?
        ldy AA+1,x
        ldx av
        lda (mt),y
        clc
        adc MFL,x
        sta e
        lda (mth),y
        adc MFH,x
        sta e+1
        ldx c
        lda NDL,x
        cmp e
        lda NDH,x
        sbc e+1
        bpl all7
down:   lda m
        and blm
        ora #$40
        sta SM,x
        ldy dn
        sty SY,x
        lda arcb
        sta SW,x
        jmp child
norl:   lda m
        and blk
        beq :+
        jmp blank
:       jmp ret
; no word further on that keeps a tile is; one that lays them all?
all7:   ldy av
        lda CNT,y
        cmp FO,x
        beq :+
        bcs nodown
:       ldy AA+1,x
        lda (mt),y
        clc
        adc FINL
        sta e
        lda (mth),y
        adc FINH
        sta e+1
        lda NDL,x
        cmp e
        lda NDH,x
        sbc e+1
        bmi down
nodown: lda AVS,x
        sta av
        lda m
        and blk
        jne blank
aft2:   lda m
        bmi jret
        ldy dn
        iny
        jmp Z+scan
jret:   jmp ret
cross:  sta v
        clc
        adc AA,x
        sta AA+1,x
        lda v
        dey
        beq :+
        asl
        dey
        beq :+
        adc v                           ; carry clear: points are small
:       clc
        adc BB,x
        sta BB+1,x
        jmp laid
; to the child of the arc at dn, arcb in the list of square x
child:  lda SPG,x
        ora #$20
        sta p+1
        ldy dn
        lda SB,x
        clc
        adc #2*PB
        tam WA
        lda (p),y
        beq none                        ; no list but the first is in page 0
        sta t
        lda SB,x
        adc #PB
        tam WA
        lda (p),y
        sta lo
        lda SB,x
        bbs6 arcb, far
        and #$38
near:   ldy t
        ora BK,y
        inx
        stx c
        sta SB,x
        tam W8
        lda PG,y
        sta SPG,x
        sta spage
        jmp sq
far:    and #$18                        ; the next region; after the last the first
        tay
        lda NEXTR,y
        bra near
none:   lda SM,x
        beq jret                        ; a tile of the board
        jmp nodown
; ---- a word ends at x: is it enough? Clobbers all; the multiplier keeps w8t
word:   lda W8S,x
        sta mw+1
        inc a
        sta mwh+1
        ldy AA+1,x
        ldx av
        lda (mw),y
        clc
        adc FINL,x
        sta e
        lda (mwh),y
        adc FINH,x
        sta e+1
        ldx c
        ldy BB+1,x
        beq :+
        lda X8L,y
        clc
        adc e
        sta e
        lda X8H,y
        adc e+1
        sta e+1
:       lda THL,x
        cmp e
        lda THH,x
        sbc e+1
        bmi record
        rts

; ---------------------------------------------------------------- a play that is enough. x its last square, e its value but for CEL, CEH
record: stx i0
        ldy av
        lda full
        eor av
        tay
        lda CNT,y
        sta Q+7
        cmp #1
        bne rok
        lda D
        beq rok
        ldy first                       ; one tile laid, down, and a word across it: it was found across
:       cpy base                        ; its square: one of the beginning's, or the first that is no tile of the board
        bcc isit
        lda SQM,y
        beq :+
isit:   lda TL,y
        bmi rno
        bpl rok
:       iny
        bne :--
rno:    rts
rok:    lda e
        clc
        adc CEL,x
        sta Q
        lda e+1
        adc CEH,x
        sta Q+1
        ldy av                          ; score: without the leave, eighths to points
        sec
        lda Q
        sbc FINL,y
        sta t
        lda Q+1
        sbc FINH,y
        lsr
        ror t
        lsr
        ror t
        lsr
        ror t
        sta Q+3
        lda t
        sta Q+2
        lda Q+7
        cmp #7
        bne :+
        lda Q+2
        clc
        adc #50
        sta Q+2
        bcc :+
        inc Q+3
:       lda line
        ora first
        ldy D
        sty Q+5
        beq :+
        jsr swapa
:       sta Q+4
        txa
        sec
        sbc first
        sta i1
        clc
        adc #1
        sta Q+6
; its tiles: the beginning's, then by what was taken
        jsr stack
        ldy first
        ldx #0
rt:     cpy base
        bcs :+
        lda STK,x
        jmp rt3
:       lda SQM,y
        beq rt3                         ; a tile of the board: 0
        cpy c                           ; the last tile is not in SW yet
        lda arcb
        bcs :+
        lda Z+SW,y
:       and #$1F
        sta t
        cpy c
        lda av
        bcs :+
        lda Z+AVS+1,y
:       eor Z+AVS,y
        and blk
        beq :+
        lda t
        ora #$80
        bne rt3
:       lda t
rt3:    cmp sub                         ; a blank as one letter for want of time
        beq :+
        cmp sub+1
        bne rt4
:       tay
        beq rt5
        ora #$80
rt5:    sta Q+8,x
        txa
        clc
        adc first
        tay
        jmp rt6
rt4:    sta Q+8,x
rt6:    iny
        inx
        cpx Q+6
        bcc rt
        lda #0
:       cpx #16
        bcs :+
        sta Q+8,x
        inx
        bne :-
:       lda onb
        bne rput
; vowels beside double letters on the first play: 6 eighths each
        ldx #0
        ldy first
ov:     cpy #2
        beq ov1
        cpy #6
        beq ov1
        cpy #8
        beq ov1
        cpy #12
        bne ov2
ov1:    lda Q+8,x
        and #$1F
        sty t
        tay
        lda VOWEL,y
        ldy t
        cmp #1
        bcc ov2
        lda Q
        sbc #6
        sta Q
        bcs ov2
        dec Q+1
ov2:    iny
        inx
        cpx Q+6
        bcc ov
        lda thresh
        cmp Q
        lda thresh+1
        sbc Q+1
        bvc :+
        eor #$80
:       bpl rend
rput:   lda nerf
        beq :+
        ldx #E1BANK
        jsr place_c
        sta thresh
        stx thresh+1
        lda ntop_
        sta ntop
        jmp rthr
:       jsr place
rthr:   lda stopped                     ; time is up, and now there is a play
        bne rstop
        jsr lower
        beq rend
        jsr needs
rend:   ldx i0
        cpx limp
        bcs :+
        rts
:       pla                             ; nothing here is enough any more: not back to where the word was found, but a square back
        pla
        jmp ret1
rstop:  lda #0
        sta lim
        sta limp
        beq rend
swapa:  sta t
        asl
        asl
        asl
        asl
        sta i2
        lda t
        lsr
        lsr
        lsr
        lsr
        ora i2
        rts
; lim down to the last square whose bound is over thresh. Z when there is none
lower:  ldx limp
        beq lowr
:       dex
        lda thresh
        cmp EL,x
        lda thresh+1
        sbc EH,x
        bvc *+4
        eor #$80
        bmi :+                          ; the bound is more
        cpx first
        bne :-
        ldx #0
        stx lim
        stx limp
lowr:   rts
:       stx lim
        inx
        stx limp
        rts                             ; Z clear: x is 1 or more
; what every square asks for, from thresh and lim
needs:  lda thresh
        sta thr
        lda thresh+1
        sta thr+1
        bpl :+
        cmp #$F8                        ; below -2048: that
        bcs :+
        lda #0
        sta thr
        lda #$F8
        sta thr+1
:       ldx lim
ndt:    lda thr
        sec
        sbc CEL,x
        sta THL,x
        lda thr+1
        sbc CEH,x
        sta THH,x
        cpx first
        beq :+
        dex
        jmp ndt
:       ldx lim
        lda W8S,x
        sta w8t
        sta mt+1
        inc a
        sta mth+1
        lda thr
        sec
        sbc G8L,x
        sta i4
        lda thr+1
        sbc G8H,x
        sta i5
; back from lim: the best that the squares after x can hold
        lda #0
        sta i1
        sta n2
        sta n3
        sta i2                          ; tiles on open squares
        sta q0
nd2:    cpx first
        beq nd9
        lda TL,x
        beq ndfree
        bpl ndnext                      ; a tile: in G8 already
        inc i1
        lda q0
        clc
        adc PT,x
        sta q0
        jmp ndnext
ndfree: inc i1
        ldy i2
        inc i2
        lda q0
        clc
        adc DESC,y
        ldy BO,x
        beq :+
        cpy #3
        bcs :+
        ldy n2
        inc n2
        adc DESC,y
        ldy BO,x
        cpy #2
        bne :+
        ldy n3
        inc n3
        clc
        adc DESC,y
:       sta q0
ndnext: dex
        lda i1
        sta FO,x
        ldy q0
        lda i4
        sec
        sbc (mt),y
        sta NDL,x
        lda i5
        sbc (mth),y
        sta NDH,x
        jmp nd2
nd9:    rts

        .include "place.s"
        .include "gen2.s"
; ---------------------------------------------------------------- the line from video RAM
loadrow: lda line
        sta bol+1
        sta bol+8
        lsr
        lsr
        lsr
        lsr
        ldx D
        beq :+
        clc
        adc #15
:       tax
        VREAD {RWL,x}, {RWH,x}
        tai $0002, TL, 96
        jsr bol                         ; the bonuses and the rows of PTS
        lda blk
        beq lrow4
; the letters that fit, for the blank
        lda line
        asl
        tax
        lda D
        rol
        clc
        adc #>VCRS
        tay
        st0 #1
        stx VL
        sty VH
        st0 #2
        tai $0002, SETS, 60
lrow4:  rts
RWL:    .repeat 30, I
        .byte <(VROW+48*I)
        .endrepeat
RWH:    .repeat 30, I
        .byte >(VROW+48*I)
        .endrepeat
        .include "ends.s"
endsf:  ENDS 1
; ---------------------------------------------------------------- the search, once set.s has made all ready
; the best bounds first
run:    lda #255
        sta curln
        sta i7                          ; the list
rn1:    VREAD i7, {#>VSH}
        ldx VL
        cpx #255
        beq rn3
rn2:    lda stopped
        bne srend
        stx snx
        txa
        asl
        tax
        lda #>VST
        adc #0
        tay
        st0 #1
        stx VL
        sty VH
        st0 #2
        lda VL
        sta ssq
        ldx snx
        lda VH
        sta snx
        lda thresh
        cmp VL
        lda thresh+1
        sbc VH
        bvc :+
        eor #$80
:       bpl :+
        lda i7
        pha
        jsr start
        pla
        sta i7
:       ldx snx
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
srend:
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
        .byte (I & 31) | $40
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
BYTE:   .byte 0,0,0,0,0,0,0,0, 1,1,1,1,1,1,1,1, 2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3
C4:     .byte 0,4,8,12,16,20,24,28,32,36,40,44,48,52,56,60
VOWEL:  .byte 0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0
; the pages for twice and three times a multiplier: 1 2 3 4 6 9 18 27, no others can be
MDBL:   .byte MULP+2, 0, MULP+6, 0, MULP+8, 0, MULP+14, 0, MULP+14, 0, MULP+12, 0, MULP+14, 0, MULP+14, 0
MTRP:   .byte MULP+4, 0, MULP+8, 0, MULP+10, 0, MULP+14, 0, MULP+12, 0, MULP+14, 0, MULP+14, 0, MULP+14, 0
BW8:    .byte MULP, MULP, MULP, MULP+2, MULP+4
NEXTR:  .repeat 24, I
        .byte NWB | (((I >> 3) + 1) .mod REGS) * 8
        .endrepeat
        .include "switch.s"
        .segment "SW1"
        SWITCH torun, tostart
