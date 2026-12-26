| Move generation for the 68000: walks the word graph from one anchor. common/engine.c has the same thing in C (left, right, tiles, lay).
|
| A square is 16 bytes, the line's squares in a row:
    .set SET, 0             | letters that fit (long, bit = letter)
    .set PTS, 4             | points table for its letter bonus: eighths, words by letter
    .set CROSS, 8           | points of the word across, eighths, or -1
    .set WORD, 10           | word bonus: 0, 1 double, 2 triple
    .set TILE, 12           | the tile there
    .set LAID, 13           | the tile this play lays
    .set TPTS, 14           | points of the tile there
| GEN: tiles left by letter, how far a1 moves when one is laid, the equity to beat, the play's first square, the leftmost square allowed
    .set CNT, 0
    .set TAKE, 32
    .set THRESH, 96
    .set FROM, 98
    .set LEFTSQ, 102
| A node's first byte is F E A letter. btst takes its bit number modulo 32, so the whole byte tests the letter's bit; btst leaves N, the F bit.
|
| a0 node  a1 -> value of what is left  a2 square  a4 square after the anchor  a6 GEN
| d0 node's byte  d3 word multiplier - 1  d4 main word  d5 words across  d6 letters on the rack, bit 0 a blank  d7 letters to try
    .text
    .globl gen_left, gen_right
gen_left:                       | (node, square, 0)
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    bsr.s   setup
    bsr     left
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
gen_right:                      | (node, square, points so far)
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    bsr.s   setup
    bsr     right
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
setup:
    lea     GEN, %a6
    move.l  52(%sp), %a0
    move.l  56(%sp), %a2
    move.l  60(%sp), %d4
    lea     fin, %a1
    move.l  gen_after, %a4
    move.l  fmask, %d6
    moveq   #0, %d3
    moveq   #0, %d5
    rts

| lays the letter in d0 from the rack: d2 = its points here
    .macro TAKEN
    moveq   #31, %d1
    and.b   %d0, %d1
    move.b  %d1, LAID(%a2)
    movea.l PTS(%a2), %a3
    subq.b  #1, (%a6,%d1.w)
    bne.s   5f
    bclr    %d1, %d6
    add.w   %d1, %d1
    adda.w  TAKE(%a6,%d1.w), %a1
    move.w  (%a3,%d1.w), %d2
    bra.s   6f
5:  moveq   #0, %d2                 | the rack has another: the bit for this one is further up
    move.b  (%a6,%d1.w), %d2
    add.w   %d1, %d1
    movea.w (%a3,%d1.w), %a3
    move.w  TAKE(%a6,%d1.w), %d1
    lsl.w   %d2, %d1
    adda.w  %d1, %a1
    move.w  %a3, %d2
6:
    .endm
| lays a blank as the letter in d0
    .macro BLANKED
    moveq   #31, %d1
    and.b   %d0, %d1
    bset    #7, %d1
    move.b  %d1, LAID(%a2)
    moveq   #0, %d2
    subq.b  #1, (%a6)
    move.b  (%a6), %d2
    bne.s   5f
    bclr    #0, %d6
5:  move.w  TAKE(%a6), %d1
    lsl.w   %d2, %d1
    adda.w  %d1, %a1
    moveq   #0, %d2
    .endm
| adds the tile's points in d2, and the word across
    .macro SCORE
    add.w   %d2, %d4
    move.w  WORD(%a2), %d1
    bne.s   7f
    move.w  CROSS(%a2), %d1
    bmi.s   9f
    add.w   %d2, %d1
    add.w   %d1, %d5
    bra.s   9f
7:  subq.w  #1, %d1
    bne.s   8f
    add.w   %d3, %d3                | double: 2(w+1)-1
    addq.w  #1, %d3
    move.w  CROSS(%a2), %d1
    bmi.s   9f
    add.w   %d2, %d1
    add.w   %d1, %d1
    add.w   %d1, %d5
    bra.s   9f
8:  move.w  %d3, %d1                | triple: 3(w+1)-1
    add.w   %d3, %d3
    add.w   %d1, %d3
    addq.w  #2, %d3
    move.w  CROSS(%a2), %d1
    bmi.s   9f
    add.w   %d2, %d1
    add.w   %d1, %d5
    add.w   %d1, %d1
    add.w   %d1, %d5
9:
    .endm
| d1 = the play's equity; to \low unless it beats the plays kept
    .macro EQUITY low
    move.w  %d4, %d1
    move.w  %d3, %d2
    beq.s   8f
7:  add.w   %d4, %d1
    subq.w  #1, %d2
    bne.s   7b
8:  add.w   %d5, %d1
    add.w   (%a1), %d1
    cmp.w   THRESH(%a6), %d1
    ble   \low
    .endm
    .macro RECORD to
    movem.l %d0/%a0-%a1, -(%sp)
    ext.l   %d1
    move.l  %d1, -(%sp)
    move.l  %a1, -(%sp)
    pea     \to
    .endm
    .macro RECORDED
    jsr     record68
    lea     16(%sp), %sp
    movem.l (%sp)+, %d0/%a0-%a1
    .endm
| a0 is past the node's first byte, d0: a0 = its list of children; to \none if it has none
    .macro CHILD none
    tst.b   %d0
    bmi.s   7f
    moveq   #0, %d1
    move.b  (%a0), %d1
    beq     \none
    add.w   %d1, %d1
    lea     -1(%a0,%d1.w), %a0
    bra.s   8f
7:  movea.l -1(%a0), %a0
8:
    .endm

| ---- after a tile right of the anchor, points in d2
    .macro GORIGHT done
    SCORE
    btst    #5, %d0
    beq   2f
    tst.b   16+TILE(%a2)
    bne   2f
    EQUITY  2f
    RECORD  (%a2)
    move.l  FROM(%a6), -(%sp)
    RECORDED
2:  CHILD   \done
    lea     16(%a2), %a2
    bsr     right
    .endm
right:                              | the list at a0, on square a2
    move.b  TILE(%a2), %d1
    bne     through
    move.l  (%a2), %d7
    btst    #0, %d6
    bne.s   rloop                   | a blank fits whatever does
    and.l   %d6, %d7
    beq.s   rret
rloop:
    move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   rhit
    bmi.s   rfar
rnear:
    add.b   %d0, %d0
    addq.l  #1, %a0
    bpl.s   rloop
rret:
    rts
rfar:
    add.b   %d0, %d0
    addq.l  #3, %a0
    bpl.s   rloop
    rts
rhit:
    btst    %d0, %d6
    beq     rblank
    movem.l %d0/%d3-%d7/%a0-%a2, -(%sp)
    TAKEN
    GORIGHT rdone
rdone:
    movem.l (%sp)+, %d0/%d3-%d7/%a0-%a2
    moveq   #0, %d1
    move.b  LAID(%a2), %d1
    addq.b  #1, (%a6,%d1.w)
rblank:
    btst    #0, %d6
    beq     rnext
    movem.l %d0/%d3-%d7/%a0-%a2, -(%sp)
    BLANKED
    GORIGHT rbdone
rbdone:
    movem.l (%sp)+, %d0/%d3-%d7/%a0-%a2
    addq.b  #1, (%a6)
rnext:
    tst.b   %d0
    bmi     rfar
    bra     rnear
through:                            | the board has a tile here
    moveq   #31, %d2
    and.b   %d1, %d2
1:  move.b  (%a0)+, %d0
    move.b  %d0, %d1
    eor.b   %d2, %d1
    andi.b  #31, %d1
    beq   3f
    tst.b   %d0
    bpl.s   2f
    addq.l  #2, %a0
2:  add.b   %d0, %d0
    addq.l  #1, %a0
    bpl.s   1b
    rts
3:  add.w   TPTS(%a2), %d4
    btst    #5, %d0
    beq   4f
    tst.b   16+TILE(%a2)
    bne   4f
    EQUITY  4f
    RECORD  (%a2)
    move.l  FROM(%a6), -(%sp)
    RECORDED
4:  CHILD   rret
    lea     16(%a2), %a2
    bra     right

| ---- at the anchor and left of it: words are spelled right to left, then turn at the separator, always first in its list
    .macro GOLEFT done
    SCORE
    btst    #5, %d0
    beq   2f
    tst.b   TILE(%a4)
    bne   2f
    EQUITY  2f
    RECORD  -16(%a4)
    move.l  %a2, -(%sp)
    RECORDED
2:  CHILD   \done
    cmpa.l  LEFTSQ(%a6), %a2
    beq   3f
    movem.l %d3-%d6/%a0-%a2, -(%sp)
    lea     -16(%a2), %a2
    bsr     left
    movem.l (%sp)+, %d3-%d6/%a0-%a2
3:  move.b  (%a0)+, %d0
    moveq   #31, %d1
    and.b   %d0, %d1
    bne     \done
    CHILD   \done
    move.l  %a2, FROM(%a6)
    movea.l %a4, %a2
    bsr     right
    .endm
left:
    move.l  (%a2), %d7
    btst    #0, %d6
    bne.s   lloop
    and.l   %d6, %d7
    beq.s   lret
lloop:
    move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   lhit
    bmi.s   lfar
lnear:
    add.b   %d0, %d0
    addq.l  #1, %a0
    bpl.s   lloop
lret:
    rts
lfar:
    add.b   %d0, %d0
    addq.l  #3, %a0
    bpl.s   lloop
    rts
lhit:
    btst    %d0, %d6
    beq     lblank
    movem.l %d0/%d3-%d7/%a0-%a2, -(%sp)
    TAKEN
    GOLEFT  ldone
ldone:
    movem.l (%sp)+, %d0/%d3-%d7/%a0-%a2
    moveq   #0, %d1
    move.b  LAID(%a2), %d1
    addq.b  #1, (%a6,%d1.w)
lblank:
    btst    #0, %d6
    beq     lnext
    movem.l %d0/%d3-%d7/%a0-%a2, -(%sp)
    BLANKED
    GOLEFT  lbdone
lbdone:
    movem.l (%sp)+, %d0/%d3-%d7/%a0-%a2
    addq.b  #1, (%a6)
lnext:
    tst.b   %d0
    bmi     lfar
    bra     lnear
