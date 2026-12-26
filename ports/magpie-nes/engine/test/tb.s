; bank 127 of the test images: each engine call with an end that n5.c's nes_bench sees. $E000 + 8 n: bank n of the table, entry n
        .setcpu "6502"
        .include "map.inc"
        .segment "FIX"
.macro  CALL bank, at
        lda #$80 | bank
        sta WC
        jsr at
        .byte $02
.endmacro
        .macro ENT bank, at
        .align 16
        CALL bank, at
        .endmacro
        ENT E3BANK, $C000               ; $E000 search
        ENT E3BANK, $C003               ; $E010 exchanges
        ENT E2BANK, $C000               ; $E020 rack
        ENT E2BANK, $C003               ; $E030 a play on the board
        ENT E2BANK, $C006               ; $E040 a word?
        ENT E2BANK, $C009               ; $E050 an empty board
        ENT E2BANK, $C00C               ; $E060 the board put aside
        ENT E2BANK, $C00F               ; $E070 and back
        .segment "PJ"
        rts
        .segment "VEC"
        .word 0, $E000, 0
