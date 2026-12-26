; At VSTASH: the tiles, 120 words; how many are on the board; for each direction the open squares that a word crosses: square | points << 8 and two words of letters, ended by 255. At most 1024 words: with t tiles
; no more than 225 - t open squares, nor 2 t, so 150 a direction
sq9     = $40
.macro  CRSAT                   ; X, A: the address of square Y's letters, direction dd
        tya
        asl
        tax
        lda dd
        rol
        clc
        adc #>VCRS
.endmacro
e_stash: VWRITE {#<VSTASH}, {#>VSTASH}
        tia let_, $0002, 240
        lda onboard_
        sta VL
        stz VH
        stz dd
        lda #<let_
        sta cp0
        sta cp1
        lda #>let_
        sta cp0+1
        lda #>csc_
        sta cp1+1
es1:    ldy #0
es2:    lda (cp0),y
        bne es3
        lda (cp1),y
        cmp #255
        beq es3
        sty VL
        sta VH
        CRSAT
        st0 #1
        stx VL
        sta VH
        st0 #2
        ldx #2
:       lda VL
        sta sq9
        lda VH
        pha
        lda sq9
        sta VL
        pla
        sta VH
        dex
        bne :-
es3:    iny
        cpy #240
        bcc es2
        st1 #255
        st2 #0
        inc cp0+1
        inc cp1+1
        lda dd
        inc dd
        cmp #0
        beq es1
        rts
e_back: VREAD {#<VSTASH}, {#>VSTASH}
        tai $0002, let_, 240
        lda VL
        sta onboard_
        lda VH
        ldy #0
:       ldx SWT,y
        lda let_,y
        sta let_+256,x
        iny
        cpy #240
        bcc :-
        ldy #0
        jsr nocs
        stz dd
        lda #<csc_
        sta cp1
        lda #>csc_
        sta cp1+1
eb1:    ldy VL
        lda VH
        cpy #255
        beq eb3
        sta (cp1),y
        CRSAT
        st0 #0
        stx VL
        sta VH
        st0 #2
        ldx #2
:       lda VL
        sta sq9
        lda VH
        pha
        lda sq9
        sta VL
        pla
        sta VH
        dex
        bne :-
        bra eb1
eb3:    inc cp1+1
        lda dd
        inc dd
        cmp #0
        beq eb1
        rts
