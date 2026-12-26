; ---------------------------------------------------------------- the table of beginnings, in video RAM: PRES kinds of letters at VPK, a word each, and at VPR three words each:
; tiles left | tile << 8; the parent's number; the list's place
; the address of the three words of entry A (low), X (high)
.macro  RECAD lo, hi
        lda lo
        asl
        sta p1
        lda hi
        rol
        sta p1h
        lda p1
        adc lo                          ; carry clear
        tay
        lda p1h
        adc hi
        adc #>VPR
.endmacro
; ---------------------------------------------------------------- the entries n to z of level j that go on with a letter of w0, w1
from:   lda nl
        sec
        sbc zl
        sta frx
        lda nh
        sbc zh
        sta frh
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
        lda #NWB
        sta SB,x
        tam W8
        lda #$40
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
        ldx frx
; entry frx, frh + z: go through the kinds
fgoon:  txa
        clc
        adc zl
        tay
        lda frh
        adc zh
        clc
        adc #>VPK
        st0 #1
        sty VL
        sta VH
        st0 #2
fl:     lda VL
        and w0
        bne fh1
        lda VH
        and w1
        bne fhit
        inx
        bne fl
        inc frh
        bne fl
frts:   rts
fh1:    lda VH                          ; on to the next word
; an entry that goes on. Its points: those of all its tiles, by the set, and once or twice more those on letter squares: only for these the way back to
; its parents is gone, no further than the first such square (lowp), or to one whose points are known (CIL, CIH, CA by length)
fhit:   stx frx
        txa
        clc
        adc zl
        sta nl
        lda frh
        adc zh
        sta nh
        RECAD nl, nh
        st0 #1
        sty VL
        sta VH
        st0 #2
        lda VL
        sta av
        lda VH
        sta ft
        lda VL
        sta i1
        lda VH
        sta i2
        lda av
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
        lda ft
        bmi :+                          ; a blank
        and #$1F
        ora XM,x
        tay
        lda PTS-32,y
        clc
        adc v
        sta v
:       cpx lowp
        beq fok
        dex
        lda i1
        cmp CIL,x
        bne fmissj
        lda i2
        cmp CIH,x
        beq fhave
fmissj: jmp fmiss
fhave:  lda CA,x
        clc
        adc v
        sta v
fok:    ldx base
        lda v
        sta AA,x
; worth going on with? as in the walk
        dex
        tay
        phx
        ldx av
        lda (mt),y
        clc
        adc MFL,x
        sta e
        lda (mth),y
        adc MFH,x
        sta e+1
        plx
        lda NDL,x
        cmp e
        lda NDH,x
        sbc e+1
        bmi fgo
        ldy av
        lda CNT,y
        cmp FO,x
        beq :+
        bcs fnext
:       ldy v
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
        bpl fnext
fgo:    lda VL
        sta lo
        ldy VH
        lda ft
        and #$60
        lsr
        lsr
        ora #NWB
        ora BK,y
        ldx base
        stx c
        sta SB,x
        tam W8
        lda PG,y
        sta SPG,x
        sta spage
        lda #0
        sta BB,x
        jsr sq
fnext:  lda limp
        beq frts2
        ldx frx
        inx
        bne :+
        inc frh
        beq frts2
:       jmp fgoon
frts2:  rts
; its parent's: down to a length that is known, and up again
fmiss:  lda i1
        sta CIL,x
        lda i2
        sta CIH,x
        phx
        jsr rec
        plx
        lda ft2
        sta STK,x
        cpx lowp
        beq fzero
        dex
        lda CIL,x
        cmp i1
        bne fmiss
        lda CIH,x
        cmp i2
        bne fmiss
        lda CA,x
        inx
        bra ffwd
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
        phx
        RECAD nl, nh                    ; back to where its list stands
        say
        clc
        adc #2
        say
        adc #0
        st0 #1
        sty VL
        sta VH
        st0 #2
        plx
        jmp fhave
; entry i1, i2: its tile into ft2, its parent into i1, i2
rec:    RECAD i1, i2
        st0 #1
        sty VL
        sta VH
        st0 #2
        lda VL
        lda VH
        sta ft2
        lda VL
        sta i1
        lda VH
        sta i2
        rts
; the tiles of the beginning the walk is on, into STK: only for a play that is recorded
stack:  ldx jm1
        jmi frts2
        lda nl
        sta i1
        lda nh
        sta i2
:       phx
        jsr rec
        plx
        lda ft2
        and #$9F
        sta STK,x
        dex
        bpl :-
        rts

; ---------------------------------------------------------------- the next level of the table; as much as there is room for
onl     = $40
onh     = $41
lbank   = $42
zzl     = $43                   ; where this parent's children begin
zzh     = $44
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
lvp:    lda stopped
        jne lvdone
        lda nl                          ; the next parent that goes on with a letter of the rack
        sec
        sbc zl
        tax
        lda nh
        sbc zh
        sta frh
        jcs lvdone
        lda nl
        ldy nh
        st0 #1
        sta VL
        tya
        clc
        adc #>VPK
        sta VH
        st0 #2
lvl:    lda VL
        and rkind
        bne lvh1
        lda VH
        and rkind+1
        bne lvh2
        inx
        bne lvl
        inc frh
        bne lvl
        jmp lvdone2
lvh1:   lda VH
lvh2:   txa
        clc
        adc zl
        sta nl
        lda frh
        adc zh
        sta nh
        RECAD nl, nh
        st0 #1
        sty VL
        sta VH
        st0 #2
        lda VL
        sta av
        ora #$80
        sta sav
        lda VH
        sta b
        lda VL
        lda VH
        lda VL
        sta lo
        ldx VH
        lda b
        and #$60
        lsr
        lsr
        ora #NWB
        ora BK,x
        sta lbank
        tam W8
        lda PG,x
        sta spage
        ora #$20
        sta p+1
        lda onl
        sta zzl
        lda onh
        sta zzh
        ldy lo
        jmp Z+scan
lvnext: inc nl
        bne :+
        inc nh
:       jmp lvp
lhit:   stx arcb
        sty dn
        sta m
        asl
        beq lvnext                      ; the list's end only
        lda lbank
        clc
        adc #2*PB
        tam WA
        lda (p),y
        jeq lnext
        sta t
        lda lbank
        adc #PB
        tam WA
        lda (p),y
        sta lo
        lda onh                         ; room for two?
        cmp #>(PRES-1)
        bcc lroom
        jne lfull
        lda onl
        cmp #<(PRES-1)
        jcs lfull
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
        ora #NWB
        tam W8
        lda PG,y
        sta q0+1
        ldy lo
        stz q0
        stz i0
        stz i1
:       lda (q0),y
        tax
        lda K0,x
        tsb i0
        lda K1,x
        tsb i1
        iny
        txa
        bpl :-
        lda lbank
        tam W8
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
        jmp Z+scan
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
lvdone2:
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
        st0 #0
        ldx orl
        stx VL
        ldx orh
        stx VH
        st0 #2
        sta VL
        lda i2
        sta VH
        lda nl
        sta VL
        lda nh
        sta VH
        lda lo
        sta VL
        lda t
        sta VH
        lda orl
        clc
        adc #3
        sta orl
        bcc :+
        inc orh
:       st0 #0
        lda onl
        sta VL
        lda onh
        clc
        adc #>VPK
        sta VH
        st0 #2
        lda i0
        sta VL
        lda i1
        sta VH
        inc onl
        bne :+
        inc onh
:       rts
oset:   RECAD onl, onh
        sty orl
        sta orh
        rts

; ---------------------------------------------------------------- the words that start at first
start:  ldy #0                          ; X: number in the lists; ssq its square
        cpx nd1
        bcc :+
        iny
:       sty D
        lda ssq
        tay
        and #$F0
        sta line
        tya
        and #$0F
        sta first
start1: lda line
        ora D
        cmp curln
        beq :+
        sta curln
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
sta1:    lda TL+1,x
        and #$1F
        bne sta2
        cpx conn
        bcc sta2
        lda #$20
        bne sta3
sta2:    lda #0
sta3:    sta EW,x
        cpx first
        beq :+
        dex
        jmp sta1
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
wblank: lda C4,x
        sta b                           ; a blank: every letter that fits and is let on the board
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
