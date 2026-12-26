; ---------------------------------------------------------------- the entries n to z of level j that go on with a letter of w0, w1
from:   lda nl
        cmp zl
        lda nh
        sbc zh
        bcc :+
        rts
:       lda j
        clc
        adc first
        sta base
        lda #$FF                        ; no beginning is worked out for this start
        sta lowp
        ldx #6
:       sta CIH,x
        dex
        bpl :-
        ldx j                           ; the letter squares under it
        dex
        stx jm1
        bpl :+
        lda full                        ; nothing before: the walk from the root
        sta av
        ldx base
        stx c
        lda #0
        sta AA,x
        sta BB,x
        lda #1
        sta lo
        sta i6
        lda #$80
        sta SB,x
        sta W8
        sta SPG,x
        sta spage
        jmp sq
:       txa
        clc
        adc first
        tay
        lda LM,y
        sta XM,x
        beq :+
        stx lowp
:       dex
        bpl :--
fblk:   lda nh                          ; a block of 256
        lsr
        lsr
        clc
        adc #TABB
        sta i6
        RAMBA
        lda nh
        and #3
        asl
        asl
        asl
        ora #$60
        tax
        stx frl+2
        inx
        stx frl+9
        inx
        stx q2+1
        inx
        stx q3+1
        inx
        stx q4+1
        inx
        stx q5+1
        inx
        stx q6+1
        inx
        stx q7+1
        lda w0
        sta frl+4
        lda w1
        sta frl+11
        ldy #0
        lda nh
        cmp zh
        bcc :+
        ldy zl
:       sty frl+16
        ldx nl
        jmp frl
fdone:  rts
fblkend: inc nh
        lda #0
        sta nl
        cmp zl
        lda nh
        sbc zh
        bcc fblk
        rts
; an entry that goes on: number X of the block. Its points: those of all its tiles, by the set, and once or twice more those on letter squares: only for these the way back to
; its parents is gone, no further than the first such square (lowp), or to one whose points are known (CIL, CIH, CA by length)
fhit:   stx nl
        txa
        tay
        lda (q2),y
        sta av
        and #$70
        tax
        lda SB_,x
        sta v
        lda av
        and #$0F
        tax
        lda SA_,x
        clc
        adc v
        sta v
        ldx lowp
        bmi fok
        ldx jm1
        lda XM,x
        beq :+
        lda (q5),y
        bmi :+                          ; a blank
        and #$1F
        ora XM,x
        tay
        lda PTS-32,y
        clc
        adc v
        sta v
        ldy nl
:       cpx lowp
        beq fok
        lda (q7),y
        sta i2
        lda (q6),y
        sta i1
        dex
        cmp CIL,x
        jne fmiss
        lda i2
        cmp CIH,x
        jne fmiss
fhave:  lda CA,x
        clc
        adc v
        sta v
fok:    ldx base
        dex
        lda v
        sta AA+1,x
; worth going on with? as in the walk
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
        bmi fgo
        lda CNT,y
        cmp FO,x
        beq :+
        bcs fnext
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
        bpl fnext
fgo:    ldy nl
        lda (q3),y
        sta lo
        lda (q5),y
        and #$60
        lsr
        lsr
        ora #$80
        sta b
        lda (q4),y
        tay
        lda BK,y
        ora b
        ldx base
        stx c
        sta SB,x
        sta W8
        lda PG,y
        sta SPG,x
        sta spage
        lda #0
        sta BB,x
        jsr sq
fnext:  lda limp
        beq frts
        lda i6
        RAMBA
        ldx nl
        jmp frl+14
frts:   rts
; its parent's: down to a length that is known, and up again
fmiss:  lda i1
        sta CIL,x
        lda i2
        sta CIH,x
        lsr
        lsr
        clc
        adc #TABB
        RAMBA
        lda i2
        and #3
        asl
        asl
        asl
        ora #$65
        sta q1+1
        lda #0
        sta q1
        ldy i1
        lda (q1),y
        sta STK,x
        cpx lowp
        beq fzero
        inc q1+1
        lda (q1),y
        sta i1
        inc q1+1
        lda (q1),y
        sta i2
        dex
        lda CIL,x
        cmp i1
        bne fmiss
        lda CIH,x
        cmp i2
        bne fmiss
        lda CA,x
        inx
        bne ffwd
fzero:  lda #0
; A: what the letter squares before tile X add
ffwd:   sta b
        lda XM,x
        beq :+
        lda STK,x
        bmi :+
        and #$1F
        ora XM,x
        tay
        lda PTS-32,y
        clc
        adc b
        sta b
:       lda b
        sta CA,x
        inx
        cpx jm1
        bcc ffwd
        dex
        lda i6
        RAMBA
        jmp fhave
; the tiles of the beginning the walk is on, into STK: only for a play that is recorded
stack:  ldx jm1
        jmi frts
        lda nl
        sta i1
        lda nh
        sta i2
:       lda i2
        lsr
        lsr
        clc
        adc #TABB
        RAMBA
        lda i2
        and #3
        asl
        asl
        asl
        ora #$65
        sta q1+1
        lda #0
        sta q1
        ldy i1
        lda (q1),y
        and #$9F
        sta STK,x
        inc q1+1
        lda (q1),y
        sta i1
        inc q1+1
        lda (q1),y
        sta i2
        dex
        bpl :-
        jmp prest

; ---------------------------------------------------------------- the next level of the table; as much as there is room for
o0      = $20                   ; the entry being made, 8 pages
pp      = $30                   ; the parent's fields, 6 pages
onl     = $40
onh     = $41
lbank   = $42
zzl     = $43                   ; where this parent's children begin
zzh     = $44
obank   = $45
pbank   = $46
lvup:   lda #<lhit
        sta scan+14
        lda #>lhit
        sta scan+15
        ldx levels
        lda levl,x
        sta nl
        lda levh,x
        sta nh
        lda levl+1,x
        sta zl
        sta onl
        lda levh+1,x
        sta zh
        sta onh
        jsr oset
        jsr pset
lvp:    lda stopped
        jne lvdone
        lda nl
        cmp zl
        lda nh
        sbc zh
        jcs lvdone
        lda pbank
        RAMBA
        ldy nl
        lda (pp),y
        and rkind
        bne :+
        lda (pp+2),y
        and rkind+1
        beq lvnext
:       lda (pp+4),y
        sta av
        ora #$80
        sta sav
        lda (pp+6),y
        sta lo
        lda (pp+10),y
        and #$60
        lsr
        lsr
        ora #$80
        sta b
        lda (pp+8),y
        tax
        lda BK,x
        ora b
        sta lbank
        sta W8
        lda PG,x
        sta spage
        ora #$20
        sta p+1
        lda onl
        sta zzl
        lda onh
        sta zzh
        lda obank
        RAMBA
        ldy lo
        jmp scan
lvnext: inc nl
        bne lvp
        inc nh
        jsr pset
        jmp lvp
lhit:   stx arcb
        sty dn
        sta m
        asl
        beq lvnext                      ; the list's end only
        lda lbank
        clc
        adc #2*PB
        sta WA
        lda (p),y
        jeq lnext
        sta t
        lda lbank
        adc #PB
        sta WA
        lda (p),y
        sta lo
        lda onh                         ; room for two?
        cmp #>(PRES-1)
        bcc lroom
        jne lfull
        lda onl
        cmp #<(PRES-1)
        bcs lfull
lroom:  lda lbank
        and #$18
        bit arcb
        bvc :+
        tay
        lda NEXTR,y
        and #$18
:       sta b                           ; region * 8
        asl
        asl
        sta i2
        lda arcb
        and #$1F
        ora i2
        sta i2
        ldy t
        lda BK,y
        ora b
        ora #$80
        sta W8
        lda PG,y
        sta q0+1
        ldy lo
        lda #0
        sta q0
        sta i0
        sta i1
:       lda (q0),y
        tax
        lda K0,x
        ora i0
        sta i0
        lda K1,x
        ora i1
        sta i1
        iny
        txa
        bpl :-
        lda lbank
        sta W8
        lda m
        and nblk
        beq :+
        tay
        lda LOW,y
        jsr lput
:       lda m
        and blk
        beq lnext
        tay
        lda i2
        ora #$80
        sta i2
        lda LOW,y
        jsr lput
lnext:  lda m
        jmi lvnext
        ldy dn
        iny
        jmp scan
lfull:  lda zzl
        sta onl
        lda zzh
        sta onh
        lda #1
        sta fullup
        lda nl
        sta split
        lda nh
        sta split+1
lvdone: inc levels
        ldx levels
        lda onl
        sta levl+1,x
        lda onh
        sta levh+1,x
        lda #<hit
        sta scan+14
        lda #>hit
        sta scan+15
        rts
; an entry: the tile A of av laid as i2
lput:   eor av
        ldy onl
        sta (o0+4),y
        lda i0
        sta (o0),y
        lda i1
        sta (o0+2),y
        lda lo
        sta (o0+6),y
        lda t
        sta (o0+8),y
        lda i2
        sta (o0+10),y
        lda nl
        sta (o0+12),y
        lda nh
        sta (o0+14),y
        inc onl
        bne :+
        inc onh
        jsr oset
        lda obank
        RAMBA
:       rts
oset:   lda onh
        lsr
        lsr
        clc
        adc #TABB
        sta obank
        lda onh
        and #3
        asl
        asl
        asl
        ora #$60
        ldx #0
:        sta o0+1,x
        ldy #0
        sty o0,x
        clc
        adc #1
        inx
        inx
        cpx #16
        bcc :-
        rts
pset:   lda nh
        lsr
        lsr
        clc
        adc #TABB
        sta pbank
        lda nh
        and #3
        asl
        asl
        asl
        ora #$60
        ldx #0
:       sta pp+1,x
        ldy #0
        sty pp,x
        clc
        adc #1
        inx
        inx
        cpx #12
        bcc :-
        rts

; ---------------------------------------------------------------- the words that start at first
start:  RAMB 5                          ; X: number in the lists
        ldy #0
        cpx nd1
        bcc :+
        iny
:       sty D
        lda stsq,x
        tay
        and #$F0
        sta line
        tya
        and #$0F
        sta first
start1: lda line
        ora D
        cmp curln
        bne st0
        lda first                       ; loaded, and far enough down?
        cmp ldf
        bcs :+
        lda curln
st0:    sta curln
        jsr loadrow
:       jsr endsf
        bcc srts
        jsr lower
        beq srts
        ldx first                       ; open squares before one that joins
        ldy #0
:       cpx cen
        beq :+
        lda TL,x
        bne :+
        inx
        iny
        cpx #15
        bcc :-
:       stx conn
        sty j
        ldx lim
        lda #$20
        ldy #0
st1:    lda TL+1,x
        and #$1F
        bne st2
        cpx conn
        bcc st2
        lda #$20
        bne st3
st2:    lda #0
st3:    sta EW,x
        cpx first
        beq :+
        dex
        jmp st1
:       jsr needs
        jmp st4
srts:   rts
st4:    lda levels
        cmp j
        bcs st5
        lda fullup
        bne st5
        lda levels
        cmp #7
        bcs st5
        jsr lvup
        jmp st4
st5:    lda #$FF
        sta w0
        sta w1
        lda levels
        cmp j
        bcc st6                         ; the table ends before: all of its last level
        jsr wantk
        lda j
        jmp st7
st6:    sta j
st7:    tax
        lda levl,x
        sta nl
        lda levh,x
        sta nh
        lda levl+1,x
        sta zl
        lda levh+1,x
        sta zh
        jsr from
        lda fullup
        beq srts
        lda limp
        beq srts
        ldx j
        cpx levels
        bne srts
        lda split                       ; and those of the level before whose children had no room
        sta nl
        lda split+1
        sta nh
        lda levl,x
        sta zl
        lda levh,x
        sta zh
        dex
        stx j
        lda #$FF
        sta w0
        sta w1
        jmp from
; the kinds of letters that square conn takes
wantk:  ldx conn
        lda TL,x
        beq wopen
        bmi wcross
        tay
        lda K0,y
        sta w0
        lda K1,y
        sta w1
        rts
wopen:  lda rkind
        sta w0
        lda rkind+1
        sta w1
        rts
wcross: lda #0
        sta w0
        sta w1
        lda blk
        bne wblank
        lda SQM,x
        ldx #0
wc1:    lsr
        bcc wc2
        pha
        ldy rl,x
        lda K0,y
        ora w0
        sta w0
        lda K1,y
        ora w1
        sta w1
        pla
wc2:    inx
        tay
        bne wc1
        rts
wblank: stx b                           ; a blank: every letter that fits and is let on the board
        ldy #26
wb1:    lda T,y
        beq wb2
        lda BYTE,y
        ora b
        tax
        lda SETS,x
        and BITS,y
        beq wb2
        lda K0,y
        ora w0
        sta w0
        lda K1,y
        ora w1
        sta w1
wb2:    dey
        bne wb1
        rts
