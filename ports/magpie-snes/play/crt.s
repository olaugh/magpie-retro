; what bank $FD has at $0100: the search's way back into C, and at $0104 C's start
        .section .start,"ax",@progbits
        jmp again
        nop
        jmp begin
again:  jsr record_sn
        .byte 0x6b              ; rtl
begin:  lda #0
        sta __rc0
        lda #$FF
        sta __rc1
        jsr main
stop:   jmp stop
