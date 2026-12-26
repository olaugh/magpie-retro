; the same bytes at the same place in E1BANK and E3BANK: from one to the other
.macro  SWITCH a1, a2
a1:     lda #$80 | E1BANK
        sta WC
        jmp run
a2:     lda #$80 | E1BANK
        sta WC
        jsr start1
        lda #$80 | E3BANK
        sta WC
        rts
.endmacro
