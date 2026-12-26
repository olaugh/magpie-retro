; the compiler's registers and variables, kept in RAM bank 0 meanwhile
zpin:   ldx #31
:       lda zsave,x
        sta 0,x
        dex
        bpl :-
        rts
zpout:  RAMB 0
        ldx #31
:       lda 0,x
        sta zsave,x
        dex
        bpl :-
        rts
