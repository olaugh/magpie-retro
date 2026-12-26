| memcpy and memset, by long words where both are even
    .text
    .globl  memcpy, memset, memcmp
memcpy: movea.l 4(%sp), %a0
    movea.l 8(%sp), %a1
    move.l  12(%sp), %d1
    move.l  %a0, %d0
    or.w    10(%sp), %d0
    btst    #0, %d0
    bne.s   7f
    move.l  %d1, %d0
    lsr.l   #5, %d0
    beq.s   3f
2:  move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    move.l  (%a1)+, (%a0)+
    subq.l  #1, %d0
    bne.s   2b
3:  moveq   #31, %d0
    and.l   %d0, %d1
7:  subq.l  #1, %d1
    bcs.s   9f
8:  move.b  (%a1)+, (%a0)+
    subq.l  #1, %d1
    bcc.s   8b
9:  move.l  4(%sp), %d0
    rts
memset: movea.l 4(%sp), %a0
    move.l  8(%sp), %d0
    move.l  12(%sp), %d1
    beq.s   9f
    move.w  %a0, -(%sp)
    btst    #0, 1(%sp)
    addq.l  #2, %sp
    beq.s   1f
    move.b  %d0, (%a0)+
    subq.l  #1, %d1
1:  move.b  %d0, -(%sp)
    move.w  (%sp)+, %d0
    move.b  11(%sp), %d0
    move.w  %d0, -(%sp)
    move.w  %d0, -(%sp)
    move.l  (%sp)+, %d0
    move.l  %d2, -(%sp)
    move.l  %d1, %d2
    lsr.l   #3, %d2
    beq.s   3f
2:  move.l  %d0, (%a0)+
    move.l  %d0, (%a0)+
    subq.l  #1, %d2
    bne.s   2b
3:  move.l  (%sp)+, %d2
    moveq   #7, %d0
    and.l   %d0, %d1
    beq.s   9f
    move.b  11(%sp), %d0
4:  move.b  %d0, (%a0)+
    subq.l  #1, %d1
    bne.s   4b
9:  move.l  4(%sp), %d0
    rts
memcmp: movea.l 4(%sp), %a0
    movea.l 8(%sp), %a1
    move.l  12(%sp), %d1
1:  subq.l  #1, %d1
    bcs.s   8f
    cmpm.b  (%a1)+, (%a0)+
    beq.s   1b
    moveq   #1, %d0
    rts
8:  moveq   #0, %d0
    rts
