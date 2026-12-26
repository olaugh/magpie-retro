| for tools/r68: linked first, at $1000
    .text
    .globl _start
_start:
    jsr     main
    move.l  %d0, 0xFF0004
1:  bra.s   1b
