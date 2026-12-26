| Copied from magpie-retro/play/leaves68.s and changed for the table of 1 to 4 tiles (tools/mkleaves68.cpp): five and six from weighted sums, the shift for
| four and five from their parts'. leaves4_c.h is the same in C
| The leaves of a rack for the 68000: leaves_c of common/engine.c. rtile, nrack, poolw -> lval, bestleave
| Leaves are found by their place in the table in bytes. m, a set of the rack's tiles, is what is left; its value goes to lval[full - m]
    .text
    .globl  leaves4
leaves4:                        | (pool: 1 to move them for what is unseen)
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    movea.l leaves, %a6
    lea     lval, %a3
    moveq   #0, %d7
    move.b  nrack, %d7
    beq     done
    moveq   #0, %d6
    move.b  full, %d6
    add.w   %d6, %d6
    lea     2(%a3,%d6.w), %a3
    clr.w   -(%a3)
    lea     places, %a0
    clr.l   (%a0)+
    lea     rtile, %a2
    moveq   #1, %d5             | the sets with this tile last: as many as all those before
    subq.w  #1, %d7
tile:
    moveq   #0, %d0
    move.b  (%a2)+, %d0
    mulu    #20, %d0
    lea     step, %a1
    adda.l  %d0, %a1
    lea     places, %a4
    lea     size4, %a5
    moveq   #0, %d0
    move.w  %d5, %d4
    subq.w  #1, %d4
1:  move.b  (%a5)+, %d0
    cmp.w   #16, %d0
    bcc.s   2f
    move.l  (%a4)+, %d1
    add.l   (%a1,%d0.w), %d1
    move.l  %d1, (%a0)+
    move.w  (%a6,%d1.l), -(%a3)
    dbra    %d4, 1b
    bra.s   3f
2:  addq.l  #4, %a4
    addq.l  #4, %a0
    subq.l  #2, %a3
    dbra    %d4, 1b
3:  add.w   %d5, %d5
    dbra    %d7, tile
    move.b  nrack, %d0
    subq.b  #5, %d0
    bcs     best
| the leaves of five and six: for every set the sums, over the sets in it of 1 to 4 tiles, of value x weight, the weights of five and those of six side by side
    lea     sums, %a0
    lea     size4, %a5
    move.l  %a6, %a1
    lea     -20(%a1), %a1               | the weights
    lea     (%a3), %a2                  | lval, past its end next
    moveq   #0, %d4
    move.b  full, %d4
    move.w  %d4, %d0
    add.w   %d0, %d0
    lea     2(%a2,%d0.w), %a2
    moveq   #0, %d0
1:  move.b  (%a5)+, %d0
    move.w  -(%a2), %d1
    cmp.w   #20, %d0
    bcc.s   2f
    tst.w   %d0
    beq.s   3f
    lsr.w   #1, %d0
    move.w  %d1, %d2
    muls    (%a1,%d0.w), %d1
    muls    10(%a1,%d0.w), %d2
    move.l  %d1, (%a0)+
    move.l  %d2, (%a0)+
    dbra    %d4, 1b
    bra.s   5f
2:  clr.l   (%a0)+
    clr.l   (%a0)+
    dbra    %d4, 1b
    bra.s   5f
3:  move.w  (%a1), %d1                  | none: the constants
    ext.l   %d1
    move.l  %d1, (%a0)+
    move.w  10(%a1), %d1
    ext.l   %d1
    move.l  %d1, (%a0)+
    dbra    %d4, 1b
5:  moveq   #8, %d5                     | bytes from a set to the same with one tile more
    moveq   #0, %d6
    move.b  full, %d6
    addq.w  #1, %d6
    lsl.w   #3, %d6
6:  lea     sums, %a0
    lea     (%a0,%d6.w), %a2
7:  lea     (%a0,%d5.w), %a1
    move.w  %d5, %d4
    lsr.w   #3, %d4
    subq.w  #1, %d4
8:  move.l  (%a0)+, %d0
    add.l   %d0, (%a1)+
    move.l  (%a0)+, %d0
    add.l   %d0, (%a1)+
    dbra    %d4, 8b
    movea.l %a1, %a0
    cmpa.l  %a2, %a0
    bcs.s   7b
    add.w   %d5, %d5
    cmp.w   %d6, %d5
    bcs.s   6b
    lea     sums, %a0
    lea     size4, %a5
    lea     (%a3), %a2
    lsr.w   #2, %d6
    adda.w  %d6, %a2
    lsr.w   #1, %d6
    subq.w  #1, %d6
1:  subq.l  #2, %a2
    move.b  (%a5)+, %d0
    sub.b   #20, %d0
    bcs.s   3f
    beq.s   2f
    subq.b  #4, %d0
    bne.s   3f
    move.l  4(%a0), %d1
    asr.l   #8, %d1
    move.w  %d1, (%a2)
    bra.s   3f
2:  move.l  (%a0), %d1
    asr.l   #8, %d1
    move.w  %d1, (%a2)
3:  addq.l  #8, %a0
    dbra    %d6, 1b
    cmp.b   #7, nrack
    bne     best
    clr.w   lval
| the pool shift
    tst.l   48(%sp)
    beq     best
    moveq   #0, %d6             | tiles that are the same as the one before
    lea     rtile+7, %a0
    moveq   #5, %d4
    move.b  -(%a0), %d0
1:  move.b  -(%a0), %d1
    cmp.b   %d1, %d0
    bne.s   2f
    addq.w  #1, %d6
2:  add.w   %d6, %d6
    move.b  %d1, %d0
    dbra    %d4, 1b
    lea     lval+254, %a3
    lea     shift, %a4
    moveq   #0, %d7
set:
    lea     size4, %a0
    moveq   #0, %d5
    move.b  (%a0,%d7.w), %d5
    cmp.w   #16, %d5
    beq     four
    cmp.w   #20, %d5
    bhi     next
    beq     five
    move.w  %d7, %d0            | with the second of two the same but not the first: as the other way round
    add.w   %d0, %d0
    not.w   %d0
    and.w   %d7, %d0
    and.w   %d6, %d0
    bne     same
    lea     loff+4, %a0
    move.l  (%a0,%d5.w), %d1    | the place with a tile before them all
    lea     had, %a2
    lea     rtile, %a0
    lea     tri+108, %a1
    move.w  %d7, %d2
    beq.s   3f
1:  lsr.w   #1, %d2
    bcc.s   2f
    moveq   #0, %d0
    move.b  (%a0), %d0
    lsl.w   #2, %d0
    move.w  %d0, (%a2)+
    add.l   (%a1,%d0.w), %d1
    lea     108(%a1), %a1
2:  addq.l  #1, %a0
    tst.w   %d2
    bne.s   1b
3:  move.w  #104, (%a2)
    lea     had, %a2
    lea     tri, %a1
    lea     poolw, %a5
    moveq   #0, %d3             | the next tile, x 4
    moveq   #0, %d4             | the sum
run:                            | the tiles up to the next of the set
    move.w  (%a2)+, %d2
    move.w  %d2, %d0
    sub.w   %d3, %d0
    bmi.s   2f
    lsr.w   #2, %d0
    lea     (%a6,%d1.l), %a0
1:  move.l  (%a1)+, %d3
    move.w  (%a0,%d3.l), %d3
    muls    (%a5)+, %d3
    add.l   %d3, %d4
    dbra    %d0, 1b
2:  subq.w  #4, %d5
    bmi.s   3f
    add.l   -4(%a1), %d1
    sub.l   104(%a1), %d1
    lea     108(%a1), %a1
    move.w  %d2, %d3
    addq.w  #4, %d3
    bra.s   run
3:  asr.l   #8, %d4
    asr.l   #2, %d4
    bra.s   put
same:                           | d0: the tiles to put back by one
    move.w  %d0, %d1
    neg.w   %d1
    and.w   %d1, %d0            | the first of them
    move.w  %d7, %d1
    eor.w   %d0, %d1
    lsr.w   #1, %d0
    eor.w   %d0, %d1
    add.w   %d1, %d1
    lea     shift, %a0
    move.w  (%a0,%d1.w), %d4
put:
    move.w  %d4, (%a4)
    lea     size4, %a0
    moveq   #28, %d0
    sub.b   (%a0,%d7.w), %d0
    lsr.w   #2, %d0
    muls    %d0, %d4
    add.w   %d4, (%a3)
next:
    addq.l  #2, %a4
    subq.l  #2, %a3
    addq.w  #1, %d7
    cmp.w   #127, %d7
    bne     set
    bra.s   best
four:                           | from its leaves of three
    moveq   #0, %d4
    lea     shift, %a0
    moveq   #64, %d0
1:  move.w  %d7, %d1
    and.w   %d0, %d1
    beq.s   2f
    eor.w   %d7, %d1
    add.w   %d1, %d1
    add.w   (%a0,%d1.w), %d4
2:  lsr.w   #1, %d0
    bne.s   1b
    asr.w   #2, %d4
    move.w  %d4, (%a4)
    add.w   %d4, (%a3)
    add.w   %d4, %d4
    add.w   %d4, (%a3)
    bra     next
five:                           | from its leaves of four
    moveq   #0, %d4
    lea     shift, %a0
    moveq   #64, %d0
1:  move.w  %d7, %d1
    and.w   %d0, %d1
    beq.s   2f
    move.w  %d7, %d1
    eor.w   %d0, %d1
    add.w   %d1, %d1
    add.w   (%a0,%d1.w), %d4
2:  lsr.w   #1, %d0
    bne.s   1b
    muls    #13, %d4
    asr.w   #5, %d4
    add.w   %d4, (%a3)
    bra.s   next
| the best of each size
best:
    lea     bestleave, %a0
    moveq   #7, %d0
1:  move.w  #-32000, (%a0)+
    dbra    %d0, 1b
    lea     bestleave, %a0
    lea     size4, %a5
    moveq   #0, %d4
    move.b  full, %d4
    lea     lval, %a3
    move.w  %d4, %d0
    add.w   %d0, %d0
    lea     2(%a3,%d0.w), %a3
    moveq   #20, %d2            | sizes up to 5, or 6 of 7
    cmp.b   #7, nrack
    bne.s   1f
    moveq   #24, %d2
1:  moveq   #0, %d0
    move.b  (%a5)+, %d0
    move.w  -(%a3), %d1
    cmp.w   %d2, %d0
    bhi.s   2f
    lsr.w   #1, %d0
    cmp.w   (%a0,%d0.w), %d1
    ble.s   2f
    move.w  %d1, (%a0,%d0.w)
2:  dbra    %d4, 1b
done:
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
    .align  2
| what a tile adds to the place, by tile and the tiles before it: 27 x 5
step:
    .long   0, 54, 756, 7308, 54810, 2, 56, 758, 7310, 54812
    .long   4, 60, 764, 7318, 54822, 6, 66, 776, 7338, 54852
    .long   8, 74, 796, 7378, 54922, 10, 84, 826, 7448, 55062
    .long   12, 96, 868, 7560, 55314, 14, 110, 924, 7728, 55734
    .long   16, 126, 996, 7968, 56394, 18, 144, 1086, 8298, 57384
    .long   20, 164, 1196, 8738, 58814, 22, 186, 1328, 9310, 60816
    .long   24, 210, 1484, 10038, 63546, 26, 236, 1666, 10948, 67186
    .long   28, 264, 1876, 12068, 71946, 30, 294, 2116, 13428, 78066
    .long   32, 326, 2388, 15060, 85818, 34, 360, 2694, 16998, 95508
    .long   36, 396, 3036, 19278, 107478, 38, 434, 3416, 21938, 122108
    .long   40, 474, 3836, 25018, 139818, 42, 516, 4298, 28560, 161070
    .long   44, 560, 4804, 32608, 186370, 46, 606, 5356, 37208, 216270
    .long   48, 654, 5956, 42408, 251370, 50, 704, 6606, 48258, 292320
    .long   52, 756, 7308, 54810, 339822
| where the leaves of 0 to 5 start
loff:
    .long   0, 0, 54, 810, 8118, 62928
| what tile t adds as tile k of a leave: 5 x 27
tri:
    .long   0, 2, 4, 6, 8, 10, 12, 14, 16
    .long   18, 20, 22, 24, 26, 28, 30, 32, 34
    .long   36, 38, 40, 42, 44, 46, 48, 50, 52
    .long   0, 2, 6, 12, 20, 30, 42, 56, 72
    .long   90, 110, 132, 156, 182, 210, 240, 272, 306
    .long   342, 380, 420, 462, 506, 552, 600, 650, 702
    .long   0, 2, 8, 20, 40, 70, 112, 168, 240
    .long   330, 440, 572, 728, 910, 1120, 1360, 1632, 1938
    .long   2280, 2660, 3080, 3542, 4048, 4600, 5200, 5850, 6552
    .long   0, 2, 10, 30, 70, 140, 252, 420, 660
    .long   990, 1430, 2002, 2730, 3640, 4760, 6120, 7752, 9690
    .long   11970, 14630, 17710, 21252, 25300, 29900, 35100, 40950, 47502
    .long   0, 2, 12, 42, 112, 252, 504, 924, 1584
    .long   2574, 4004, 6006, 8736, 12376, 17136, 23256, 31008, 40698
    .long   52668, 67298, 85008, 106260, 131560, 161460, 196560, 237510, 285012
size4:                          | tiles in a set, x 4
    .byte   0, 4, 4, 8, 4, 8, 8, 12, 4, 8, 8, 12, 8, 12, 12, 16, 4, 8, 8, 12, 8, 12, 12, 16, 8, 12, 12, 16, 12, 16, 16, 20
    .byte   4, 8, 8, 12, 8, 12, 12, 16, 8, 12, 12, 16, 12, 16, 16, 20, 8, 12, 12, 16, 12, 16, 16, 20, 12, 16, 16, 20, 16, 20, 20, 24
    .byte   4, 8, 8, 12, 8, 12, 12, 16, 8, 12, 12, 16, 12, 16, 16, 20, 8, 12, 12, 16, 12, 16, 16, 20, 12, 16, 16, 20, 16, 20, 20, 24
    .byte   8, 12, 12, 16, 12, 16, 16, 20, 12, 16, 16, 20, 16, 20, 20, 24, 12, 16, 16, 20, 16, 20, 20, 24, 16, 20, 20, 24, 20, 24, 24, 28
    .lcomm  places, 512
    .lcomm  sums, 1024
    .lcomm  shift, 256
    .lcomm  had, 12
