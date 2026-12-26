| Three shapes of the word graph, timed: reading an arc and testing its letter; finding an arc's child as a list ready to read
| d68: two planes (search68.s). p4: a byte and a 24-bit address in one long, bit 31 no child. acd: MAGPIE's .acdawg, 19-bit records, built BALANCED, in place
    .text
    .globl  scan_d68, scan_p4, scan_acd, kids_d68, kids_p4, kids_acd
| scan_x(letters, arcs, mask): reads every arc of the table in order, tests its letter and the end of the list; returns the hits
    .macro PROLOG
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    movea.l 48(%sp), %a0
    move.l  52(%sp), %d5
    move.l  56(%sp), %d7
    moveq   #0, %d6
    lea     (%a0,%d5.l), %a1
    .endm
    .macro EPILOG
    move.l  %d6, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
    .endm
scan_d68:
    PROLOG
1:  move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   3f
2:  add.b   %d0, %d0
    bpl.s   1b
    cmpa.l  %a1, %a0
    bcs.s   1b
    EPILOG
3:  addq.l  #1, %d6
    bra.s   2b
scan_p4:
    PROLOG
    add.l   %d5, %d5
    add.l   %d5, %d5
    lea     (%a0,%d5.l), %a1
1:  move.b  (%a0), %d0
    addq.l  #4, %a0
    btst    %d0, %d7
    bne.s   3f
2:  add.b   %d0, %d0
    bpl.s   1b
    cmpa.l  %a1, %a0
    bcs.s   1b
    EPILOG
3:  addq.l  #1, %d6
    bra.s   2b
| acd: d5 records, from bit 0 of a0. The top eight bits of record j are flag, end, accepts, letter from bit 19j + 11. A copy of the loop for each of eight records in 19 bytes
scan_acd:
    PROLOG
    lsr.l   #3, %d5
9:
    .irp    k, 0, 1, 2, 3, 4, 5, 6, 7
    .set    r, 19*\k+11
    .set    o, r>>3
    .set    p, r&7
    .if     p<6
    move.b  o+1(%a0), -(%sp)
    move.w  (%sp)+, %d0
    move.b  o(%a0), %d0
    lsr.w   #p+3, %d0
    .else
    move.b  o+1(%a0), %d0
    lsr.b   #p-5, %d0
    .endif
    btst    %d0, %d7
    beq.s   1f
    addq.l  #1, %d6
1:  btst    #((r+1)&7), (r+1)>>3(%a0)
    beq.s   2f
    nop                             | the end of a list: the walk would leave here
2:
    .endr
    lea     19(%a0), %a0
    subq.l  #1, %d5
    bne     9b
    EPILOG

| kids_x: every arc's child, as an address or number ready to be read; returns their sum, for the check. The loop itself is timed by the scans
kids_d68:                           | (letters, arcs, children, wrap)
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    movea.l 48(%sp), %a0
    move.l  52(%sp), %d5
    movea.l 56(%sp), %a4
    lea     1(%a0), %a3
    moveq   #1, %d6
    swap    %d6
    moveq   #0, %d7
1:  move.b  (%a0)+, %d0
    move.l  %a0, %d1
    sub.l   %a3, %d1
    move.l  %d1, %d2
    add.l   %d1, %d1
    move.w  (%a4,%d1.l), %d2
    beq.s   2f
    tst.b   %d0
    bpl.s   8f
    add.l   %d6, %d2
    cmp.l   60(%sp), %d2
    bcs.s   8f
    swap    %d2
    clr.w   %d2
    swap    %d2
8:  lea     -1(%a3,%d2.l), %a5
    add.l   %a5, %d7
2:  subq.l  #1, %d5
    bne.s   1b
    move.l  %d7, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
kids_p4:                            | (table, arcs)
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    movea.l 48(%sp), %a0
    move.l  52(%sp), %d5
    moveq   #0, %d7
1:  addq.l  #4, %a0
    move.l  -4(%a0), %d1
    bmi.s   2f
    movea.l %d1, %a5
    add.l   %a5, %d7
2:  subq.l  #1, %d5
    bne.s   1b
    move.l  %d7, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
| \reg = 25 bits or fewer from bit d2 of the file at a3
    .macro BITS
    move.w  %d2, %d3
    lsr.l   #3, %d2
    lea     (%a3,%d2.l), %a5
    move.b  3(%a5), %d4
    lsl.w   #8, %d4
    move.b  2(%a5), %d4
    swap    %d4
    move.b  1(%a5), %d4
    lsl.w   #8, %d4
    move.b  (%a5), %d4
    and.w   #7, %d3
    lsr.l   %d3, %d4
    .endm
    .macro BITS3
    move.w  %d2, %d3
    lsr.l   #3, %d2
    lea     (%a3,%d2.l), %a5
    moveq   #0, %d4
    move.b  2(%a5), %d4
    swap    %d4
    move.b  1(%a5), %d4
    lsl.w   #8, %d4
    move.b  (%a5), %d4
    and.w   #7, %d3
    lsr.l   %d3, %d4
    .endm
| kids_acd(file, records, bit places of: popular, escapes, bitmap (byte), directory (byte), records; a table of 256 counts of bits)
kids_acd:
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    movea.l 48(%sp), %a3
    lea     56(%sp), %a4
    movea.l 76(%sp), %a2
    moveq   #0, %d7
    moveq   #0, %d6                     | the record's number
1:  move.l  %d6, %d2
    add.l   %d2, %d2
    move.l  %d2, %d3
    add.l   %d6, %d3
    lsl.l   #3, %d2
    add.l   %d3, %d2
    add.l   16(%a4), %d2
    BITS3
    btst    #11, %d4
    bne     popular
    and.w   #0x7FF, %d4
    beq     3f
    cmp.w   #0x7FF, %d4
    beq     escape
    moveq   #0, %d2
    lsr.w   #1, %d4
    bcs.s   2f
    move.w  %d4, %d2
    add.l   %d6, %d2
    bra     entry
2:  move.w  %d4, %d2
    not.l   %d2
    add.l   %d6, %d2
    bra     entry
popular:
    and.l   #0x7FF, %d4
    move.l  %d4, %d2
    lsl.l   #3, %d2
    add.l   %d4, %d2
    add.l   %d2, %d2
    add.l   (%a4), %d2
    bra.s   full
escape:
    move.l  %d6, %d1
    lsr.l   #6, %d1
    move.l  %d1, %d2
    lsl.l   #2, %d1
    add.l   12(%a4), %d1
    lea     (%a3,%d1.l), %a5
    move.b  3(%a5), %d4
    lsl.w   #8, %d4
    move.b  2(%a5), %d4
    swap    %d4
    move.b  1(%a5), %d4
    lsl.w   #8, %d4
    move.b  (%a5), %d4
    lsl.l   #3, %d2
    add.l   8(%a4), %d2
    lea     (%a3,%d2.l), %a5            | this block of the bitmap
    move.w  %d6, %d1
    lsr.w   #3, %d1
    and.w   #7, %d1
    moveq   #0, %d2
    moveq   #0, %d3
    bra.s   5f
4:  move.b  (%a5)+, %d2
    move.b  (%a2,%d2.w), %d3
    add.l   %d3, %d4
5:  dbra    %d1, 4b
    move.w  %d6, %d1
    and.w   #7, %d1
    moveq   #-1, %d2
    lsl.b   %d1, %d2
    not.b   %d2
    and.b   (%a5), %d2
    and.w   #255, %d2
    move.b  (%a2,%d2.w), %d3
    add.l   %d3, %d4
    move.l  %d4, %d2
    lsl.l   #3, %d2
    add.l   %d4, %d2
    add.l   %d2, %d2
    add.l   4(%a4), %d2
full:
    BITS
    and.l   #0x3FFFF, %d4
    move.l  %d4, %d2
entry:                                  | the place in the eight copies of the loop
    add.l   %d2, %d7
    move.w  %d2, %d1
    lsr.l   #3, %d2
    mulu    #19, %d2
    lea     (%a3,%d2.l), %a5
    and.w   #7, %d1
    add.w   %d1, %d1
    add.w   %d1, %d1
    jmp     5f(%pc,%d1.w)
5:  .rept   8
    bra.w   3f
    .endr
3:  addq.l  #1, %d6
    cmp.l   52(%sp), %d6
    bcs     1b
    move.l  %d7, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
