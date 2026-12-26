; the same bytes at the same place in E1BANK and E3BANK: from one to the other
.macro  SWITCH a1, a2
a1:     lda #E1BANK
        tam WC
        jmp run
a2:     lda #E1BANK
        tam WC
        jsr start1
        lda #E3BANK
        tam WC
        rts
.endmacro
