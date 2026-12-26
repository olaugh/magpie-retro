; Bank E3BANK: what comes before a search: the rack made ready, the lines of the board, the bounds of every square a word may start on, sorted; and the exchanges. Then the search in E1BANK
        .setcpu "6502"
        .macpack longbranch
        .include "map.inc"
        .include "eng.inc"
place_c = PLACEC
        .import hit, fhit, fblkend, run, start1
        .segment "E3"
        jmp e_search                    ; $C000
        jmp e_exch                      ; $C003
        .include "ends.s"
endsq:  ENDS 0
; ---------------------------------------------------------------- a line. line, D: its squares into TL .. BO; carry if there is anything to join
lptr:   lda line                        ; pointers to the line in the boards of bank 0
        sta q2
        sta q3
        lda #>let_
        clc
        adc D
        sta q2+1
        lda #>csc_
        clc
        adc D
        sta q3+1
        rts
mkline: jsr lptr
        RAMB 0
        lda #0
        sta any
        ldy #14
ml1:    lda (q2),y
        beq ml3
        tax
        and #$1F
        sta TL,y
        lda #0                          ; a blank there
        cpx #$80
        bcs :+
        lda POINTS,x
:       sta PT,y
        lda #0
        sta SQM,y
        inc any
        bne ml5
ml3:    lda (q3),y
        cmp #255
        beq ml4
        sta SETS,y                      ; for now: the points of the word across
        lda #$80
        sta TL,y
        inc any
        bne ml5
ml4:    lda #0
        sta TL,y
        sta PT,y
        lda full
        sta SQM,y
ml5:    dey
        bpl ml1
        lda any
        bne :+
        lda onb
        beq :+                          ; the first play: this line it is
        clc
        rts
:       RAMB 5
        lda D                           ; the planes of letters for this direction
        clc
        adc #>crs_
        sta q4+1
        adc #2
        sta q5+1
        adc #2
        sta q6+1
        adc #2
        sta q7+1
        ldx #14
ml6:    txa
        ora line
        tay
        lda BONUS,y
        sta BO,x
        lda TL,x
        bmi :+
        lda #0
        sta BW,x
        jmp ml9
; a word crosses here: which tiles fit
:       ldy BO,x
        lda BWB,y
        sta BW,x
        txa
        ora line
        tay
        stx c
        lda #0
        sta m
        ldx nrack
ml7:    dex
        bmi ml8
        stx i0
        lda rl,x
        beq mlb
        tax
        lda BITS,x
        cpx #16
        bcs :++
        cpx #8
        bcs :+
        and (q4),y
        jmp mlt
:       and (q5),y
        jmp mlt
:       cpx #24
        bcs :+
        and (q6),y
        jmp mlt
:       and (q7),y
mlt:    beq :+
        ldx i0
        lda BITS,x
        ora m
        sta m
:       ldx i0
        jmp ml7
mlb:    lda (q4),y                      ; a blank: if anything does
        ora (q5),y
        ora (q6),y
        ora (q7),y
        jmp mlt
ml8:    ldx c
        lda m
        sta SQM,x
        tay
        lda maxpt,y
        ldy BO,x
        beq :+
        cpy #2
        beq :++
        bcs :+
        asl
        bcc :+                          ; always
:       sta PT,x
        jmp :++
:       sta t
        asl
        adc t
        sta PT,x
:       clc
        adc SETS,x
        sta MA
        lda BW8,y
        sta MB
        lda MA
        sta B8L,x
        lda MB
        sta B8H,x
ml9:    dex
        jpl ml6
        sec
        rts
; the line kept in bank 5
savrow: RAMB 5
        lda line
        sta q2
        sta q3
        sta q4
        sta q5
        sta q6
        sta q7
        lda D
        clc
        adc #>rTL
        sta q2+1
        adc #2
        sta q3+1
        adc #2
        sta q4+1
        adc #2
        sta q5+1
        adc #2
        sta q6+1
        lda D
        adc #>rBW
        sta q7+1
        ldy #14
:       lda TL,y
        sta (q2),y
        lda SQM,y
        sta (q3),y
        lda PT,y
        sta (q4),y
        lda B8L,y
        sta (q5),y
        lda B8H,y
        sta (q6),y
        lda BW,y
        sta (q7),y
        dey
        bpl :-
        jmp q0s
; pointers that others want to begin at 0
q0s:    lda #0
        sta q2
        sta q3
        sta q4
        sta q5
        sta q6
        sta q7
        rts

; ---------------------------------------------------------------- the search
e_search:
        jsr zpout
        jsr turn
        lda onb
        bne sr1
        lda #7                          ; the first play: across, through the centre
        sta cen
        lda #0
        sta D
        lda #$70
        sta line
        jsr mkline
        lda #8
        jsr linest
        dec nd1                         ; 0 - 1: none is down
sr9:    jsr q0s                         ; mkline leaves a line in them
        jmp torun
sr1:    lda #255
        sta cen
        lda #0
        sta D
sr2:    lda #0
sr3:    sta line
        jsr mkline
        bcc :+
        lda #15
        jsr linest
:       lda stopped
        bne sr9
        lda line
        clc
        adc #$10
        cmp #$F0
        bcc sr3
        lda D
        bne sr9
        inc D
        lda nst
        sta nd1
        jmp sr2
; the starts of the line in TL ..: those worth it into the lists. A: squares to look at
nj      = i1                    ; one more than the next square where a word may join, 0 not looked for
linest: sta i3
        lda nst
        sta i7
        lda #0
        sta nj
        tax
ls1:    stx first
        cpx nj
        bcc ls3
        txa                             ; the next one
        tay
:       lda TL,y
        bne ls2
        cpy cen
        beq ls2
        iny
        cpy #15
        bcc :-
        jcs lsend                       ; none: no word from here on
ls2:    iny
        sty nj
ls3:    txa                             ; too few tiles to reach it: from where they do
        clc
        adc nrack
        adc #1
        cmp nj
        bcs :+
        lda nj
        sbc nrack                       ; carry clear: 1 less
        tax
        stx first
:       txa
        beq :+
        lda TL-1,x
        and #$1F
        bne ls9
:       jsr endsq
        lda thresh
        cmp i4
        lda thresh+1
        sbc i5
        bvc :+
        eor #$80
:       bpl ls9
        ldy nst
        cpy #255
        bcs lsnow
        inc nst
        RAMB 5
        lda first
        ora line
        sta stsq,y
        lda i4
        sta stbl,y
        lda i5
        sta stbh,y
        ldx #0                          ; the list: bound / 16, 0 to 255
        cmp #0
        bmi ls4
        ldx #255
        cmp #16
        bcs ls4
        sta t
        lda i4
        lsr t
        ror
        lsr t
        ror
        lsr t
        ror
        lsr t
        ror
        tax
ls4:    lda sthead,x
        sta stnext,y
        tya
        sta sthead,x
ls9:    ldx first
        inx
        cpx i3
        jcc ls1
lsend:  lda nst
        cmp i7
        beq :+
        jmp savrow
:       rts
lsnow:  jsr savrow                      ; the lists are full: at once. It leaves q2 to q7 as the walk wants them
        lda i3
        pha
        lda #255
        sta curln
        jsr tostart
        lda #255
        sta curln
        pla
        sta i3
        lda #0
        sta nj
        sta i7
        jmp ls9
; what the rack is, for the search
turn:   lda #$80
        ldx #0
:       sta T+128,x
        inx
        bpl :-
        lda #0
        sta stopped
:       sta T-128,x
        inx
        bne :-
        sta p
        sta blk
        sta nst
        sta fullup
        sta levels
        sta nd1
        sta TL+15
        jsr q0s
        lda nrack_
        sta nrack
        lda full_
        sta full
        lda wanted_
        sta wanted
        lda nerf_
        sta nerf
        lda ntop_
        sta ntop
        lda onboard_
        sta onb
        lda sub_
        sta sub
        lda sub_+1
        sta sub+1
        lda thresh_
        sta thresh
        lda thresh_+1
        sta thresh+1
        lda cutkeys_
        sta cutkey
        ldy limit_+1                    ; none: 18 minutes
        lda limit_
        bne :+
        cpy #0
        bne :+
        dey
        lda #255
:       sta left
        sty left+1
; points of the letters, once, twice, three times
        ldx #26
tn1:    lda POINTS,x
        cpx sub
        beq :+
        cpx sub+1
        bne :++
:       lda #0
:       sta PTS,x
        asl
        sta PTS+32,x
        adc POINTS,x
        cpx sub
        beq :+
        cpx sub+1
        bne :++
:       lda #0
:       sta PTS+64,x
        dex
        bpl tn1
; the tiles an arc could be
        ldx #0
        stx rkind
        stx rkind+1
tn2:    lda rtile_,x
        bne :+
        lda sub
        cmp #255
        beq tnb
        lda sub,x
:       sta rl,x
        tay
        lda K0,y
        ora rkind
        sta rkind
        lda K1,y
        ora rkind+1
        sta rkind+1
        lda BITS,x
        jsr tset
        jmp tn3
tnb:    lda #0
        sta rl,x
        lda BITS,x
        ora blk
        sta blk
tn3:    inx
        cpx nrack
        bcc tn2
        lda blk
        ora #$80
        sta blm
        lda blk
        eor full
        sta nblk
        lda blk
        beq tn5
        ldy #26
tn4:    ldx BYTE8,y                     ; a blank may be any letter let on the board
        lda BITS,y
        and rmask_,x
        beq :+
        lda K0,y
        ora rkind
        sta rkind
        lda K1,y
        ora rkind+1
        sta rkind+1
        lda blk
        jsr tset
:       dey
        bne tn4
tn5:
; what the tiles laid and left add to a word's points. PV: what laying n tiles is worth for the bag
        lda inbag_
        bne :+
        jmp tnend
:       lda #0
        ldx #7
:       sta pv,x
        dex
        bpl :-
        lda nerf
        bne tn7
        lda inbag_
        cmp #13
        bcs tn7
        ldx #0
        adc #7
        tay
tn6:    cpy #13
        bcs :+
        lda PEG,y
        sta pv,x
:       dey
        inx
        cpx #8
        bcc tn6
tn7:    ldx #0                          ; by the tiles used
tn8:    txa
        eor full
        tay                             ; the tiles left
        txa
        asl
        sta t
        lda CNT,x
        stx b
        tax
        lda pv,x
        sta v
        ldx t
        clc
        adc lval_,x
        sta FINL,y
        sta MFL,y
        lda v
        bmi :+
        lda #0
        beq :++
:       lda #$FF
:       adc lval_+1,x
        sta FINH,y
        sta MFH,y
        ldx b
        cpx full
        beq tn9
        inx
        jmp tn8
tn9:    ldx nrack                       ; the best leaves, by tiles laid
        ldy #0
:       lda pv,y
        sta v
        txa
        asl
        stx b
        tax
        lda v
        clc
        adc bestl_,x
        sta KVL,y
        lda v
        and #$80
        beq *+4
        lda #$FF
        adc bestl_+1,x
        sta KVH,y
        ldx b
        iny
        dex
        bpl :-
        jmp tn12
; the bag is empty: each tile left costs twice its points and 10 more once, or none left gains the other's
tnend:  lda #<-80
        sta FINL
        lda #>-80
        sta FINH
        ldx #1
:       txa
        and DECS,x                      ; without its lowest tile
        tay
        lda LOWI,x
        sty b
        tay
        lda rtile_,y
        tay
        lda POINTS,y
        asl
        asl
        asl
        asl
        sta t
        ldy b
        lda FINL,y
        sec
        sbc t
        sta FINL,x
        sta MFL,x
        lda FINH,y
        sbc #0
        sta FINH,x
        sta MFH,x
        inx
        cpx full
        bcc :-
        beq :-
        lda outb_
        sta FINL
        lda outb_+1
        sta FINH
; keepval: the least that n tiles can cost
        ldx nrack
        ldy #0
tn11:   lda dsum_,x                     ; x tiles laid, nrack - x left: but the highest go: y left
        sta t
        lda FINL
        sta KVL,x
        lda FINH
        sta KVH,x
        cpy #0
        beq :+
        lda #0
        sta v
        ldx nrack
        lda dsum_,x
        sec
        sbc t
        asl
        rol v
        asl
        rol v
        asl
        rol v
        asl
        rol v
        sta t
        tya
        eor #$FF
        sec
        adc nrack
        tax
        lda #<-80
        sec
        sbc t
        sta KVL,x
        lda #>-80
        sbc v
        sta KVH,x
:       iny
        tya
        eor #$FF
        sec
        adc nrack
        tax
        bpl tn11
tn12:   lda nrack
        cmp #7
        bne :+
        lda FINL
        clc
        adc #<400
        sta FINL
        lda FINH
        adc #>400
        sta FINH
        ldx #7
        lda KVL,x
        clc
        adc #<400
        sta KVL,x
        lda KVH,x
        adc #>400
        sta KVH,x
:       lda #<-16000
        sta MFL
        lda #>-16000
        sta MFH
; the best of every subset: tile by tile
        ldx nrack
tn13:   dex
        bmi tn16
        stx i0
        lda BITS,x
        sta t
        ldx full
tn14:   txa
        and t
        beq tn15
        eor #$FF
        stx b
        and b
        tay
        lda MFL,x
        cmp MFL,y
        lda MFH,x
        sbc MFH,y
        bpl tn15                        ; small numbers but for -16000: no overflow
        lda MFL,y
        sta MFL,x
        lda MFH,y
        sta MFH,x
tn15:   dex
        bne tn14
        ldx i0
        jmp tn13
tn16:   RAMB 5
        lda #0
        sta maxpt
        ldx #1
tn17:   ldy LOWI,x
        lda rl,y
        tay
        lda PTS,y
        sta t
        txa
        and DECS,x
        tay
        lda maxpt,y
        cmp t
        bcs :+
        lda t
:       sta maxpt,x
        inx
        cpx full
        bcc tn17
        beq tn17
        lda #255
        ldx #0
:       sta sthead,x
        inx
        bne :-
; the rack's points, highest first
        RAMB 0
:       lda dsum_+1,x
        sec
        sbc dsum_,x
        sta DESC,x
        inx
        cpx #8
        bcc :-
; the points of what is laid, by what is left
        lda full
        lsr
        lsr
        lsr
        lsr
        sta c                           ; the tiles there are, the last three
        ldx #7
sa1:    ldy #4
        jsr sasum
        txa
        asl
        asl
        asl
        asl
        tay
        lda v
        sta SB_,y
        dex
        bpl sa1
        lda full
        and #15
        sta c
        ldx #15
sa2:    ldy #0
        jsr sasum
        lda v
        sta SA_,x
        dex
        bpl sa2
; the loops that are written into RAM
        ldx #15
:       lda scanrom,x
        sta scan,x
        dex
        bpl :-
        ldx #24
:       lda frlrom,x
        sta frl,x
        dex
        bpl :-
; the first entry: nothing laid
        RAMB TABB
        lda #$FF
        sta $6000
        sta $6100
        lda full
        sta $6200
        lda #1
        sta $6300
        sta levl+1
        lda #0
        sta $6400
        sta $6500
        sta $6600
        sta $6700
        sta levl
        sta levh
        sta levh+1
        rts
; v: the points of the tiles from Y on that are in c and not in X
sasum:  lda #0
        sta v
        txa
        eor #$FF
        and c
        sta t
:       lsr t
        bcc :+
        stx b
        ldx rl,y
        lda PTS,x
        clc
        adc v
        sta v
        ldx b
:       iny
        lda t
        bne :--
        rts
tset:   sta t                           ; tiles A for letter Y, with all of an arc's flags
        stx b
        tya
        tax
:       lda T,x
        ora t
        sta T,x
        txa
        clc
        adc #32
        tax
        bcc :-
        ldx b
        rts
scanrom: ldx $8000,y
        lda T,x
        .byte $29, 0                    ; and #
        bne :+
        iny
        .byte $D0, 256-13               ; bne scan
:       jmp hit
frlrom: lda $6000,x
        .byte $29, 0
        .byte $D0, 15
        lda $6100,x
        .byte $29, 0
        .byte $D0, 8
        inx
        .byte $E0, 0
        .byte $D0, 256-19
        jmp fblkend
        jmp fhit

; ---------------------------------------------------------------- the exchanges, before the search. The bag has seven tiles or more
e_exch: jsr zpout
        lda nrack_
        sta nrack
        lda full_
        sta full
        lda wanted_
        sta wanted
        lda ntop_
        sta ntop
        lda nerf_
        sta nerf
        lda thresh_
        sta thresh
        lda thresh_+1
        sta thresh+1
        lda #0
        sta i6
        sta t
        ldx nrack                       ; tiles followed by the same again
:       dex
        beq ex1
        lda rtile_,x
        cmp rtile_-1,x
        bne :-
        lda BITS-1,x
        ora t
        sta t
        bne :-
ex1:    lda t
        eor #$FF
        sta v
        lda #1
        sta m
ex2:    asl
        tax
        lda thresh
        cmp lval_,x
        lda thresh+1
        sbc lval_+1,x
        bvc :+
        eor #$80
:       bpl ex9
        lda m                           ; of equal tiles the last go first: one set for each choice
        lsr
        ora v
        eor #$FF
        and m
        bne ex9
        lda lval_,x
        sta Q
        lda lval_+1,x
        sta Q+1
        ldx #0
        stx Q+2
        stx Q+3
        stx Q+4
        ldy #2
        sty Q+5
        ldy #0
ex3:    lda BITS,x
        and m
        beq :+
        lda rtile_,x
        sta Q+8,y
        iny
:       inx
        cpx nrack
        bcc ex3
        sty Q+6
        sty Q+7
        lda #0
:       sta Q+8,y
        iny
        cpy #16
        bcc :-
        lda nerf
        beq :+
        ldx #$80 | E3BANK
        jsr place_c
        sta thresh
        stx thresh+1
        lda ntop_
        sta ntop
        jmp ex9
:       jsr place
ex9:    lda m
        cmp full
        beq :+
        inc m
        lda m
        jne ex2
:       RAMB 0
        lda thresh
        sta thresh_
        lda thresh+1
        sta thresh_+1
        lda ntop
        sta ntop_
        jmp zpin

        .include "place.s"
        .include "zp.s"
; ---------------------------------------------------------------- tables
        .align 256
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
K0:     .repeat 8
        .byte 0, 2, 0, 0, 0, 1, 0, 0, 0, 4, 0, 0, $80, 0, $10, 8, 0, 0, $20, 0, $40, 0, 0, 0, 0, 0, 0, 0,0,0,0,0
        .endrepeat
K1:     .repeat 8
        .byte 0, 0, $80, $80, 4, 0, $40, 8, $10, 0, 8, $20, 0, $20, 0, 0, $40, 8, 0, 1, 0, 2, $20, $40, $10, $80, $10, 0,0,0,0,0
        .endrepeat
CNT:    .repeat 128, I
        .byte (I&1)+(I>>1&1)+(I>>2&1)+(I>>3&1)+(I>>4&1)+(I>>5&1)+(I>>6&1)
        .endrepeat
DECS:   .byte 0
        .repeat 127, I
        .byte I
        .endrepeat
LOWI:   .repeat 128, I
        .if I & 1
        .byte 0
        .elseif I & 2
        .byte 1
        .elseif I & 4
        .byte 2
        .elseif I & 8
        .byte 3
        .elseif I & 16
        .byte 4
        .elseif I & 32
        .byte 5
        .else
        .byte 6
        .endif
        .endrepeat
BITS:   .byte 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128
BYTE8:  .byte 0,0,0,0,0,0,0,0, 1,1,1,1,1,1,1,1, 2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3
POINTS: .byte 0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0,0,0,0,0
BWB:    .byte 1,1,1,2,3
BW8:    .byte 8,8,8,16,24
.ifdef CSW24
PEG:    .byte 0, 75, 46, 2, <-27, <-47, <-62, <-49, 108, 106, 82, 39, 7
.else
PEG:    .byte 0, 92, 58, 17, <-11, <-31, <-44, <-29, 102, 97, 68, 31, 4
.endif
        .include "switch.s"
        .segment "SW3"
        SWITCH torun, tostart
