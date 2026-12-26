| relocate(from, to, by): adds where the file lies to every child's place, and leaves arcs with none as they are
    .text
    .globl  relocate
relocate:
    movem.l 4(%sp), %a0-%a1
    move.l  12(%sp), %d1
1:  btst    #5, (%a0)
    bne.s   2f
    add.l   %d1, (%a0)
2:  addq.l  #4, %a0
    cmpa.l  %a1, %a0
    bcs.s   1b
    rts
