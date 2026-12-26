; The search (search_n.h says what it does), in one bank at $C000. Nothing here calls the compiler's code but e_place, for the rated players.
; Zero page and internal RAM: eng.inc. While it runs all of the zero page but $90-$AF is its own
        .setcpu "6502"
        .macpack longbranch
        .include "map.inc"
        .include "eng.inc"
place_c = PLACEC                        ; bank 127: nerf_place on the play in Q; the new thresh in A (low), X
        .segment "E1"
        .export hit, fhit, fblkend, run, start1

; ---------------------------------------------------------------- the walk
; c the square, av the tiles left, bank SB,c and page SPG,c of the list; X = c at sq, and lo the list's place in its page
sq:     lda av
        and SQM,x
        beq nofit
        ora #$80
        sta sav
        ldy lo
        jmp scan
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
        sta W8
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
        jmp scan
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
        lda BYTE,y
        ora c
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
        lda AA+1,x
        sta MA
        ldy av
        lda MA
        clc
        adc MFL,y
        sta e
        lda MB
        adc MFH,y
        sta e+1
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
all7:   lda CNT,y
        cmp FO,x
        beq :+
        bcs nodown
:       lda MA
        clc
        adc FINL
        sta e
        lda MB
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
        jmp scan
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
        sta WA
        lda (p),y
        beq none                        ; no list but the first is in page 0
        sta t
        lda SB,x
        adc #PB
        sta WA
        lda (p),y
        sta lo
        bit arcb
        bvs far
        lda SB,x
        and #$98
near:   ldy t
        ora BK,y
        inx
        stx c
        sta SB,x
        sta W8
        lda PG,y
        sta SPG,x
        sta spage
        jmp sq
far:    lda SB,x                        ; the next region; after the last the first
        and #$18
        tay
        lda NEXTR,y
        bne near
none:   lda SM,x
        beq jret                        ; a tile of the board
        jmp nodown
; ---- a word ends at x: is it enough? Clobbers all; the multiplier keeps w8t
word:   lda AA+1,x
        sta MA
        lda W8S,x
        sta MB
        ldy av
        lda MA
        clc
        adc FINL,y
        sta e
        lda MB
        adc FINH,y
        sta e+1
        lda w8t
        sta MB
        lda BB+1,x
        beq :+
        tay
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
        lda SW,y
:       and #$1F
        sta t
        cpy c
        lda av
        bcs :+
        lda AVS+1,y
:       eor AVS,y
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
        ldx #$80 | E1BANK
        jsr place_c
        sta thresh
        stx thresh+1
        RAMB 0
        lda ntop_
        sta ntop
        jsr prest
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
        sta MB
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
        lda q0
        sta MA
        lda i4
        sec
        sbc MA
        sta NDL,x
        lda i5
        sbc MB
        sta NDH,x
        jmp nd2
nd9:    rts

        .include "place.s"
        .include "gen2.s"
        .include "gen3.s"
