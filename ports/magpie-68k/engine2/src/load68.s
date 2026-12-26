| What m68_load does with every arc, for the 68000: open68.c
    .text
    .globl  spread4, join4, flip3, m68_020
| spread4(bytes' end, arcs' end, n): each byte the first of a long, from the last on
spread4:
    movem.l 4(%sp), %a0-%a1
    move.l  12(%sp), %d0
    moveq   #7, %d1
    and.w   %d0, %d1
    lsr.l   #3, %d0
    subq.w  #1, %d1
    bmi.s   2f
1:  subq.l  #4, %a1
    move.b  -(%a0), (%a1)
    dbra    %d1, 1b
2:  subq.l  #1, %d0
    bmi.s   4f
3:
    .irp    o, 28, 24, 20, 16, 12, 8, 4
    move.b  -(%a0), \o-32(%a1)
    .endr
    lea     -32(%a1), %a1
    move.b  -(%a0), (%a1)
    subq.l  #1, %d0
    bpl.s   3b
4:  rts
| join4(children, arcs, n, table, lim, more): a table's long is where the child's region begins; with lim -1 (the graph in one block) the arc's new byte is in it too, else that
| is in the 256 bytes after the table, and more is added to an address from lim on. No more than 65536 arcs
join4:
    movem.l %d2-%d7/%a2-%a3, -(%sp)     | the arguments are at 36
    movem.l 36(%sp), %a0-%a1
    move.l  44(%sp), %d7
    movea.l 48(%sp), %a2
    move.l  52(%sp), %d3
    move.l  56(%sp), %d4
    subq.l  #1, %d7
    bmi.s   9f
    move.l  #0xFF000000, %d5
    move.l  #0x20000000, %d6
    addq.l  #1, %d3
    beq.s   1f
    subq.l  #1, %d3
    lea     1024(%a2), %a3
    bra.s   4f
1:  moveq   #0, %d0
    move.b  (%a1), %d0
    add.w   %d0, %d0
    add.w   %d0, %d0
    move.l  (%a2,%d0.w), %d1
    moveq   #0, %d2
    move.w  (%a0)+, %d2
    beq.s   3f
    add.l   %d2, %d2
    add.l   %d2, %d2
    add.l   %d2, %d1
2:  move.l  %d1, (%a1)+
    dbra    %d7, 1b
    bra.s   9f
3:  and.l   %d5, %d1
    or.l    %d6, %d1
    bra.s   2b
4:  moveq   #0, %d0
    move.b  (%a1), %d0
    moveq   #0, %d5
    move.b  (%a3,%d0.w), %d5            | the new byte
    add.w   %d0, %d0
    add.w   %d0, %d0
    move.l  (%a2,%d0.w), %d1
    moveq   #0, %d2
    move.w  (%a0)+, %d2
    beq.s   7f
    add.l   %d2, %d2
    add.l   %d2, %d2
    add.l   %d2, %d1
    cmp.l   %d3, %d1
    bcs.s   5f
    add.l   %d4, %d1
5:  move.l  %d1, (%a1)
6:  move.b  %d5, (%a1)
    addq.l  #4, %a1
    dbra    %d7, 4b
    bra.s   9f
7:  bset    #5, %d5
    clr.l   (%a1)
    bra.s   6b
9:  movem.l (%sp)+, %d2-%d7/%a2-%a3
    rts
| flip3(bytes, n, table)
flip3:
    movem.l 4(%sp), %d0-%d1
    movea.l %d0, %a0
    movea.l 12(%sp), %a1
    moveq   #0, %d0
    bra.s   2f
1:  .rept   8
    move.b  (%a0), %d0
    move.b  (%a1,%d0.w), (%a0)+
    .endr
2:  subq.l  #8, %d1
    bpl.s   1b
    addq.w  #8, %d1
    bra.s   4f
3:  move.b  (%a0), %d0
    move.b  (%a1,%d0.w), (%a0)+
4:  dbra    %d1, 3b
    rts
| a 68020 multiplies the index by the scale in the instruction's second word; a 68000 and a 68010 do not look at it
m68_020:
    lea     which, %a0
    moveq   #1, %d0
    .word   0x1030, 0x0200              | move.b (a0,d0.w*2),d0
    rts
which: .byte 0, 0, 1, 0
    .even
