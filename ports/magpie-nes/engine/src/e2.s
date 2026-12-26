; Bank E2BANK at $C000: a rack and what its leaves are worth, the board and what fits its squares, words. Zero page: only $20-$8F, so nothing of the compiler's has to be put aside;
; internal RAM $0300-$07FF as work space. Beside each: the C it stands for
        .setcpu "6502"
        .macpack longbranch
        .include "map.inc"
        .include "eng.inc"
        .segment "E2"
        jmp e_rack                      ; $C000: rk_, orack_, inbag_, nerf_ -> the rest of the rack (engine.c, rack_set)
        jmp e_play                      ; $C003: the play in play_ on the board (board_play)
        jmp e_word                      ; $C006: A: is it a word? word_, wordn_ (word_ok)
        jmp e_clear                     ; $C009: an empty board (board_clear)
        jmp e_stash                     ; $C00C: the board put aside (board_stash(1))
        jmp e_back                      ; $C00F: and back (board_stash(0))
        jmp e_fits                      ; $C012: A: may letter X stand on square Y of direction A? For C, which cannot see crs_

; ================================================================ words
nb      = $20                   ; a node: the bank of its letters, its place
nlo     = $21
np      = $22                   ; 2: letters at $8000
nq      = $24                   ; 2: the same place at $A000
arc     = $26
want1   = $27
sb      = $28                   ; the list that fits() goes through
slo     = $29
spg     = $2A
sq1     = $2B
dd      = $2C
ja      = $2D                   ; first, open, last square of the word across
jj      = $2E
jb      = $2F
lp      = $30                   ; 2: the board, the other way
cs      = $32
kk      = $33
set0    = $34                   ; 4
i9      = $38
len     = $3A
pd      = $3B
cp0     = $3C                   ; 2
cp1     = $3E                   ; 2

root:   lda #$80
        sta nb
        sta W8
        sta np+1
        lda #$A0
        sta nq+1
        lda #0
        sta np
        sta nq
        lda #1
        sta nlo
        rts
; the arc with letter A from node; carry: there is none. Else arc, and its place Y
find:   sta want1
        ldy nlo
:       lda (np),y
        tax
        and #$1F
        cmp want1
        beq :+
        txa
        bmi :++
        iny
        bne :-
:       stx arc
        clc
        rts
:       sec
        rts
; the node the arc at Y leads to; Z: none
child2: lda nb
        clc
        adc #2*PB
        sta WA
        lda (nq),y
        beq chx
        tax
        lda nb
        adc #PB
        sta WA
        lda (nq),y
        sta nlo
        lda nb
        and #$98
        bit arc
        bvc :+
        and #$18
        tay
        lda NEXTR2,y
:       ora BK2,x
        sta nb
        sta W8
        txa
        and #$1F
        ora #$80
        sta np+1
        ora #$20                        ; Z clear
        sta nq+1
chx:    rts

e_word: RAMB 0
        jsr root
        ldx #0
        stx i9
        lda wordn_
        cmp #2
        bcc wno
ew1:    ldx i9
        lda word_,x
        and #$1F
        jsr find
        bcs wno
        inc i9
        lda i9
        cmp wordn_
        bcs ew2
        jsr child2
        bne ew1
wno:    lda #0
        rts
ew2:    lda arc
        and #$20
        rts

; ================================================================ the board
swap:   tay
        lda SWT,y
        rts
; cross(): what fits square A of direction dd, by the word across it
cross2: sta sq1
        tay
        and #15
        cmp #15
        beq cr9
        cpy #240
        bcs cr9
        lda #>let_
        clc
        adc dd
        sta lp+1
        lda #0
        sta lp
        lda (lp),y
        bne cr9
        lda lp+1                        ; the board the other way
        eor #1
        sta lp+1
        tya
        jsr swap
        sta jj
        tay
:       sty ja
        dey
        lda (lp),y
        bne :-
        ldy jj
:       sty jb
        iny
        lda (lp),y
        bne :-
        lda ja
        cmp jb
        bne :+
cr9:    rts
:       ldy ja                          ; its points
        lda #0
        sta cs
cr1:    lda (lp),y
        beq :+
        bmi :+
        tax
        lda PTV,x
        clc
        adc cs
        sta cs
:       cpy jb
        beq :+
        iny
        bne cr1
:       lda dd
        clc
        adc #>csc_
        sta cp0+1
        lda #0
        sta cp0
        sta set0
        sta set0+1
        sta set0+2
        sta set0+3
        ldy sq1
        lda cs
        sta (cp0),y
; fits(): the word graph along the tiles before the square
        jsr root
        lda ja
        sta kk
cr2:    ldy kk
        cpy jj
        beq cr3
        lda (lp),y
        and #$1F
        jsr find
        bcs crput
        jsr child2
        beq crput
        inc kk
        bne cr2
; every letter there, with the tiles after
cr3:    lda nb
        sta sb
        lda np+1
        sta spg
        lda nlo
        sta slo
cr4:    ldy slo
        lda (np),y
        sta cs
        sta arc
        lda jj
        cmp jb
        beq cr6
        sta kk
        jsr child2
        beq cr7
cr5:    inc kk
        ldy kk
        lda (lp),y
        and #$1F
        jsr find
        bcs cr7
        lda kk
        cmp jb
        beq cr6
        jsr child2
        bne cr5
        beq cr7
cr6:    lda arc
        and #$20
        beq cr7
        lda cs
        and #$1F
        tax
        and #7
        tay
        txa
        lsr
        lsr
        lsr
        tax
        lda BIT2,y
        ora set0,x
        sta set0,x
cr7:    lda sb                          ; back to the list
        sta nb
        sta W8
        lda spg
        sta np+1
        ora #$20
        sta nq+1
        inc slo
        lda cs
        bpl cr4
crput:  RAMB 5
        lda dd
        clc
        adc #>crs_
        sta cp0+1
        ldx #0
        ldy sq1
:       lda set0,x
        sta (cp0),y
        inc cp0+1
        inc cp0+1
        inx
        cpx #4
        bcc :-
        RAMB 0
        rts

e_play: RAMB 0
        lda play_+5
        cmp #2
        bcc :+
        rts
:       sta pd
        lda play_+6
        sta len
        lda play_+4
        ldx pd
        beq :+
        jsr swap
:       sta cp1                         ; the first square, in the play's direction
        ldx #0
ep1:    lda play_+8,x
        beq :+
        sta cp1+1
        inc onboard_
        txa
        clc
        adc cp1
        tay
        lda pd
        bne ep2
        lda cp1+1
        sta let_,y
        tya
        jsr swap
        tay
        lda cp1+1
        sta let_+256,y
        jmp :+
ep2:    lda cp1+1
        sta let_+256,y
        tya
        jsr swap
        tay
        lda cp1+1
        sta let_,y
:       inx
        cpx len
        bcc ep1
; what crosses the word's own ends, the other way
        lda pd
        eor #1
        sta dd
        lda cp1
        sec
        sbc #1
        jsr swap
        jsr cross2
        lda cp1
        clc
        adc len
        jsr swap
        jsr cross2
; and at the ends of the words across, its own way
        lda pd
        sta dd
        lda #0
        sta cp1+1
ep3:    ldx cp1+1
        lda play_+8,x
        beq ep5
        txa
        clc
        adc cp1
        jsr swap
        pha
        tay
        lda pd
        eor #1
        clc
        adc #>let_
        sta lp+1
        lda #0
        sta lp
:       dey
        lda (lp),y
        bne :-
        tya
        jsr swap
        jsr cross2
        lda pd
        eor #1
        clc
        adc #>let_
        sta lp+1
        pla
        tay
:       iny
        lda (lp),y
        bne :-
        tya
        jsr swap
        jsr cross2
ep5:    inc cp1+1
        lda cp1+1
        cmp len
        bcc ep3
        rts

e_clear: RAMB 0
        ldy #0
        tya
:       sta let_,y
        sta let_+256,y
        iny
        bne :-
        sta onboard_
nocs:   lda #255
:       sta csc_,y
        sta csc_+256,y
        iny
        bne :-
        rts


; The board put aside: the tiles, and for every open square that a word crosses its number, points and letters. STASH + 0 tiles, $100 numbers (first those across, n0 of n1),
; $200 points, $300 to $600 letters, $700 n0, n1, onboard. The letters of squares that nothing crosses are not looked at by anyone, and not kept
n0      = $40
n1      = $41
n9      = $42
e_stash: RAMB 0
        ldx #0
        ldy #0
:       lda let_,y
        sta $0300,y
        bne :+
        lda csc_,y
        cmp #255
        beq :+
        sta $0500,x
        tya
        sta $0400,x
        inx
:       iny
        bne :--
        stx n0
:       lda let_+256,y
        bne :+
        lda csc_+256,y
        cmp #255
        beq :+
        sta $0500,x
        tya
        sta $0400,x
        inx
:       iny
        bne :--
        stx n1
        lda onboard_
        sta n9
        RAMB STASHB
        ldy #0
:       lda $0300,y
        sta STASH,y
        lda $0400,y
        sta STASH+$100,y
        lda $0500,y
        sta STASH+$200,y
        iny
        bne :-
        lda n0
        sta STASH+$700
        lda n1
        sta STASH+$701
        lda n9
        sta STASH+$702
        .repeat 4, I
        .scope
        RAMB 5
        ldx #0
s1:     cpx n0
        bcs s2
        ldy $0400,x
        lda crs_+I*$200,y
        sta $0600,x
        inx
        bne s1
s2:     cpx n1
        bcs s3
        ldy $0400,x
        lda crs_+I*$200+$100,y
        sta $0600,x
        inx
        bne s2
s3:     RAMB STASHB
        ldx #0
s4:     cpx n1
        bcs s5
        lda $0600,x
        sta STASH+$300+I*$100,x
        inx
        bne s4
s5:
        .endscope
        .endrepeat
        RAMB 0
        rts
e_back: RAMB STASHB
        ldy #0
:       lda STASH,y
        sta $0300,y
        lda STASH+$100,y
        sta $0400,y
        lda STASH+$200,y
        sta $0500,y
        iny
        bne :-
        lda STASH+$700
        sta n0
        lda STASH+$701
        sta n1
        lda STASH+$702
        sta n9
        RAMB 0
        lda n9
        sta onboard_
        ldy #0
:       ldx SWT,y
        lda $0300,y
        sta let_,y
        sta let_+256,x
        iny
        bne :-
        jsr nocs
        ldx #0
bk1:    cpx n0
        bcs bk2
        ldy $0400,x
        lda $0500,x
        sta csc_,y
        inx
        bne bk1
bk2:    cpx n1
        bcs bk3
        ldy $0400,x
        lda $0500,x
        sta csc_+256,y
        inx
        bne bk2
bk3:    .repeat 4, I
        .scope
        RAMB STASHB
        ldx #0
s1:     cpx n1
        bcs s2
        lda STASH+$300+I*$100,x
        sta $0600,x
        inx
        bne s1
s2:     RAMB 5
        ldx #0
s3:     cpx n0
        bcs s4
        ldy $0400,x
        lda $0600,x
        sta crs_+I*$200,y
        inx
        bne s3
s4:     cpx n1
        bcs s5
        ldy $0400,x
        lda $0600,x
        sta crs_+I*$200+$100,y
        inx
        bne s4
s5:
        .endscope
        .endrepeat
        RAMB 0
        rts
e_fits: sta dd
        sty sq1
        txa
        and #7
        sta kk
        txa
        and #$18                        ; plane * 8 -> * 2 pages
        lsr
        lsr
        clc
        adc dd
        adc #>crs_
        sta cp0+1
        lda #0
        sta cp0
        RAMB 5
        ldy sq1
        lda (cp0),y
        ldx kk
        and BIT2,x
        pha
        RAMB 0
        pla
        rts

; ================================================================ a rack
ix      = $44                   ; 2
sm      = $46                   ; the set of tiles
sn      = $47                   ; how many
top1    = $48                   ; its highest, as a bit; by number
topn    = $49
val     = $4A                   ; 2
at      = $4C                   ; 7: which
na      = $53
ii      = $54
kj      = $55
acc     = $56                   ; 3
w8a     = $59
pool    = $5A
r0      = $5C                   ; 2
r1      = $5E                   ; 2
cc      = $60                   ; 2
seg     = $62
tt      = $63
te      = $64
ps      = $65                   ; 4: the set's tiles
sgn     = $69
wp      = $6A                   ; 2
wi      = $6C
dup     = $70
fl      = $6D                   ; the tiles used: what is left, turned
bl      = $6E                   ; 2
ixsl    = $0300                 ; 128 each: the number of a set, with where its size begins
ixsh    = $0380
blo     = $78                   ; 8: the best of each size
bhi     = $80                   ; 8
fsl     = $0400                 ; the pool's f
fsh     = $0480
totl    = $0500                 ; by size: all; then with tile i; then with j and i
toth    = $0508
q1l     = $0510                 ; size * 8 + i
q1h     = $0538
q2l     = $0600                 ; (size - 1) * 64 + j * 8 + i, j < i
q2h     = $0700
pwl     = $0560
pwh     = $0580
unl     = $05A0
mul     = $05C0                 ; 13 x 2

e_rack: RAMB 0
        ldy #0
        sty rmask_
        sty rmask_+1
        sty rmask_+2
        sty rmask_+3
        ldx #0
er1:    tya
        sta lbase_,x
        lda rk_,x
        beq er3
        sta t
        txa
:       sta rtile_,y
        iny
        dec t
        bne :-
        sty nrack_
        pha
        and #7
        tay
        lda BIT2,y
        sta t
        txa
        lsr
        lsr
        lsr
        tay
        lda t
        ora rmask_,y
        sta rmask_,y
        ldy nrack_
        pla
er3:    inx
        cpx #27
        bcc er1
        sty nrack_
        lda FULLT,y
        sta full_
        lda rk_
        beq :+
        lda #$FF
        sta rmask_
        sta rmask_+1
        sta rmask_+2
        lda #7
        sta rmask_+3
; the points, highest first: their sums
:       ldy #0
        sty dsum_
        sty t
        sty tt
er4:    ldx tt
        lda PVALS,x
        sta te
        ldx #0
er5:    cpx nrack_
        bcs er6
        ldy rtile_,x
        lda PTV,y
        cmp te
        bne :+
        inc t
        ldy t
        clc
        adc dsum_-1,y
        sta dsum_,y
:       inx
        bne er5
er6:    inc tt
        lda tt
        cmp #8
        bcc er4
        ldy t
        lda dsum_,y
:       cpy #8
        bcs :+
        iny
        sta dsum_,y
        bne :-
:       lda inbag_
        beq er7
        jmp leaves
; the bag is empty: twice the other's points, in eighths
er7:    sta acc
        sta acc+1
        ldx #26
er8:    ldy orack_,x
        beq :++
:       lda PTV,x
        clc
        adc acc
        sta acc
        dey
        bne :-
:       dex
        bne er8
        ldx #4
:       asl acc
        rol acc+1
        dex
        bne :-
        lda acc
        sta outb_
        lda acc+1
        sta outb_+1
        rts

; ---- leaves_n.h. Sets of one to four tiles are in the table
leaves: ldx #0
        lda #0
:       sta $0500,x
        sta q2l,x
        sta q2h,x
        inx
        bne :-
        sta ixsl
        sta ixsh
        sta np
        ldx #7
:       lda #<-32000
        sta blo,x
        lda #>-32000
        sta bhi,x
        dex
        bpl :-
        lda full_
        asl
        tax
        lda #0
        sta lval_,x                     ; nothing left
        sta lval_+1,x
        lda #1
        sta sm
        sta top1
        lda #0
        sta topn
lv1:    ldx sm
        lda CNT2,x
        sta sn
        cmp #5
        jcs lv8
lv2:    lda top1                        ; the highest tile
        asl
        beq lv3
        cmp sm
        beq :+
        bcs lv3
:       sta top1
        inc topn
        bne lv2
lv3:    lda sm
        eor top1
        tax                             ; the others: their number, and the row of this size
        ldy topn
        lda rtile_,y
        ldy sn
        clc
        adc TRO,y
        tay
        lda ixsl,x
        clc
        adc TRL,y
        sta ix
        lda ixsh,x
        adc TRH,y
        sta ix+1
        ldx sm
        sta ixsh,x
        tay
        lda ix
        sta ixsl,x
        lda LBK,y
        sta W8
        lda LPG,y
        sta np+1
        ldy ix
        lda (np),y
        ldy #0
        cmp #$80
        bcc :+
        dey
:       sta val
        sty val+1
; into the sums: by size, with each tile, with each two. The rows of a size: 8 * size, 64 * (size - 1)
        ldy sn
        lda val
        clc
        adc totl,y
        sta totl,y
        lda val+1
        adc toth,y
        sta toth,y
        lda S8,y
        sta seg
        lda S64,y
        sta te
        ldx #0
        ldy #0
        lda sm
lv4:    lsr
        bcc :+
        stx at,y
        iny
:       inx
        cpx nrack_
        bcc lv4
        dey
        sty ii
lv5:    ldy ii
        lda at,y
        sta tt
        clc
        adc seg
        tax
        lda val
        clc
        adc q1l,x
        sta q1l,x
        lda val+1
        adc q1h,x
        sta q1h,x
        lda te
        clc
        adc tt
        sta tt
lv6:    dey
        bmi lv7
        ldx at,y
        lda S8,x
        clc
        adc tt
        tax
        lda val
        clc
        adc q2l,x
        sta q2l,x
        lda val+1
        adc q2h,x
        sta q2h,x
        jmp lv6
lv7:    dec ii
        bpl lv5
; a leave: four times that
        asl val
        rol val+1
        asl val
        rol val+1
        lda sm
        jsr putlv
lv8:    lda sm
        cmp full_
        beq lv9
        inc sm
        jmp lv1
; ---- five and six: weighted sums over their parts
lv9:    lda full_
        sta sm
vv1:     ldx sm
        lda CNT2,x
        sta sn
        cmp #5
        jcc vv9
        cmp #7
        jcs vv9
        lda #7                          ; the tiles used: none, one or two
        sta at
        sta at+1
        lda sm
        eor full_
        ldx #0
        ldy #0
:       lsr
        bcc :+
        stx at,y
        iny
:       inx
        cpx nrack_
        bcc :--
        lda #0
        sta acc
        sta acc+1
        sta acc+2
        lda #4
        sta ii
vv2:     ldy ii
        lda totl,y
        sta val
        lda toth,y
        sta val+1
        lda at
        cmp #7
        bcs vv4
        lda S8,y
        sta seg
        clc
        adc at
        tax
        jsr subq1
        lda at+1
        cmp #7
        bcs vv4
        clc
        adc seg
        tax
        jsr subq1
        ldy ii
        ldx at
        lda S64,y
        clc
        adc S8,x
        adc at+1
        tax
        lda val
        clc
        adc q2l,x
        sta val
        lda val+1
        adc q2h,x
        sta val+1
vv4:     lda sn                          ; the weight
        sec
        sbc #5
        asl
        asl
        clc
        adc ii
        tax
        lda WS-1,x
        sta sgn
        lda val+1
        bpl :+
        lda #0
        sec
        sbc val
        sta val
        lda #0
        sbc val+1
        sta val+1
        lda sgn
        eor #$80
        sta sgn
:       lda val
        sta MA
        lda WL-1,x
        sta MB
        lda MA
        sta ix
        lda MB
        sta ix+1
        lda val+1
        sta MA
        lda MA
        clc
        adc ix+1
        sta ix+1
        lda MB
        adc #0
        sta cc
        lda val
        sta MA
        lda WH-1,x
        sta MB
        lda MA
        clc
        adc ix+1
        sta ix+1
        lda MB
        adc cc
        sta cc
        lda val+1
        sta MA
        lda MA
        clc
        adc cc
        sta cc
        lda sgn
        bmi :+
        lda ix
        clc
        adc acc
        sta acc
        lda ix+1
        adc acc+1
        sta acc+1
        lda cc
        adc acc+2
        sta acc+2
        jmp vv6
:       lda acc
        sec
        sbc ix
        sta acc
        lda acc+1
        sbc ix+1
        sta acc+1
        lda acc+2
        sbc cc
        sta acc+2
vv6:     dec ii
        jne vv2
        ldy #2                          ; * 4 / 256
:       asl acc
        rol acc+1
        rol acc+2
        dey
        bne :-
        ldy sn
        lda acc+1
        clc
        adc WK-5,y
        sta val
        lda acc+2
        adc WK-5,y                      ; 0 or -1
        sta val+1
        lda sm
        jsr putlv
vv9:     dec sm
        jne vv1
        lda nrack_
        cmp #7
        bne lv12
        lda #0
        sta lval_
        sta lval_+1
        lda nerf_
        bne lv12
        lda inbag_
        cmp #7
        bcc lv12
        jsr pools
; the best leave of every size
lv12:   lda #0
        sta sm
b1:     ldx sm
        ldy CNT2,x
        cpy #6
        bcc :+
        bne b3
        lda nrack_
        cmp #7
        bne b3
:       txa
        eor full_
        asl
        tax
        lda blo,y
        cmp lval_,x
        lda bhi,y
        sbc lval_+1,x
        bvc :+
        eor #$80
:       bpl b3
        lda lval_,x
        sta blo,y
        lda lval_+1,x
        sta bhi,y
b3:     lda sm
        cmp full_
        beq :+
        inc sm
        jmp b1
:       ldx #0
        ldy #0
:       lda blo,x
        sta bestl_,y
        iny
        lda bhi,x
        sta bestl_,y
        iny
        inx
        cpx #8
        bcc :-
        rts
subq1:  lda val
        sec
        sbc q1l,x
        sta val
        lda val+1
        sbc q1h,x
        sta val+1
        rts
; val is what set A left is worth
putlv:  eor full_
        asl
        tax
        lda val
        sta lval_,x
        lda val+1
        sta lval_+1,x
        rts

; ---- the pool: what is left to draw is not a full bag (engine.c, pool_weights, and leaves_n.h)
pools:  ldx #26
:       lda DIST,x
        sec
        sbc rk_,x
        sta unl,x
        dex
        bpl :-
        ldy #0
po1:    lda let_,y
        beq :+
        bpl po2
        lda #0
po2:    tax
        dec unl,x
:       iny
        cpy #240
        bcc po1
        lda #0
        ldx #26
        clc
:       adc unl,x
        dex
        bpl :-
        tax                             ; 65535 / unseen, times 0 to 12, / 64
        lda RECL,x
        sta cc
        lda RECH,x
        sta cc+1
        lda #32
        sta ix
        lda #0
        sta ix+1
        ldx #0
po3:    lda ix+1                        ; / 64: * 4, the upper two bytes
        sta mul+13,x
        lda ix
        asl
        rol mul+13,x
        lda #0
        rol
        sta val
        lda ix
        asl
        asl
        rol mul+13,x
        rol val
        lda mul+13,x
        sta mul,x
        lda val
        sta mul+13,x
        lda ix
        clc
        adc cc
        sta ix
        lda ix+1
        adc cc+1
        sta ix+1
        inx
        cpx #13
        bcc po3
; the weights: size, and how to take them. acc: 128 times their sum, for the leaves are read as 0 to 255
        lda #0
        sta r0
        sta r0+1
        ldx #26
po4:    ldy unl,x
        lda mul,y
        sec
        sbc SHARE,x
        sta pwl,x
        lda mul+13,y
        sbc #0
        sta pwh,x
        lda pwl,x
        clc
        adc r0
        sta r0
        lda pwh,x
        adc r0+1
        sta r0+1
        lda pwh,x
        bmi :+
        beq po5
        sta pwh,x                       ; 256 or more: 2 up, the upper byte is that less 1
        inc pwh,x
        bne po6
:       lda #0
        sec
        sbc pwl,x
        sta pwl,x
        lda #$80                        ; below 0
        sta pwh,x
        bne po6
po5:    lda pwl,x
        beq po6
        inc pwh,x
po6:    dex
        bpl po4
        lda #0                          ; - 128 * the sum
        sta cc
        lda r0+1
        cmp #$80
        ror
        sta cc+1                        ; / 2 * 256
        lda r0
        ror
        sta seg
        lda #0
        ror
        sta kj
        lda #0
        sec
        sbc kj
        sta kj
        lda #0
        sbc seg
        sta seg
        lda #0
        sbc cc+1
        sta te                          ; te seg kj
        lda te
        pha
        lda seg
        pha
        lda kj
        pha
        lda #0
        sta np
        sta sm
        ldx #5                          ; tiles followed by the same again
        lda #0
:       ldy rtile_+1,x
        sty sgn
        ldy rtile_,x
        cpy sgn                         ; carry: equal, or more, which cannot be
        rol
        dex
        bpl :-
        sta dup
; sets left of up to three tiles: the leaves with one tile more
pm1:    ldx sm
        lda CNT2,x
        sta sn
        txa                             ; one of two equal tiles, the second: as with the first
        lsr
        and dup
        sta sgn
        txa
        eor #$FF
        and sgn
        beq pm1b
        sta sgn                         ; the lowest such place, and the one after
        eor #$FF
        clc
        adc #1
        and sgn
        sta sgn
        asl
        ora sgn
        eor sm
        tax
        lda fsl,x
        ldy fsh,x
        jsr setf
        ldx sn
        ldy PF,x
        bne :+
        jmp pm40
:       cpx #5
        bcc :+
        jsr by13                        ; five: a part of the sum itself is kept
:       jmp pm30
pm1b:   lda sn
        cmp #4
        bcc :+
        jmp pm20
:       tsx
        lda $0101,x
        sta acc
        lda $0102,x
        sta acc+1
        lda $0103,x
        sta acc+2
        ldx #0
        ldy #0
        lda sm
:       lsr
        bcc :+
        sta te
        lda rtile_,x
        sta ps,y
        lda te
        iny
:       inx
        cpx #7
        bcc :--
        lda #26
        sta ps,y
        sty na                          ; places for the tile: before na, .. 0 of them
; the tile goes at place na: those before it in their rows, those after a row up
pm2:    lda #0
        sta cc
        sta cc+1
        ldx sn
        dex
        bmi pm4
pm3:    txa
        tay
        cpx na
        bcc :+
        iny
:       lda ps,x
        clc
        adc TRO+1,y
        tay
        lda TRL,y
        clc
        adc cc
        sta cc
        lda TRH,y
        adc cc+1
        sta cc+1
        dex
        bpl pm3
pm4:    ldy na
        lda TRO+1,y
        clc
        adc #<TRL
        sta r0
        lda #>TRL
        adc #0
        sta r0+1
        lda TRO+1,y
        clc
        adc #<TRH
        sta r1
        lda #>TRH
        adc #0
        sta r1+1
        lda #255                        ; from the tile ps[na] down to one over ps[na - 1]
        cpy #0
        beq :+
        lda ps-1,y
:       sta te
        lda ps,y
        cmp te
        jeq pm9
        sta tt
; the first and the last in the same bank, as mostly: then only the address has to be worked out
        tay
        lda (r0),y
        clc
        adc cc
        lda (r1),y
        adc cc+1
        sta kj
        ldy te
        iny
        lda (r0),y
        clc
        adc cc
        lda (r1),y
        adc cc+1
        eor kj
        and #$60
        jne pm5a
        ldx kj
        lda LBK,x
        sta W8
        txa                             ; upper byte + page, for a number's upper byte
        and #$60
        eor #$FF
        sec
        adc cc+1
        clc
        adc #$80
        sta seg
        ldy tt
pf1:    ldx pwh,y
        beq pf3
        clc
        lda (r0),y
        adc cc
        sta np
        lda (r1),y
        adc seg
        sta np+1
        sty tt
        ldy #0
        lda (np),y
        ldy tt
        eor #$80
        sta MA
        lda pwl,y
        sta MB
        txa
        bmi pf2
        clc
        lda MA
        adc acc
        sta acc
        lda MB
        adc acc+1
        sta acc+1
        bcs pf4
pf5:    cpx #2
        bcs pf6
pf3:    dey
        cpy te
        bne pf1
        beq pf9
pf4:    inc acc+2
        bne pf5
        beq pf5
pf2:    sec
        lda acc
        sbc MA
        sta acc
        lda acc+1
        sbc MB
        sta acc+1
        bcs pf3
        dec acc+2
        jmp pf3
pf6:    dex                             ; 256 or more: and the upper byte
        stx MB
        clc
        lda MA
        adc acc+1
        sta acc+1
        lda MB
        adc acc+2
        sta acc+2
        jmp pf3
pf9:    lda #0
        sta np
        jeq pm9
; more than one bank
pm5a:   ldy tt
pm5:    lda pwh,y
        beq pm8
        sta sgn
        lda (r0),y
        clc
        adc cc
        sta ix
        lda (r1),y
        adc cc+1
        tax
        lda LBK,x
        sta W8
        lda LPG,x
        sta np+1
        sty tt
        ldy ix
        lda (np),y
        eor #$80
        ldy tt
        sta MA
        lda pwl,y
        sta MB
        lda sgn
        bmi pm6
        lda MA
        clc
        adc acc
        sta acc
        lda MB
        adc acc+1
        sta acc+1
        bcc :+
        inc acc+2
:       lda sgn
        cmp #2
        bcs pm7
pm8:    dey
        cpy te
        bne pm5
        beq pm9
pm6:    lda acc
        sec
        sbc MA
        sta acc
        lda acc+1
        sbc MB
        sta acc+1
        bcs pm8
        dec acc+2
        jmp pm8
pm7:    sbc #1
        sta MB
        lda MA
        clc
        adc acc+1
        sta acc+1
        lda MB
        adc acc+2
        sta acc+2
        jmp pm8
pm9:    dec na
        bmi :+
        jmp pm2
:       lda acc+1
        ldy acc+2
        jsr setf
        lda #7
        sec
        sbc sn
        tay
        jmp pm30
; four tiles: the mean of what they are with one less. Five: the same once more, of those
pm20:   cmp #6
        jcs pm40
        lda #0
        sta val
        sta val+1
        ldx #6
:       lda BIT2,x
        and sm
        beq :+
        eor sm
        tay
        lda fsl,y
        clc
        adc val
        sta val
        lda fsh,y
        adc val+1
        sta val+1
:       dex
        bpl :--
        lda sn
        cmp #5
        beq pm25
        lda val+1
        cmp #$80
        ror
        ror val
        cmp #$80
        ror
        ror val
        tay
        lda val
        jsr setf
        ldy #3
        jmp pm30
pm25:   lda val
        ldy val+1
        jsr setf
        jsr by13
        ldy #1
        jmp pm30
by13:   ldx val+1                       ; * 13 / 32: * 8 + * 4 + 1
        lda val
        ldy #2
:       asl val
        rol val+1
        dey
        bne :-
        sta ix
        stx ix+1
        lda val
        clc
        adc ix
        sta ix
        lda val+1
        adc ix+1
        sta ix+1
        asl val
        rol val+1
        lda val
        clc
        adc ix
        sta val
        lda val+1
        adc ix+1
        ldy #5
:       cmp #$80
        ror
        ror val
        dey
        bne :-
        sta val+1
        iny
        rts
; Y times val is added to what the set left is worth
pm30:   lda sm
        eor #127
        asl
        tax
:       lda lval_,x
        clc
        adc val
        sta lval_,x
        lda lval_+1,x
        adc val+1
        sta lval_+1,x
        dey
        bne :-
pm40:   inc sm
        lda sm
        cmp #127
        bcs :+
        jmp pm1
:       pla
        pla
        pla
        rts
setf:   ldx sm
        sta val
        sta fsl,x
        tya
        sta val+1
        sta fsh,x
        rts

; ================================================================ tables
; the leave of tiles s0 <= s1 .. has the number of the sum of row i at s i; the sizes' beginnings are in the rows
.macro  TRI f
        .repeat 27, T
        .byte f (T)
        .endrepeat
        .repeat 27, T
        .byte f (27 + (T) * (T+1) / 2)
        .endrepeat
        .repeat 27, T
        .byte f (405-27 + (T) * (T+1) * (T+2) / 6)
        .endrepeat
        .repeat 27, T
        .byte f (4059-405 + (T) * (T+1) / 2 * (T+2) / 3 * (T+3) / 4)
        .endrepeat
.endmacro
        .align 256
SWT:    .repeat 256, I
        .byte ((I << 4) | (I >> 4)) & 255
        .endrepeat
TRL:    TRI <
TRH:    TRI >
BK2:    .repeat 256, I
        .byte I >> 5
        .endrepeat
LBK:    .repeat 128, I                  ; the leaves' table by page: its bank; where
        .byte $80 | (LVBANK + (I >> 5))
        .endrepeat
LPG:    .repeat 128, I
        .byte $80 | (I & 31)
        .endrepeat
RECL:   .byte 0
        .repeat 100, I
        .byte <(65535 / (I+1))
        .endrepeat
RECH:   .byte 0
        .repeat 100, I
        .byte >(65535 / (I+1))
        .endrepeat
CNT2:   .repeat 128, I
        .byte (I&1)+(I>>1&1)+(I>>2&1)+(I>>3&1)+(I>>4&1)+(I>>5&1)+(I>>6&1)
        .endrepeat
NEXTR2: .repeat 24, I
        .byte $80 | (((I >> 3) + 1) .mod REGS) * 8
        .endrepeat
PF:     .byte 7, 6, 5, 4, 3, 1, 0, 0  ; how often a set's f counts, by size
TRO:    .byte 0, 0, 27, 54, 81          ; by size
S8:     .byte 0, 8, 16, 24, 32, 40, 48
S64:    .byte 0, 0, 64, 128, 192
BIT2:   .byte 1,2,4,8,16,32,64,128
FULLT:  .byte 0,1,3,7,15,31,63,127
PVALS:  .byte 10,8,5,4,3,2,1,0
DIST:   .byte 2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1
SHARE:  .byte 21,92,21,21,41,123,21,31,21,92,10,10,41,20,61,82,21,10,61,41,61,41,20,20,10,21,10
PTV:    .byte 0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0,0,0,0,0
; the weights of the parts of 1 to 4 tiles, for 5 and for 6, 256ths; and the constant
.macro  WEI f
.ifdef CSW24
        .byte f 188, f 214, f 234, f 248, f 638, f 569, f 429, f 235
.else
        .byte f 140, f 184, f 218, f 241, f 368, f 429, f 369, f 218
.endif
.endmacro
WL:     WEI <
WH:     WEI >
WS:     .byte $80, 0, $80, 0, $80, 0, $80, 0
.ifdef CSW24
WK:     .byte 0, 255
.else
WK:     .byte 0, 255
.endif
