; Bank TBANK at $A000: products. MULP: a number 0 to 255 times 8, 16, 24, 32, 48, 72, 144, 216 (the word multipliers there can be, in eighths), two pages each, low bytes and high
; SQL ..: quarters of squares: a * b = SQ[a + b] - NS[(a ^ 255) + b]
        .setcpu "huc6280"
        .segment "TB"
.macro  MULT k
        .repeat 256, I
        .byte <(I*k)
        .endrepeat
        .repeat 256, I
        .byte >(I*k)
        .endrepeat
.endmacro
        MULT 8
        MULT 16
        MULT 24
        MULT 32
        MULT 48
        MULT 72
        MULT 144
        MULT 216
        .repeat 512, I
        .byte <(I*I/4)
        .endrepeat
        .repeat 512, I
        .byte >(I*I/4)
        .endrepeat
        .repeat 512, I
        .byte <((I-255)*(I-255)/4)
        .endrepeat
        .repeat 512, I
        .byte >((I-255)*(I-255)/4)
        .endrepeat
