| The hot loops of the two-way search for the 68000. Each does what the C function named beside it does: search2.h, cross2.h.
| The walk along a line is written once and made twice, for words read from their start (from2) and from their end (from2b)
| A square (Sq) is 16 bytes, a line's squares in a row:
    .set SET, 0             | letters that fit, bit = letter; of a square with a tile, that letter's
    .set PTS, 4             | points table for its letter bonus: eighths, words by letter
    .set CROSS, 8           | points of the word across, eighths, or -1
    .set KIND, 10           | word bonus: 0, 1 double, 2 triple; + 4 if a word crosses
    .set TILE, 12           | the tile there
    .set LAID, 13           | the tile this play lays
    .set TPTS, 14           | points of the tile there
| A set of tiles used (St) is 8 bytes: what it adds to the score, itself, the tiles left, their letters
    .set LEFT, 3
    .set LETTERS, 4
| An entry (Pre) is 16: node, points, tiles used, the tiles
    .set PSUM, 4
    .set PAT, 6             | 8 x the tiles used
    .set PT, 8
| GEN
    .set LIM, 4             | the last square worth reaching (the equity to beat is at 0)
    .set CONN, 8            | no word ends before this
    .set CUR, 16
    .set SETS, 20
    .set REST, 24
    .set WANT, 28
    .set WM, 32
    .set FIX, 36
    .set SLOT, 84           | the places in the set of a letter's tiles
    .set TAKE, 116          | by set: 8 x its highest bit
    .set ZZ, 372            | the Start
    .set MASK, 376          | the rack's letters
| A side (Side)
    .set ZSETS, 4
    .set ZREST, 8
    .set ZLEV, 12
    .set ZLEVELS, 32
    .set ZFULL, 33
    .set ZSIZE, 34

| An arc is a long: end (the sign) word-ends no-child letter, then the child's address. btst takes the bit number modulo 32, so the whole byte serves as the letter, and leaves the
| sign that the move has set: one read tells whether the letter fits and whether the list ends
|
| a0 arc  a1 St  a2 square  a3 LIM  a4 scratch  a5 the St after a tile  a6 GEN
| d0 arc's byte  d1 d2 d6 scratch  d3 word multiplier - 1  d4 main word  d5 words across  d7 letters to try
    .text
    .globl  from2, from2b, level2, ends2, fits2, before2, starts2

| the first arc of the list whose letter is in d7: on at \hit with a0 at it; past the list, at \none
    .macro SCAN hit none
71: move.b  (%a0), %d0
    btst    %d0, %d7
    bne.s   75f
    bmi     \none
    move.b  4(%a0), %d0
    btst    %d0, %d7
    bne.s   74f
    bmi     \none
    move.b  8(%a0), %d0
    btst    %d0, %d7
    bne.s   73f
    bmi     \none
    move.b  12(%a0), %d0
    btst    %d0, %d7
    bne.s   72f
    bmi     \none
    lea     16(%a0), %a0
    bra.s   71b
72: addq.l  #4, %a0
73: addq.l  #4, %a0
74: addq.l  #4, %a0
75:
    .endm

    .macro WALK name, step, past, notpast, beyond
| a word ends at a2, main word in \main, St \st: if it is enough, record68 has it. d6: scratch
    .macro ENDS\name main, st
    move.w  \main, %d6
    move.w  %d3, %d1
    beq.s   62f
61: add.w   \main, %d6
    subq.w  #1, %d1
    bne.s   61b
62: add.w   %d5, %d6
    add.w   (\st), %d6
    cmp.w   (%a6), %d6
    ble.s   63f
    movea.l \st, %a4
    bsr     enough\name
63:
    .endm
| after a tile: d2 main word, d3 d5 as they are now, a5 St, d0 arc
    .macro AFTER\name
    move.b  %d0, %d1
    add.b   %d1, %d1
    bpl.s   80f
    tst.b   TILE+\step(%a2)
    bne.s   80f
    ENDS\name %d2, %a5
    btst    #5, %d0
    bne     85f
    bra.s   81f
80: add.b   %d1, %d1
    bmi     85f                     | nothing follows
81: cmpa.l  %a3, %a2
    \past   85f
    move.l  SET+\step(%a2), %d1
    tst.b   TILE+\step(%a2)
    bne.s   83f
    and.l   LETTERS(%a5), %d1
    beq.s   85f
    movem.l %d4/%d7/%a0-%a2, -(%sp)
    move.w  %d2, %d4
    move.l  %d1, %d7
    movea.l %a5, %a1
    movea.l (%a0), %a0
    lea     \step(%a2), %a2
    bsr     loop\name
    bra.s   84f
83: movem.l %d4/%d7/%a0-%a2, -(%sp)
    move.w  %d2, %d4
    move.l  %d1, %d7
    movea.l %a5, %a1
    movea.l (%a0), %a0
    lea     \step(%a2), %a2
    bsr     thru\name
84: movem.l (%sp)+, %d4/%d7/%a0-%a2
    move.b  (%a0), %d0
85:
    .endm

enough\name:
    cmpa.l  CONN(%a6), %a2
    \beyond 1f
    movem.l %d0/%d2/%a0-%a1, -(%sp)
    ext.l   %d6
    move.l  %d6, -(%sp)
    move.l  %a4, -(%sp)
    move.l  %a2, -(%sp)
    jsr     record68
    lea     12(%sp), %sp
    movem.l (%sp)+, %d0/%d2/%a0-%a1
    movea.l LIM(%a6), %a3
1:  rts

| ---- on(): the list a0 on square a2, which has a tile
thru\name:
    SCAN    1f, thret\name
1:  add.w   TPTS(%a2), %d4
    add.b   %d0, %d0
    bpl.s   2f
    tst.b   TILE+\step(%a2)
    bne.s   2f
    ENDS\name %d4, %a1
2:  cmpa.l  %a3, %a2
    \past   thret\name
    add.b   %d0, %d0
    bmi.s   thret\name              | nothing follows
    movea.l (%a0), %a0
    lea     \step(%a2), %a2
    move.l  (%a2), %d7
    tst.b   TILE(%a2)
    bne     thru\name
    and.l   LETTERS(%a1), %d7
    bne.s   loop\name
thret\name:
    rts
| and which is open: the letters to try are in d7
loop\name:
    SCAN    hit\name, thret\name
hit\name:
    moveq   #31, %d1
    and.b   %d0, %d1
    moveq   #0, %d2
    move.b  SLOT(%a6,%d1.w), %d2
    and.b   LEFT(%a1), %d2
    beq     blank\name
    move.b  %d1, LAID(%a2)
    add.w   %d2, %d2
    move.w  TAKE(%a6,%d2.w), %d2
    lea     (%a1,%d2.w), %a5
    movea.l PTS(%a2), %a4
    add.w   %d1, %d1
    move.w  (%a4,%d1.w), %d2
    move.w  KIND(%a2), %d1
    bne     special\name
    add.w   %d4, %d2
    AFTER\name
    tst.b   SLOT(%a6)
    bne.s   blank\name
next\name:
    tst.b   %d0
    bmi     thret\name
    addq.l  #4, %a0
    cmpa.l  %a3, %a2                | the limit may have come this side
    \notpast loop\name
    rts
blank\name:
    moveq   #0, %d2
    move.b  SLOT(%a6), %d2
    and.b   LEFT(%a1), %d2
    beq     next\name
    moveq   #31, %d1
    and.b   %d0, %d1
    tas     %d1
    move.b  %d1, LAID(%a2)
    add.w   %d2, %d2
    move.w  TAKE(%a6,%d2.w), %d2
    lea     (%a1,%d2.w), %a5
    move.w  KIND(%a2), %d1
    bne     bspecial\name
    move.w  %d4, %d2
    AFTER\name
    bra     next\name
| a square with a word bonus, or that a word crosses: d2 the tile's points, d1 the kind
bspecial\name:
    moveq   #0, %d2
    bsr.s   sp\name
    bra     next\name
special\name:
    bsr.s   sp\name
    tst.b   SLOT(%a6)
    bne     blank\name
    bra     next\name
sp\name:
    movem.w %d3-%d5, -(%sp)
    subq.w  #4, %d1
    bmi.s   3f
    move.w  %d2, %d6                | crossed
    add.w   CROSS(%a2), %d6
    add.w   %d6, %d5
    subq.w  #1, %d1
    bmi.s   5f
    beq.s   1f
    add.w   %d6, %d5
1:  add.w   %d6, %d5
    subq.w  #1, %d1
    bmi.s   4f
    bra.s   2f
3:  addq.w  #2, %d1                 | not crossed: -1 double, 0 triple
    bmi.s   4f
2:  move.w  %d3, %d1                | triple: 3(w+1)-1
    add.w   %d3, %d3
    add.w   %d1, %d3
    addq.w  #2, %d3
    bra.s   5f
4:  add.w   %d3, %d3                | double: 2(w+1)-1
    addq.w  #1, %d3
5:  add.w   %d4, %d2
    AFTER\name
    movem.w (%sp)+, %d3-%d5
    rts

| ---- from_c(p, q)
| the entry past whose set a0 is; its points with what lies on letter bonuses, and all the walk starts with. \set: the letters to try next
    .macro ENTRY\name set
    move.l  %a0, -(%sp)
    move.l  \set, %d7
    move.l  %a5, CUR(%a6)
    move.w  PSUM(%a5), %d4
    moveq   #0, %d5
    move.w  WM(%a6), %d3
    movea.l (%a5), %a0
    lea     FIX(%a6), %a4
5:  move.w  (%a4)+, %d1
    beq.s   7f
    moveq   #0, %d2
    move.b  (%a5,%d1.w), %d2
    bmi.s   6f
    add.w   %d2, %d2
    add.l   (%a4)+, %d2
    move.l  %d2, %d1
    exg     %d1, %a5
    add.w   (%a5), %d4
    movea.l %d1, %a5
    bra.s   5b
6:  addq.l  #4, %a4
    bra.s   5b
7:
    .endm
    .macro WHERE\name                   | a5 the entry, a1 its tiles' St
    move.l  %a0, %d1
    add.l   %d1, %d1
    add.l   %d1, %d1
    movea.l 52(%sp), %a5
    adda.l  %d1, %a5
    lea     st68, %a1
    adda.w  PAT(%a5), %a1
    .endm
from2\name:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the arguments are at 48
    lea     GEN, %a6
    movea.l LIM(%a6), %a3
    move.l  48(%sp), %d0
    lsl.l   #2, %d0
    movea.l SETS(%a6), %a0
    move.l  %a0, %d1                    | the first argument's place holds: entries less 4 x (sets + 4)
    addq.l  #4, %d1
    lsl.l   #2, %d1
    neg.l   %d1
    add.l   REST(%a6), %d1
    adda.l  %d0, %a0
    movea.l 52(%sp), %a2
    move.l  %d1, 52(%sp)
    move.l  %a2, 48(%sp)
    tst.b   TILE(%a2)
    bne     20f
10: move.l  WANT(%a6), %d7              | the walk goes on on an open square
11: .rept 3
    move.l  (%a0)+, %d0
    and.l   %d7, %d0
    bne.s   12f
    .endr
    move.l  (%a0)+, %d0
    and.l   %d7, %d0
    beq.s   11b
12: tst.l   -4(%a0)
    bmi     9f                          | the end of the level
    WHERE\name
    and.l   LETTERS(%a1), %d0
    beq.s   11b
    ENTRY\name %d0
    bsr     loop\name
    movea.l (%sp)+, %a0
    movea.l 48(%sp), %a2
    cmpa.l  %a3, %a2
    \notpast 10b
    bra     9f
20: move.l  WANT(%a6), %d7              | on a tile
21: .rept 3
    move.l  (%a0)+, %d0
    and.l   %d7, %d0
    bne.s   22f
    .endr
    move.l  (%a0)+, %d0
    and.l   %d7, %d0
    beq.s   21b
22: tst.l   -4(%a0)
    bmi     9f
    WHERE\name
    ENTRY\name %d0
    bsr     thru\name
    movea.l (%sp)+, %a0
    movea.l 48(%sp), %a2
    cmpa.l  %a3, %a2
    \notpast 20b
9:  movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
    .endm

    WALK    f, 16, bcc, bls, bcs
    WALK    b, -16, bls, bcc, bhi
    .set    from2, from2f

| ---- level_c(side, p, q, mask): d0 = the end, or 0
| a2 side  a3 p's set  a4 q's set  a5 q's entry  a6 GEN  d4 the child's letters  d5 q's last  a0 arc  a1 St
level2:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the arguments are at 48
    lea     GEN, %a6
    movea.l 48(%sp), %a2
    move.l  52(%sp), %d0
    lsl.l   #2, %d0
    movea.l ZSETS(%a2), %a3
    adda.l  %d0, %a3
    move.l  56(%sp), %d0
    lsl.l   #2, %d0
    movea.l ZSETS(%a2), %a4
    move.l  %a4, %d5
    add.l   #(PRES-3)*4, %d5
    adda.l  %d0, %a4
    lsl.l   #2, %d0
    movea.l ZREST(%a2), %a5
    adda.l  %d0, %a5
1:  move.l  (%a3)+, %d7
    bmi     8f
    and.l   60(%sp), %d7
    beq.s   1b
    move.l  %a3, %d0
    subq.l  #4, %d0
    sub.l   ZSETS(%a2), %d0
    lsl.l   #2, %d0
    movea.l ZREST(%a2), %a0
    adda.l  %d0, %a0
    lea     st68, %a1
    adda.w  PAT(%a0), %a1
    and.l   LETTERS(%a1), %d7
    beq.s   1b
2:  move.l  %a0, -(%sp)                 | the entry p, at (sp)
    movea.l (%a0), %a0
3:  SCAN    4f, 7f
4:  btst    #5, %d0
    bne     6f
    move.l  (%a0), %d6                  | the child
    move.l  %a0, %d3
    movea.l %d6, %a0
    moveq   #0, %d4
5:  move.b  (%a0), %d1                  | (bset does not touch the sign either)
    bset    %d1, %d4
    bmi.s   51f
    move.b  4(%a0), %d1
    bset    %d1, %d4
    bmi.s   51f
    move.b  8(%a0), %d1
    bset    %d1, %d4
    bmi.s   51f
    move.b  12(%a0), %d1
    bset    %d1, %d4
    bmi.s   51f
    lea     16(%a0), %a0
    bra.s   5b
51: moveq   #31, %d1
    and.b   %d0, %d1
    moveq   #0, %d2
    move.b  SLOT(%a6,%d1.w), %d2
    and.b   LEFT(%a1), %d2
    beq.s   52f
    move.w  %d1, %d0
    add.w   %d0, %d0
    lea     pt68, %a0
    move.w  (%a0,%d0.w), %d0
    movea.l (%sp), %a0
    bsr.s   entry
52: moveq   #0, %d2
    move.b  SLOT(%a6), %d2
    and.b   LEFT(%a1), %d2
    beq.s   53f
    tas     %d1
    moveq   #0, %d0
    movea.l (%sp), %a0
    bsr.s   entry
53: movea.l %d3, %a0
    cmp.l   %a4, %d5
    bcs.s   9f
6:  tst.b   (%a0)+
    bmi.s   7f
    addq.l  #3, %a0
    bra     3b
7:  addq.l  #4, %sp
    bra     1b
8:  moveq   #-1, %d0
    move.l  %d0, (%a4)+
    move.l  %a4, %d0
    sub.l   ZSETS(%a2), %d0
    lsr.l   #2, %d0
    bra.s   10f
9:  addq.l  #4, %sp
    moveq   #0, %d0
10: movea.l %d0, %a0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
entry:                                  | the tile d1, worth d0, from the places d2, after the entry a0
    move.l  %d4, (%a4)+
    move.l  %d6, (%a5)+
    addq.l  #4, %a0
    add.w   (%a0)+, %d0
    move.w  %d0, (%a5)+
    add.w   %d2, %d2
    move.w  TAKE(%a6,%d2.w), %d2
    or.w    (%a0)+, %d2
    move.w  %d2, (%a5)+
    moveq   #0, %d2
    move.b  ZLEVELS(%a2), %d2
    lea     (%a5,%d2.w), %a1
    move.l  (%a0)+, (%a5)+
    move.l  (%a0)+, (%a5)+
    move.b  %d1, (%a1)
    lea     st68, %a1
    movea.l 4(%sp), %a0                 | St again, from p
    adda.w  PAT(%a0), %a1
    rts

| ---- start_c(Start *)
| a2 Start  a3 the square  a4 Side  a5 Fix  d2 first  d3 last  d4 step in squares  d5 k  d6 step of 1
    .set SSQ, 30
    .set SLAST, 32
    .set SDIR, 33
    .set SBACK, 34
    .set SIZE, 36
    .set FROMQ, 12
    .set GLAID, 3
    .globl  start2
start2:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the argument is at 48
    movea.l 48(%sp), %a2
    lea     GEN, %a6
    moveq   #1, %d6
    moveq   #16, %d4
    lea     side, %a4
    tst.b   SBACK(%a2)
    beq.s   1f
    neg.w   %d6
    neg.l   %d4
    lea     ZSIZE(%a4), %a4
1:  moveq   #0, %d2
    move.b  SSQ(%a2), %d2
    move.l  %d2, %d7
    moveq   #15, %d0
    and.w   %d0, %d2
    moveq   #0, %d3
    move.b  SLAST(%a2), %d3
    move.w  (%a6), %d0                  | the last square still worth reaching
2:  move.w  %d3, %d1
    add.w   %d1, %d1
    cmp.w   (%a2,%d1.w), %d0
    blt.s   3f
    cmp.w   %d3, %d2
    beq     99f
    sub.w   %d6, %d3
    bra.s   2b
3:  lsr.w   #4, %d7                     | the line's squares: 272 bytes a line
    tst.b   SDIR(%a2)
    beq.s   4f
    add.w   #15, %d7
4:  lea     sqdone, %a0
    tst.b   (%a0,%d7.w)
    bne.s   5f
    move.l  %d7, -(%sp)
    jsr     squares_of
    addq.l  #4, %sp
5:  lsl.w   #4, %d7
    move.w  %d7, %d0
    lsl.w   #4, %d0
    add.w   %d7, %d0
    lea     sqr+16, %a3
    adda.w  %d0, %a3
    move.l  %a2, ZZ(%a6)
    lsl.w   #4, %d3
    lea     (%a3,%d3.w), %a0
    move.l  %a0, LIM(%a6)
    lsl.w   #4, %d2
    adda.w  %d2, %a3
    move.l  %a3, FROMQ(%a6)
    moveq   #0, %d5
    movea.l %a3, %a1
6:  tst.b   TILE(%a1)
    bne.s   7f
    tst.w   CROSS(%a1)
    bpl.s   7f
    cmpa.l  %a0, %a1
    beq.s   7f
    addq.w  #1, %d5
    adda.l  %d4, %a1
    bra.s   6b
7:  move.l  %a1, CONN(%a6)
    move.l  (%a1), WANT(%a6)
8:  cmp.b   ZLEVELS(%a4), %d5           | the levels up to k, if there is room
    bls.s   10f
    cmpi.b  #7, ZLEVELS(%a4)
    bcc.s   9f
    tst.b   ZFULL(%a4)
    bne.s   9f
    move.l  %a4, -(%sp)
    jsr     level_more
    addq.l  #4, %sp
    bra.s   8b
9:  move.b  ZLEVELS(%a4), %d5
    move.l  MASK(%a6), WANT(%a6)
10: move.b  %d5, GLAID(%a6)
    lea     FIX(%a6), %a5
    moveq   #1, %d3                     | the word multiplier so far
    moveq   #PT, %d7
    move.w  %d5, %d2
    bra.s   16f
11: move.w  KIND(%a3), %d0
    beq.s   12f
    add.w   %d3, %d3
    subq.w  #1, %d0
    beq.s   15f
    move.w  %d3, %d0
    lsr.w   #1, %d0
    add.w   %d0, %d3
    bra.s   15f
12: move.l  PTS(%a3), %d0
    sub.l   #pt68, %d0
    beq.s   15f
    move.w  %d7, (%a5)+
    subi.w  #64, %d0                    | a double gains the letter's points once more, a triple twice
    add.l   #pt68, %d0
    move.l  %d0, (%a5)+
15: addq.w  #1, %d7
    adda.l  %d4, %a3
16: dbra    %d2, 11b
    clr.w   (%a5)
    subq.w  #1, %d3
    move.w  %d3, WM(%a6)
    move.l  ZSETS(%a4), SETS(%a6)
    move.l  ZREST(%a4), REST(%a6)
    move.l  %a3, -(%sp)
    add.w   %d5, %d5
    moveq   #0, %d0
    move.w  ZLEV(%a4,%d5.w), %d0
    move.l  %d0, -(%sp)
    tst.b   SBACK(%a2)
    bne.s   17f
    bsr     from2f
    bra.s   18f
17: bsr     from2b
18: addq.l  #8, %sp
99: movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts

| ---- ends_c, on a board with tiles (square of FIT, where its bound goes; all to the line's end are written): d0 = the last square a word may end at, counted from the first, or 255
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
ends2:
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
back:                                   | the last square with a bound
    tst.l   %d5
    beq     none
    move.l  %d5, %d0
    sub.l   48(%sp), %d0
    lsr.w   #1, %d0
    subq.w  #1, %d0
    tst.w   54(%sp)
    beq.s   out
    movea.l %d5, %a1                    | the best from each square on
    move.w  %d0, %d1
    move.w  #-32000, %d2
2:  move.w  -(%a1), %d3
    cmp.w   %d2, %d3
    ble.s   3f
    move.w  %d3, %d2
    dbra    %d1, 2b
    bra.s   out
3:  move.w  %d2, (%a1)
    dbra    %d1, 2b
out:
    movem.l (%sp)+, %d2-%d7/%a2-%a5
    rts

| ---- fits_c(the outer tile of the side walked once, hole, the outer tile of the other, root): d0 = the letters that make a word
| d3 the answer  d5 the arc in the hole, a1 at it  d4 the step, 1 or -1  a2 tile  a5 hole  a4 the last tile
fits2:
    movem.l %d2-%d7/%a2-%a5, -(%sp)     | the arguments are at 44
    movem.l 44(%sp), %a2-%a4
    movea.l %a3, %a5
    movea.l 56(%sp), %a0
    moveq   #0, %d3
    moveq   #1, %d4
    cmpa.l  %a5, %a2
    beq.s   4f                          | never both ends at the hole
    bcs.s   3f
    moveq   #-1, %d4
3:  moveq   #0, %d7
    move.b  (%a2), %d0
    bset    %d0, %d7
    SCAN    31f, fdone
31: btst    #5, %d0
    bne     fdone
    movea.l (%a0), %a0
    adda.l  %d4, %a2
    cmpa.l  %a5, %a2
    bne.s   3b
4:  cmpa.l  %a4, %a5
    beq.s   6f
    movea.l %a0, %a1
5:  move.b  (%a1), %d5
    btst    #5, %d5
    bne.s   53f
    movea.l (%a1), %a0
    movea.l %a5, %a2
51: adda.l  %d4, %a2
    moveq   #0, %d7
    move.b  (%a2), %d0
    bset    %d0, %d7
    SCAN    52f, 53f
52: cmpa.l  %a4, %a2
    beq.s   54f
    btst    #5, %d0
    bne.s   53f
    movea.l (%a0), %a0
    bra.s   51b
54: btst    #6, %d0
    beq.s   53f
    bset    %d5, %d3
53: addq.l  #4, %a1
    tst.b   %d5
    bpl.s   5b
    bra.s   fdone
6:  move.b  (%a0), %d0                  | only the end of the word is missing
    addq.l  #4, %a0
    btst    #6, %d0
    beq.s   7f
    bset    %d0, %d3
7:  tst.b   %d0
    bpl.s   6b
fdone:
    move.l  %d3, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a5
    rts

| ---- before_c(FIT, b): open squares before the first that joins the board, from every square on; the line is gone through from its end
before2:
    movea.l 4(%sp), %a0
    movea.l 8(%sp), %a1
    lea     128(%a0), %a0
    lea     16(%a1), %a1
    moveq   #99, %d0
    move.w  %d2, -(%sp)
    moveq   #15, %d2
1:  subq.l  #8, %a0
    move.b  (%a0), %d1
    beq.s   3f                          | shut
    subq.b  #1, %d1
    beq.s   2f                          | a tile
    subq.b  #4, %d1
    beq.s   2f                          | crossed
    cmpi.b  #99, %d0
    beq.s   4f
    addq.b  #1, %d0
    move.b  %d0, -(%a1)
    dbra    %d2, 1b
    bra.s   5f
2:  moveq   #0, %d0
    move.b  %d0, -(%a1)
    dbra    %d2, 1b
    bra.s   5f
3:  moveq   #99, %d0
4:  move.b  %d0, -(%a1)
    dbra    %d2, 1b
5:  move.w  (%sp)+, %d2
    rts
| ---- starts_c(b, the line's tiles, Start *, n; direction << 8 | line): d0 = n after them. A Start is 36 bytes: e[15], sq, next, last, d, back
| a2 b  a3 tiles  a4 Start  a5 where e[c] goes  a6 FIT  d2 n  d3 c  d4 nrack
starts2:
    movem.l %d2-%d5/%a2-%a6, -(%sp)     | the arguments are at 40
    movem.l 40(%sp), %a2-%a4
    move.l  52(%sp), %d2
    lea     fit, %a6
    movea.l %a4, %a5
    moveq   #0, %d3
    move.b  nrack, %d4
    bra.s   3f
1:  tst.b   -1(%a3,%d3.w)               | a tile before: no word starts here
    bne.s   4f
3:  cmp.b   (%a2,%d3.w), %d4
    bcs.s   4f
    moveq   #1, %d0
    move.l  %d0, -(%sp)
    move.l  %a5, -(%sp)
    move.l  %a6, -(%sp)
    bsr     ends2
    lea     12(%sp), %sp
    cmpi.b  #255, %d0
    beq.s   4f
    move.w  (%a5), %d5
    cmp.w   GEN, %d5
    ble.s   4f
    add.b   %d3, %d0
    lea     SSQ(%a4), %a0
    move.w  58(%sp), %d1            | direction and line
    or.b    %d3, %d1
    move.b  %d1, (%a0)+
    addq.l  #1, %a0
    move.b  %d0, (%a0)+
    move.b  58(%sp), (%a0)+
    clr.b   (%a0)
    cmpi.w  #250, %d2
    beq.s   7f
    asr.w   #4, %d5
    cmpi.w  #-64, %d5
    bge.s   5f
    moveq   #-64, %d5
5:  cmpi.w  #191, %d5
    ble.s   6f
    move.w  #191, %d5
6:  lea     bucket+64, %a0
    move.b  (%a0,%d5.w), SSQ+1(%a4)
    move.b  %d2, (%a0,%d5.w)
    addq.w  #1, %d2
    lea     SIZE(%a4), %a4
    lea     SIZE(%a5), %a5
4:  addq.l  #2, %a5
    addq.l  #8, %a6
    addq.w  #1, %d3
    cmpi.w  #15, %d3
    bne     1b
    move.l  %d2, %d0
    movea.l %d0, %a0
    movem.l (%sp)+, %d2-%d5/%a2-%a6
    rts
7:  move.l  %a4, -(%sp)
    jsr     start_over
    addq.l  #4, %sp
    bra     4b
