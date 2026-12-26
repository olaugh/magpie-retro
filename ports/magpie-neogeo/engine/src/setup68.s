| What a search sets up, for the 68000: states_c, squares_c and fit_c of search68.h
    .text
    .globl  states68, squares68, fit68
| states68(St *, lval, pv: what n tiles laid are worth besides, rtile, full): what a set of tiles used adds, the sets, the letters left
states68:
    movem.l %d2-%d7/%a2-%a4, -(%sp)     | the arguments are at 40
    movem.l 40(%sp), %a0-%a3
    move.l  56(%sp), %d7
    lea     letters, %a4                | the letters of every set, by doubling
    clr.l   (%a4)
    moveq   #1, %d1
    move.w  %d7, %d6
1:  tst.w   %d6
    beq.s   3f
    move.b  (%a3)+, %d0
    lea     (%a4), %a0
    move.w  %d1, %d2
    lsl.w   #2, %d2
    move.w  %d1, %d3
    subq.w  #1, %d3
    tst.b   %d0
    beq.s   22f
2:  move.l  (%a0)+, %d4
    bset    %d0, %d4
    move.l  %d4, -4(%a0,%d2.w)
    dbra    %d3, 2b
    bra.s   23f
22: moveq   #-1, %d4                    | a blank: any letter
    adda.w  %d2, %a0
21: move.l  %d4, (%a0)+
    dbra    %d3, 21b
23:
    add.w   %d1, %d1
    lsr.w   #1, %d6
    bra.s   1b
3:  movea.l 40(%sp), %a0
    move.w  %d7, %d0
    lsl.w   #2, %d0
    lea     4(%a4,%d0.w), %a4           | that of all tiles is the first wanted
    move.w  %d7, %d1                    | used 0, left all
    move.w  #255, %d2
    move.w  %d7, %d3
    tst.l   60(%sp)
    bne.s   5f
4:  move.w  (%a1)+, (%a0)+
    move.w  %d1, (%a0)+
    add.w   %d2, %d1
    move.l  -(%a4), (%a0)+
    dbra    %d3, 4b
    bra.s   7f
5:  lea     twice, %a3
    moveq   #0, %d4
6:  move.b  (%a3)+, %d4
    move.w  (%a2,%d4.w), %d0
    add.w   (%a1)+, %d0
    move.w  %d0, (%a0)+
    move.w  %d1, (%a0)+
    add.w   %d2, %d1
    move.l  -(%a4), (%a0)+
    dbra    %d3, 6b
7:  movem.l (%sp)+, %d2-%d7/%a2-%a4
    rts
| squares68(L, X, S, bon of the line, Sq *, rmask)
squares68:
    movem.l %d2-%d7/%a2-%a5, -(%sp)     | the arguments are at 44
    movem.l 44(%sp), %a0-%a4
    move.l  64(%sp), %d7
    moveq   #14, %d6
    lea     points, %a5
1:  moveq   #0, %d1
    move.b  (%a3)+, %d1
    moveq   #0, %d2
    move.b  (%a1)+, %d2
    moveq   #0, %d0
    move.b  (%a0)+, %d0
    bne.s   3f
    move.l  (%a2)+, %d3
    and.l   %d7, %d3
    move.l  %d3, (%a4)+
    lsl.w   #3, %d1
    lea     kinds(%pc), %a5
    adda.w  %d1, %a5
    move.l  (%a5)+, (%a4)+              | points table
    cmp.b   #255, %d2
    bne.s   2f
    move.w  #-1, (%a4)+
    move.w  (%a5), (%a4)+               | word bonus
    clr.l   (%a4)+
    dbra    %d6, 1b
    bra.s   9f
2:  lsl.w   #3, %d2
    move.w  %d2, (%a4)+
    move.w  (%a5), %d2
    addq.w  #4, %d2                     | and a word across
    move.w  %d2, (%a4)+
    clr.l   (%a4)+
    dbra    %d6, 1b
    bra.s   9f
3:  addq.l  #4, %a2                     | a tile
    moveq   #0, %d3
    bset    %d0, %d3
    move.l  %d3, (%a4)+
    addq.l  #4, %a4
    moveq   #-1, %d1
    move.l  %d1, (%a4)+                 | nothing is laid here
    move.w  %d0, %d1
    lsl.w   #8, %d1
    move.w  %d1, (%a4)+
    tst.b   %d0
    bpl.s   4f
    moveq   #0, %d0
4:  lea     points, %a5
    move.b  (%a5,%d0.w), %d0
    lsl.w   #3, %d0
    move.w  %d0, (%a4)+
    dbra    %d6, 1b
9:  clr.l   (%a4)+                      | the wall
    addq.l  #8, %a4
    clr.l   (%a4)
    movem.l (%sp)+, %d2-%d7/%a2-%a5
    rts
    .align  2
kinds:                                  | by bonus: points table, word bonus
    .long   pt68, 0, pt68+64, 0, pt68+128, 0, pt68, 0x10000, pt68, 0x20000
| fit68(L, X, S, bon of the line, Fit *, rmask, the rack's letters from the highest: mask (long), points (word))
fit68:
    movem.l %d2-%d7/%a2-%a6, -(%sp)     | the arguments are at 48
    movem.l 48(%sp), %a0-%a4
    move.l  68(%sp), %d7
    lea     free(%pc), %a5
    moveq   #14, %d6
1:  moveq   #0, %d1
    move.b  (%a3)+, %d1
    moveq   #0, %d2
    move.b  (%a1)+, %d2
    moveq   #0, %d0
    move.b  (%a0)+, %d0
    bne.s   5f
    add.w   %d1, %d1
    move.w  (%a5,%d1.w), (%a4)+
    move.l  (%a2)+, %d3
    cmp.b   #255, %d2
    bne.s   2f
    addq.l  #6, %a4
    dbra    %d6, 1b
    bra.s   9f
2:  and.l   %d7, %d3
    beq.s   7f
    movea.l 72(%sp), %a6
3:  move.l  (%a6)+, %d4
    move.w  (%a6)+, %d0
    and.l   %d3, %d4
    beq.s   3b
    move.b  #5, -2(%a4)
    subq.w  #2, %d1                     | twice the bonus, less 2
    bmi.s   4f
    beq.s   31f
    subq.w  #2, %d1
    beq.s   32f
    move.w  %d0, (%a4)+                 | a word bonus
    add.w   %d2, %d0
    move.w  %d0, %d2
    add.w   %d0, %d0
    subq.w  #2, %d1
    beq.s   41f
    add.w   %d2, %d0
    bra.s   41f
32: move.w  %d0, %d3
    add.w   %d0, %d0
    add.w   %d3, %d0
    bra.s   4f
31: add.w   %d0, %d0
4:  move.w  %d0, (%a4)+
    add.w   %d2, %d0
41: move.w  %d0, (%a4)+
    addq.l  #2, %a4
    dbra    %d6, 1b
    bra.s   9f
5:  addq.l  #4, %a2
    move.w  #0x100, (%a4)+
    tst.b   %d0
    bpl.s   6f
    moveq   #0, %d0
6:  lea     points, %a6
    move.b  (%a6,%d0.w), %d0
    move.w  %d0, (%a4)+
    addq.l  #4, %a4
    dbra    %d6, 1b
    bra.s   9f
7:  clr.w   -2(%a4)                     | nothing fits
    addq.l  #6, %a4
    dbra    %d6, 1b
9:  clr.w   (%a4)
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
free:                                   | by bonus: kind of a square nothing crosses, word multiplier
    .word   0x201, 0x301, 0x401, 0x202, 0x203
twice:                                  | 2 x the tiles in a set
    .byte   0, 2, 2, 4, 2, 4, 4, 6, 2, 4, 4, 6, 4, 6, 6, 8, 2, 4, 4, 6, 4, 6, 6, 8, 4, 6, 6, 8, 6, 8, 8, 10
    .byte   2, 4, 4, 6, 4, 6, 6, 8, 4, 6, 6, 8, 6, 8, 8, 10, 4, 6, 6, 8, 6, 8, 8, 10, 6, 8, 8, 10, 8, 10, 10, 12
    .byte   2, 4, 4, 6, 4, 6, 6, 8, 4, 6, 6, 8, 6, 8, 8, 10, 4, 6, 6, 8, 6, 8, 8, 10, 6, 8, 8, 10, 8, 10, 10, 12
    .byte   4, 6, 6, 8, 6, 8, 8, 10, 6, 8, 8, 10, 8, 10, 10, 12, 6, 8, 8, 10, 8, 10, 10, 12, 8, 10, 10, 12, 10, 12, 12, 14
    .lcomm  letters, 512
