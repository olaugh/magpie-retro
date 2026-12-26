; Bank E3BANK: what comes before a search: the rack made ready, the lines of the board, the bounds of every square a word may start on, sorted; and the exchanges. Then the search in E1BANK
        .setcpu "huc6280"
        .macpack longbranch
        .include "map.inc"
        .include "eng.inc"
place_c = PLACEC
        .import hit, run, start1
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
        bra ml5
ml3:    lda (q3),y
        cmp #255
        beq ml4
        sta SETS,y                      ; for now: the points of the word across
        lda #$80
        sta TL,y
        inc any
        bra ml5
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
:       lda line                        ; the letters that fit, from video RAM
        asl
        tax
        lda D
        rol
        clc
        adc #>VCRS
        st0 #1
        stx VL
        sta VH
        st0 #2
        tai $0002, LBUF, 60
        ldx #14
ml6:    txa
        ora line
        tay
        lda BONUS,y
        sta BO,x
        lda TL,x
        bmi :+
        stz BW,x
        jmp ml9
; a word crosses here: which tiles fit, and the most points one of them has
:       ldy BO,x
        lda BWB,y
        sta BW,x
        stx c
        txa
        asl
        asl
        sta lo
        stz m
        stz v
        ldx nrack
ml7:    dex
        bmi ml8
        lda rl,x
        beq mlb
        tay
        lda BITS,y
        sta t
        lda BYTE8,y
        ora lo
        tay
        lda LBUF,y
        and t
        beq ml7
        ldy rl,x
        lda PTS,y
        cmp v
        bcc :+
        sta v
:       lda BITS,x
        tsb m
        bra ml7
mlb:    ldy lo                          ; a blank: if anything does
        lda LBUF,y
        ora LBUF+1,y
        ora LBUF+2,y
        ora LBUF+3,y
        beq ml7
        lda BITS,x
        tsb m
        bra ml7
ml8:    ldx c
        lda m
        sta SQM,x
        lda v
        ldy BO,x
        beq :+
        cpy #2
        beq :++
        bcs :+
        asl
        bra :+
:       sta PT,x
        bra :++
:       asl
        adc v
        sta PT,x
:       lda BW8,y
        sta mw+1
        inc a
        sta mwh+1
        lda PT,x
        clc
        adc SETS,x
        tay
        lda (mw),y
        sta B8L,x
        lda (mwh),y
        sta B8H,x
ml9:    dex
        jpl ml6
        sec
        rts
; the line kept in video RAM
savrow: lda line
        lsr
        lsr
        lsr
        lsr
        ldx D
        beq :+
        clc
        adc #15
:       tax
        VWRITE {RWL,x}, {RWH,x}
        tia TL, $0002, 96
        jmp q0s
RWL:    .repeat 30, I
        .byte <(VROW+48*I)
        .endrepeat
RWH:    .repeat 30, I
        .byte >(VROW+48*I)
        .endrepeat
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
        jne ls9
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
        lda i5
        ldx #0                          ; the list: bound / 16, 0 to 255
        cmp #0                          ; A: i5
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
ls4:    st0 #1
        stx VL
        lda #>VSH
        sta VH
        st0 #2
        lda VL                          ; the head of the list
        sta t
        st0 #0
        stx VL
        lda #>VSH
        sta VH
        st0 #2
        sty VL
        stz VH
        tya
        asl
        tax
        cla
        adc #>VST
        st0 #0
        stx VL
        sta VH
        st0 #2
        lda first
        ora line
        sta VL
        lda t
        sta VH
        lda i4
        sta VL
        lda i5
        sta VH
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
tn16:
        st0 #0                          ; the lists are empty
        stz VL
        lda #>VSH
        sta VH
        st0 #2
        ldx #0
:       st1 #255
        st2 #0
        inx
        bne :-
; the rack's points, highest first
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
        ldx #14
:       lda bolrom,x
        sta bol,x
        dex
        bpl :-
        lda #<0                         ; the products' tables: pages, so low bytes 0
        sta mt
        sta mth
        sta mw
        sta mwh
; the first entry: nothing laid
        lda #1
        sta levl+1
        stz levl
        stz levh
        stz levh+1
        st0 #0
        lda #<VPK
        sta VL
        lda #>VPK
        sta VH
        st0 #2
        st1 #255
        st2 #255
        st0 #0
        lda #<VPR
        sta VL
        lda #>VPR
        sta VH
        st0 #2
        lda full
        sta VL
        st2 #0
        st1 #0
        st2 #0
        st1 #1
        st2 #0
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
scanrom: ldx $4000,y
        lda T,x
        .byte $29, 0                    ; and #
        bne :+
        iny
        .byte $D0, 256-13               ; bne scan
:       jmp hit
        .import BONUS1, LMROW1
bolrom: tii BONUS1, BO, 15
        tii LMROW1, LM, 15
        rts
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
        ldx #E3BANK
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
:       lda thresh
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
; the pages for twice and three times a multiplier: 1 2 3 4 6 9 18 27, no others can be
MDBL:   .byte MULP+2, 0, MULP+6, 0, MULP+8, 0, MULP+14, 0, MULP+14, 0, MULP+12, 0, MULP+14, 0, MULP+14, 0
MTRP:   .byte MULP+4, 0, MULP+8, 0, MULP+10, 0, MULP+14, 0, MULP+12, 0, MULP+14, 0, MULP+14, 0, MULP+14, 0
BW8:    .byte MULP, MULP, MULP, MULP+2, MULP+4
.ifdef CSW24
PEG:    .byte 0, 75, 46, 2, <-27, <-47, <-62, <-49, 108, 106, 82, 39, 7
.else
PEG:    .byte 0, 92, 58, 17, <-11, <-31, <-44, <-29, 102, 97, 68, 31, 4
.endif
        .include "switch.s"
        .segment "SW3"
        SWITCH torun, tostart
