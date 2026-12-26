| The bounds for the 68000: shadow_c, sright, grow and bound of common/engine.c in one.
| A square of fit[]: kind (byte), word multiplier (byte), points (word), points across (word), spare (word)
| a0 square  a1 leftmost  a2 -> keepval of the tiles left  a3 a4 a5 -> dsum by free tiles, on DL or better, on TL  a6 square after the anchor
| d2 fixed points  d3 points across  d4 word multiplier  d7 best bound
    .text
    .globl shadow68
| takes the square at a0 into the span
    .macro GROW
    subq.l  #2, %a2
    move.b  1(%a0), %d0
    subq.b  #1, %d0
    beq.s   3f
    move.w  %d4, %d1
    add.w   %d4, %d4
    subq.b  #1, %d0
    beq.s   3f
    add.w   %d1, %d4
3:  move.b  (%a0), %d0
    subq.b  #5, %d0
    bne.s   4f
    add.w   2(%a0), %d2
    add.w   4(%a0), %d3
    bra.s   5f
4:  addq.l  #1, %a3
    addq.b  #2, %d0
    bmi.s   5f
    addq.l  #1, %a4
    tst.b   %d0
    beq.s   5f
    addq.l  #1, %a5
5:
    .endm
shadow68:                       | (anchor's place, leftmost place)
    movem.l %d2-%d7/%a2-%a6, -(%sp)
    move.w  #-32000, %d7
    lea     fit, %a6
    move.l  48(%sp), %d0
    lsl.w   #3, %d0
    lea     (%a6,%d0.w), %a0
    tst.b   (%a0)
    beq     out
    move.l  52(%sp), %d0
    lsl.w   #3, %d0
    lea     (%a6,%d0.w), %a1
    lea     8(%a0), %a6
    lea     dsum, %a3
    movea.l %a3, %a4
    movea.l %a3, %a5
    moveq   #0, %d0
    move.b  nrack, %d0
    add.w   %d0, %d0
    lea     keepval, %a2
    adda.w  %d0, %a2
    moveq   #0, %d2
    moveq   #0, %d3
    moveq   #1, %d4
    GROW
    cmpa.l  #fit, %a0           | tiles before the anchor are fixed
    beq.s   outer
    cmpi.b  #1, -8(%a0)
    bne.s   outer
1:  subq.l  #8, %a0
    add.w   2(%a0), %d2
    cmpa.l  #fit, %a0
    beq.s   2f
    cmpi.b  #1, -8(%a0)
    beq.s   1b
2:  movea.l %a0, %a1
outer:
    movem.l %d2-%d4/%a0/%a2-%a5, -(%sp)
    movea.l %a6, %a0
walk:
    cmpi.b  #1, (%a0)
    bne.s   bound
    add.w   2(%a0), %d2
    addq.l  #8, %a0
    bra.s   walk
bound:
    moveq   #0, %d0
    move.b  (%a3), %d0
    moveq   #0, %d1
    move.b  (%a4), %d1
    add.w   %d1, %d0
    move.b  (%a5), %d1
    add.w   %d1, %d0
    add.w   %d2, %d0
    move.w  %d4, %d1
    subq.w  #1, %d1
    beq.s   1f
    mulu.w  %d4, %d0
1:  add.w   %d3, %d0
    lsl.w   #3, %d0
    add.w   (%a2), %d0
    cmp.w   %d7, %d0
    ble.s   2f
    move.w  %d0, %d7
2:  cmpa.l  #keepval, %a2
    beq.s   done
    tst.b   (%a0)
    beq.s   done
    GROW
    addq.l  #8, %a0
    bra     walk
done:
    movem.l (%sp)+, %d2-%d4/%a0/%a2-%a5
    cmpa.l  %a1, %a0
    beq.s   out
    cmpa.l  #keepval, %a2
    beq.s   out
    subq.l  #8, %a0
    tst.b   (%a0)
    beq.s   out
    GROW
    bra     outer
out:
    move.w  %d7, %d0
    movem.l (%sp)+, %d2-%d7/%a2-%a6
    rts
