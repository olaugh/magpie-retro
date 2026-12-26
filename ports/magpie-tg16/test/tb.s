; bank 0 of the test images: each engine call with an end that tools/h6.c sees ($DB, no instruction). $E000 + 16 n
        .setcpu "huc6280"
        .include "map.inc"
        .segment "FIX"
        .macro ENT bank, at
        .align 16
        lda #bank
        tam WC
        jsr at
        .byte $DB
        .endmacro
        ENT E3BANK, $C000               ; $E000 search
        ENT E3BANK, $C003               ; $E010 exchanges
        ENT E2BANK, $C000               ; $E020 rack
        ENT E2BANK, $C003               ; $E030 a play on the board
        ENT E2BANK, $C006               ; $E040 a word?
        ENT E2BANK, $C009               ; $E050 an empty board
        ENT E2BANK, $C00C               ; $E060 the board put aside
        ENT E2BANK, $C00F               ; $E070 and back
irq:    rti
        .segment "PJ"
        rts
        .segment "VEC"
        .word irq, irq, irq, irq, $E000
