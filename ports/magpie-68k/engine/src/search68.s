| The hot loops of the engine for the 68000. Each does what the C function named beside it does: search68.h, cross68.h
| A square (Sq) is 16 bytes, a line's squares in a row:
    .set SET, 0             | letters that fit, bit = letter; of a square with a tile, that letter's
    .set PTS, 4             | points table for its letter bonus: eighths, words by letter
    .set CROSS, 8           | points of the word across, eighths, or -1
    .set WORD, 10           | word bonus: 0, 1 double, 2 triple
    .set TILE, 12           | the tile there
    .set LAID, 13           | the tile this play lays
    .set TPTS, 14           | points of the tile there
| A set of tiles used (St) is 8 bytes: what it adds to the score, itself, the tiles left, their letters
    .set LEFT, 3
    .set LETTERS, 4
| GEN
    .set LIM, 4             | the last square worth reaching (the equity to beat is at 0)
    .set CONN, 8            | no word ends before this
    .set DPL, 16            | the plane of letters
    .set KPL, 20            | the plane of children
    .set WRAP, 24           | regions << 16
    .set SLOT, 28           | the places in the set of a letter's tiles
    .set TAKE, 60           | by set: 8 x its highest bit
| An arc's byte is H E A letter. btst and bset take the bit number modulo 32, so the whole byte serves as the letter
|
| a0 past the arc read  a1 St  a2 square  a3 letters + 1  a4 children  a5 scratch  a6 GEN
| d0 arc  d3 word multiplier - 1  d4 main word  d5 words across  d6 $10000  d7 letters to try
    .text
    .globl  from68, level68, ends68, fits68

| a0 = the list the arc d0 leads to; to \none if there is none. Uses d1, d2
    .macro CHILD none to=%a0
    move.l  %a0, %d1
    sub.l   %a3, %d1
    move.l  %d1, %d2
    add.l   %d1, %d1
    move.w  (%a4,%d1.l), %d2
    beq     \none
    tst.b   %d0
    bpl.s   88f
    add.l   %d6, %d2
    cmp.l   WRAP(%a6), %d2
    bcs.s   88f
    swap    %d2
    clr.w   %d2
    swap    %d2
88:  lea     -1(%a3,%d2.l), \to
    .endm
| adds the tile's points in d2, and the word across
    .macro SCORE
    add.w   %d2, %d4
    move.w  WORD(%a2), %d1
    bne.s   97f
    move.w  CROSS(%a2), %d1
    bmi.s   99f
    add.w   %d2, %d1
    add.w   %d1, %d5
    bra.s   99f
97:  subq.w  #1, %d1
    bne.s   98f
    add.w   %d3, %d3                | double: 2(w+1)-1
    addq.w  #1, %d3
    move.w  CROSS(%a2), %d1
    bmi.s   99f
    add.w   %d2, %d1
    add.w   %d1, %d1
    add.w   %d1, %d5
    bra.s   99f
98:  move.w  %d3, %d1                | triple: 3(w+1)-1
    add.w   %d3, %d3
    add.w   %d1, %d3
    addq.w  #2, %d3
    move.w  CROSS(%a2), %d1
    bmi.s   99f
    add.w   %d2, %d1
    add.w   %d1, %d5
    add.w   %d1, %d1
    add.w   %d1, %d5
99:
    .endm
| a word ends at a2: if it is enough, record68 has it
    .macro WORDEND
    btst    #5, %d0
    beq.s   63f
    tst.b   16+TILE(%a2)
    bne.s   63f
    move.w  %d4, %d1
    move.w  %d3, %d2
    beq.s   62f
61:  add.w   %d4, %d1
    subq.w  #1, %d2
    bne.s   61b
62:  add.w   %d5, %d1
    add.w   (%a1), %d1
    cmp.w   (%a6), %d1
    ble.s   63f
    bsr     enough
63:
    .endm
enough:
    cmpa.l  CONN(%a6), %a2
    bcs.s   1f
    movem.l %d0/%a0-%a1, -(%sp)
    ext.l   %d1
    move.l  %d1, -(%sp)
    move.l  %a1, -(%sp)
    move.l  %a2, -(%sp)
    jsr     record68
    lea     12(%sp), %sp
    movem.l (%sp)+, %d0/%a0-%a1
1:  rts

| ---- on(): from list a0 on square a2
through:                            | the board has a tile here
    move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   1f
    add.b   %d0, %d0
    bpl.s   through
    rts
1:  add.w   TPTS(%a2), %d4
    WORDEND
    cmpa.l  LIM(%a6), %a2
    bcc.s   ret
    CHILD   ret
    lea     16(%a2), %a2
on:
    move.l  (%a2), %d7
    tst.b   TILE(%a2)
    bne.s   through
    move.l  LETTERS(%a1), %d1
    btst    #0, %d1
    bne.s   loop                    | a blank fits whatever does
    and.l   %d1, %d7
    beq.s   ret
loop:
    move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   hit
next:
    add.b   %d0, %d0
    bpl.s   loop
ret:
    rts
hit:
    moveq   #31, %d1
    and.b   %d0, %d1
    moveq   #0, %d2
    move.b  SLOT(%a6,%d1.w), %d2
    and.b   LEFT(%a1), %d2
    beq     blank
    movem.l %d0/%d3-%d5/%d7/%a0-%a2, -(%sp)
    move.b  %d1, LAID(%a2)
    add.w   %d2, %d2
    adda.w  TAKE(%a6,%d2.w), %a1
    movea.l PTS(%a2), %a5
    add.w   %d1, %d1
    move.w  (%a5,%d1.w), %d2
    SCORE
    WORDEND
    cmpa.l  LIM(%a6), %a2
    bcc     1f
    CHILD   1f
    lea     16(%a2), %a2
    bsr     on
1:  movem.l (%sp)+, %d0/%d3-%d5/%d7/%a0-%a2
blank:
    moveq   #0, %d2
    move.b  SLOT(%a6), %d2
    and.b   LEFT(%a1), %d2
    beq     2f
    movem.l %d0/%d3-%d5/%d7/%a0-%a2, -(%sp)
    moveq   #31, %d1
    and.b   %d0, %d1
    tas     %d1
    move.b  %d1, LAID(%a2)
    add.w   %d2, %d2
    adda.w  TAKE(%a6,%d2.w), %a1
    moveq   #0, %d2
    SCORE
    WORDEND
    cmpa.l  LIM(%a6), %a2
    bcc     1f
    CHILD   1f
    lea     16(%a2), %a2
    bsr     on
1:  movem.l (%sp)+, %d0/%d3-%d5/%d7/%a0-%a2
2:  cmpa.l  LIM(%a6), %a2
    bls     next
    rts

| ---- from_c(p, e, want, a, q)
from68:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the arguments are at 48
    lea     GEN, %a6
    movea.l DPL(%a6), %a3
    addq.l  #1, %a3
    movea.l KPL(%a6), %a4
    moveq   #1, %d6
    swap    %d6
    movea.l 48(%sp), %a0
    cmpa.l  52(%sp), %a0
    bcc     9f
    addq.l  #4, %a0
    move.l  56(%sp), %d7
1:  move.l  (%a0), %d0                  | the last entry is followed by more or by nothing: a count would not fit a word's sign, so by address
    lea     12(%a0), %a0
    and.l   %d7, %d0
    bne.s   3f
2:  cmpa.l  52(%sp), %a0
    bcs.s   1b
9:  movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
3:  move.l  %a0, -(%sp)                 | the arguments are at 52
    lea     -16(%a0), %a1               | the entry
    moveq   #0, %d3
    moveq   #0, %d4
    moveq   #0, %d5
    movea.l 68(%sp), %a2
    moveq   #0, %d2
    move.b  10(%a1), %d2
    move.l  (%a1), %d0                  | its node
    move.l  64(%sp), %d7
    cmpa.l  %d7, %a2
    beq.s   8f
    movea.l pre68, %a0
4:  moveq   #0, %d1                     | its tiles, the last first
    move.b  11(%a1), %d1
    lea     -16(%a2), %a2
    move.b  %d1, LAID(%a2)
    bmi.s   5f
    movea.l PTS(%a2), %a5
    add.w   %d1, %d1
    add.w   (%a5,%d1.w), %d4
5:  move.w  WORD(%a2), %d1
    beq.s   7f
    add.w   %d3, %d3
    addq.w  #1, %d3
    subq.w  #1, %d1
    beq.s   7f
    move.w  %d3, %d1                    | triple from the double: 3(w+1)-1 = (2(w+1)-1) + (w+1)
    addq.w  #1, %d1
    lsr.w   #1, %d1
    add.w   %d1, %d3
7:  moveq   #0, %d1
    move.w  8(%a1), %d1
    lea     (%a0,%d1.l), %a1
    cmpa.l  %d7, %a2
    bne.s   4b
8:  movea.l %d0, %a0
    lsl.w   #3, %d2
    lea     st68, %a1
    adda.w  %d2, %a1
    movea.l 68(%sp), %a2
    lea     -1(%a3,%a0.l), %a0
    bsr     on
    movea.l (%sp)+, %a0
    move.l  56(%sp), %d7
    tst.l   LIM(%a6)
    bne     2b
    bra     9b

| ---- level_c(p, e, q, mask): d0 = the end, or 0
| a2 p  a5 q  d5 the entry's from  d4 letters left there  d3 the child's letters
level68:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the arguments are at 48
    lea     GEN, %a6
    movea.l DPL(%a6), %a3
    addq.l  #1, %a3
    movea.l KPL(%a6), %a4
    moveq   #1, %d6
    swap    %d6
    movea.l 48(%sp), %a2
    movea.l 56(%sp), %a5
1:  cmpa.l  52(%sp), %a2
    bcc     8f
    move.l  4(%a2), %d7
    and.l   60(%sp), %d7
    moveq   #0, %d0
    move.b  10(%a2), %d0
    lsl.w   #3, %d0
    lea     st68, %a1
    adda.w  %d0, %a1
    move.l  LETTERS(%a1), %d4
    btst    #0, %d4
    bne.s   2f
    and.l   %d4, %d7
    beq     7f
2:  tst.l   %d7
    beq     7f
    move.l  %a2, %d5
    sub.l   pre68, %d5
    movea.l (%a2), %a0
    lea     -1(%a3,%a0.l), %a0
3:  move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   4f
31: add.b   %d0, %d0
    bpl.s   3b
7:  lea     12(%a2), %a2
    bra.s   1b
4:  CHILD   6f, %a1
    move.l  %d2, %d4                    | the child's number
    moveq   #0, %d3
5:  move.b  (%a1)+, %d1
    bset    %d1, %d3
    add.b   %d1, %d1
    bpl.s   5b
    moveq   #0, %d1
    move.b  10(%a2), %d1                | St again
    lsl.w   #3, %d1
    lea     st68, %a1
    adda.w  %d1, %a1
    moveq   #31, %d1
    and.b   %d0, %d1
    moveq   #0, %d2
    move.b  SLOT(%a6,%d1.w), %d2
    and.b   LEFT(%a1), %d2
    beq.s   51f
    bsr.s   entry
51: moveq   #0, %d2
    move.b  SLOT(%a6), %d2
    and.b   LEFT(%a1), %d2
    beq.s   52f
    tas     %d1
    bsr.s   entry
52: move.l  pre68, %d1
    add.l   #(5400-2)*12, %d1           | PRES - 2
    cmpa.l  %d1, %a5
    bhi.s   9f
6:  add.b   %d0, %d0
    bpl     3b
    bra     7b
8:  move.l  %a5, %d0
    bra.s   10f
9:  moveq   #0, %d0
10: movea.l %d0, %a0                    | a pointer comes back in a0, says this compiler; in d0, say others
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
entry:                                  | the tile d1 from the places d2
    move.l  %d4, (%a5)+
    move.l  %d3, (%a5)+
    move.w  %d5, (%a5)+
    add.w   %d2, %d2
    move.w  TAKE(%a6,%d2.w), %d2
    lsr.w   #3, %d2
    or.b    2(%a1), %d2
    move.b  %d2, (%a5)+
    move.b  %d1, (%a5)+
    rts

| ---- ends_c, on a board with tiles (square of FIT, where its bound goes): d0 = the last square a word may end at, counted from the first, or 255
| a0 square  a1 bound  a2 -> keepval of the tiles left  a3 a4 a5 -> dsum by free tiles, on DL or better, on TL
| d2 fixed points  d3 points across  d4 word multiplier  d5 a1 after the last bound, 0 none  d6 tiles left to lay
    .macro GROW skip
    subq.l  #2, %a2
    move.b  1(%a0), %d1
    subq.b  #1, %d1
    beq.s   43f
    move.w  %d4, %d7
    add.w   %d4, %d4
    subq.b  #1, %d1
    beq.s   43f
    add.w   %d7, %d4
43:  subq.b  #4, %d0                     | the kind, less 1
    beq.s   \skip
    addq.l  #1, %a3
    addq.b  #2, %d0
    bmi.s   45f
    addq.l  #1, %a4
    beq.s   45f
    addq.l  #1, %a5
45:
    .endm
ends68:
    movem.l %d2-%d7/%a2-%a5, -(%sp)
    movem.l 44(%sp), %a0-%a1
    lea     dsum, %a3
    movea.l %a3, %a4
    movea.l %a3, %a5
    moveq   #0, %d6
    move.b  nrack, %d6
    lea     keepval, %a2
    adda.w  %d6, %a2
    adda.w  %d6, %a2
    moveq   #0, %d2
    moveq   #0, %d3
    moveq   #1, %d4
    moveq   #0, %d5
    moveq   #0, %d0
open:                                   | nothing on the board touched yet
    move.b  (%a0), %d0
    beq     none
    move.w  #-32000, (%a1)+
    subq.b  #1, %d0
    beq     tile
    subq.w  #1, %d6
    bmi.s   none
    GROW    1f
    addq.l  #8, %a0
    bra.s   open
1:  add.w   2(%a0), %d2
    add.w   4(%a0), %d3
    addq.l  #8, %a0
    bra.s   bound
none:
    move.l  #255, %d0
    bra     out
square:
    move.b  (%a0), %d0
    beq     back
    move.w  #-32000, (%a1)+
    subq.b  #1, %d0
    beq.s   tile
    subq.w  #1, %d6
    bmi     back
    GROW    1f
    addq.l  #8, %a0
    bra.s   bound
1:  add.w   2(%a0), %d2
    add.w   4(%a0), %d3
    addq.l  #8, %a0
    bra.s   bound
tile:
    add.w   2(%a0), %d2
    addq.l  #8, %a0
    cmpa.l  #keepval, %a2               | with no tile laid it is no play yet. (keepval + 2 nrack is where a2 starts)
    move.l  %a2, %d1
    sub.l   #keepval, %d1
    lsr.w   #1, %d1
    cmp.b   nrack, %d1
    beq.s   square
bound:
    cmpi.b  #1, (%a0)                   | a tile next: the word goes on
    beq.s   square
    moveq   #0, %d0
    move.b  (%a3), %d0
    moveq   #0, %d1
    move.b  (%a4), %d1
    add.w   %d1, %d0
    move.b  (%a5), %d1
    add.w   %d1, %d0
    add.w   %d2, %d0
    cmpi.w  #1, %d4
    beq.s   1f
    mulu.w  %d4, %d0
1:  add.w   %d3, %d0
    lsl.w   #3, %d0
    add.w   (%a2), %d0
    move.w  %d0, -2(%a1)
    move.l  %a1, %d5
    bra     square
back:                                   | the best from each square on
    tst.l   %d5
    beq     none
    movea.l %d5, %a1
    move.l  %a1, %d0
    move.l  48(%sp), %d1
    sub.l   %d1, %d0
    lsr.w   #1, %d0
    move.w  %d0, %d1
    subq.w  #1, %d1
    move.w  #-32000, %d2
2:  move.w  -(%a1), %d3
    cmp.w   %d2, %d3
    ble.s   3f
    move.w  %d3, %d2
3:  move.w  %d2, (%a1)
    dbra    %d1, 2b
    subq.w  #1, %d0
out:
    movem.l (%sp)+, %d2-%d7/%a2-%a5
    rts

| ---- fits_c(first tile, hole, last tile): d0 = the letters that make a word
| d3 the answer  d7 the letter sought  a2 tile  a5 the hole  d5 the arc in the hole, a1 past it
    .macro FIND none                    | the arc for the tile at (a2)+ in list a0
    moveq   #0, %d7
    move.b  (%a2)+, %d0
    bset    %d0, %d7
31:  move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   32f
    add.b   %d0, %d0
    bpl.s   31b
    bra     \none
32:
    .endm
fits68:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the arguments are at 48
    lea     GEN, %a6
    movea.l d68, %a3
    addq.l  #1, %a3
    movea.l k68, %a4
    move.l  wrap68, WRAP(%a6)
    moveq   #1, %d6
    swap    %d6
    moveq   #0, %d3
    movea.l 48(%sp), %a2
    movea.l 52(%sp), %a5
    movea.l %a3, %a0                    | the root's list is at 1
3:  cmpa.l  %a5, %a2
    beq.s   4f
    FIND    fdone
    CHILD   fdone
    bra.s   3b
4:  cmpa.l  56(%sp), %a5
    beq.s   6f
    movea.l %a0, %a1
5:  move.b  (%a1)+, %d5
    movea.l %a1, %a0
    move.b  %d5, %d0
    lea     1(%a5), %a2
51: CHILD   53f
    FIND    53f
    cmpa.l  56(%sp), %a2
    bls.s   51b
    btst    #5, %d0
    beq.s   53f
    bset    %d5, %d3
53: add.b   %d5, %d5
    bpl.s   5b
    bra.s   fdone
6:  move.b  (%a0)+, %d0                 | only the end of the word is missing
    btst    #5, %d0
    beq.s   7f
    bset    %d0, %d3
7:  add.b   %d0, %d0
    bpl.s   6b
fdone:
    move.l  %d3, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
