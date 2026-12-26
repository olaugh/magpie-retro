; The resident part's machine code: the start, the interrupt of the picture (buttons, time, the clock's digits), the card, and the parts that come from it.
; 65C02 at 4 MHz; the assembler is llvm-mos's. K_... are mem.h's numbers (tools/build.py)
        .include "mem_gnu.inc"
RCART0  = 0xFCB2
SYSCTL1 = 0xFD87
IODIR   = 0xFD8A
IODAT   = 0xFD8B
        .section .boot,"ax",@progbits
        .globl _start
_start: sei
        cld
        ldx #0xFF
        txs
        lda #0x0C               ; no ROM: the vectors and FE00 are RAM. The chips stay
        sta 0xFFF9
        ldx #7                  ; the timers: 0 the lines, 2 the pictures
.Lt:    stz 0xFD01,x
        stz 0xFD11,x
        stz 0xFD19,x
        dex
        bpl .Lt
        ldx #.Lregse-.Lregs-3
.Lr:    lda .Lregs,x
        sta .Lz1+1
        lda .Lregs+1,x
        sta .Lz1+2
        lda .Lregs+2,x
.Lz1:   sta 0xFD00
        dex
        dex
        dex
        bpl .Lr
        lda #>(__bss_size)    ; the variables: 0
        tax
        lda #<(__bss_start)
        sta ZP_KP
        lda #>(__bss_start)
        sta ZP_KP+1
        lda #0
        tay
.Lb:    sta (ZP_KP),y
        iny
        bne .Lb
        inc ZP_KP+1
        dex
        bpl .Lb
        ldx #0x5F
.Lz:    stz 0x20,x
        dex
        bpl .Lz
        lda #<(__stack)
        sta __rc0
        lda #>(__stack)
        sta __rc1
        lda #<(irq)
        sta 0xFFFE
        lda #>(irq)
        sta 0xFFFF
        lda #<(nmi)
        sta 0xFFFA
        lda #>(nmi)
        sta 0xFFFB
        lda #0xFF
        sta 0xFD80
        cli
        jsr uiload
        jmp REGION
.Lregs: .byte 0x92,0xFD,0x0D    ; the picture: four bits a pixel, colour, on
        .byte 0x93,0xFD,0x29
        .byte 0x0A,0xFD,0x68    ; 105 lines
        .byte 0x09,0xFD,0x9F
        .byte 0x08,0xFD,0x68
        .byte 0x01,0xFD,0x18    ; of 159 microseconds
        .byte 0x00,0xFD,0x9E
        .byte 0x8A,0xFD,0x1A
        .byte 0x8B,0xFD,0x0B
        .byte 0x94,0xFD,0x00
        .byte 0x95,0xFD,0xDC
        .byte 0x90,0xFC,1       ; Suzy may have the bus
        .byte 0x92,0xFC,0       ; and multiplies without signs
        .byte 0x83,0xFC,0xF3
.Lregse:
        .text
nmi:    rti
irq:    phx
        pha
        lda 0xFD81
        sta 0xFD80
        and #4
        beq .Lix
        phy
        inc ZP_TICKS
        bne .Li1
        inc ZP_TICKS+1
.Li1:   lda 0xFCB0              ; the buttons
        tax
        eor ZP_HELD
        stx ZP_HELD
        and ZP_HELD
        tax
        tsb ZP_TAPS
        and cutkeys
        beq .Li2
        lda #2
        tsb ZP_STOP
.Li2:   lda 0xFCB1              ; pause
        and #1
        tay
        eor ZP_HELDP
        sty ZP_HELDP
        and ZP_HELDP
        beq .Li3
        sta ZP_TAPP
        lda cutkeys
        beq .Li3
        lda #2
        tsb ZP_STOP
.Li3:   lda limit               ; the time a job may take
        ora limit+1
        beq .Li4
        lda ZP_TICKS
        sec
        sbc began
        tax
        lda ZP_TICKS+1
        sbc began+1
        cpx limit
        sbc limit+1
        bcc .Li4
        lda #1
        tsb ZP_STOP
.Li4:   lda ZP_CKON
        beq .Li5
        dec ZP_CKFR
        bne .Li5
        lda #60
        sta ZP_CKFR
        jsr second
.Li5:   ply
.Lix:   pla
        plx
        rti
; a second less, and its digits drawn: 4 pixels wide, 5 lines high, two bytes a line; the colon stands between 2 and 3
second: ldx #3
.Ls:    lda ZP_CKD,x
        bne .Ls1
        lda .Lten,x
        sta ZP_CKD,x
        dex
        bpl .Ls
        stz ZP_CKON             ; it was 0:00
        ldx #3
.Ls0:   stz ZP_CKD,x
        dex
        bpl .Ls0
        rts
.Ls1:   dec ZP_CKD,x
        .globl clock_draw
clock_draw:
        ldx #3
.Lc:    lda ZP_CKD,x            ; five bytes of the font each
        cpx #0
        bne .Lc0
        cmp #0
        bne .Lc0
        lda #10                 ; no 0 before the minutes
.Lc0:   sta ZP_IT
        asl a
        asl a
        adc ZP_IT
        sta ZP_IT
        lda .Lat,x
        clc
        adc ZP_CKAT
        sta ZP_IP
        lda ZP_CKAT+1
        adc #0
        sta ZP_IP+1
        phx
        ldy #0
.Lc1:   ldx ZP_IT
        lda .Ldig,x
        inc ZP_IT
        pha
        lsr a
        tax
        lda ZP_CKC,x
        sta (ZP_IP),y
        iny
        pla
        and #1
        asl a
        tax
        lda ZP_CKC,x
        sta (ZP_IP),y
        tya
        clc
        adc #79
        tay
        bcc .Lc1n
        inc ZP_IP+1
.Lc1n:  cpy #<(5*80)
        bne .Lc1
        plx
        dex
        bpl .Lc
        rts
.Lten:  .byte 9,9,5,9
.Lat:   .byte 0,2,5,7
        .globl digits
digits:
.Ldig:  .byte 7,5,5,5,7, 2,6,2,2,7, 7,1,7,4,7, 7,1,3,1,7, 5,5,7,1,1, 7,4,7,1,7, 7,4,7,5,7, 7,1,1,2,2, 7,5,7,5,7, 7,5,7,1,7, 0,0,0,0,0
; ---- the card: block A comes next from its beginning. Eight bits into the shift register, the highest first ----
        .globl cart_block
cart_block:
        phy
        phx
        ldx #2
        stx IODIR
        inx
        ldy #2
        asl a
        rol a
        rol a
        .macro sbit
        sta IODAT
        stx SYSCTL1
        sty SYSCTL1
        .endm
        sbit
        .rept 7
        rol a
        sbit
        .endr
        plx
        ply
        rts
        .globl cart_skip        ; X:A bytes left out
cart_skip:
        tay
        beq .Lk1
.Lk0:   bit RCART0
        dey
        bne .Lk0
.Lk1:   cpx #0
        beq .Lk3
.Lk2:   bit RCART0
        bit RCART0
        bit RCART0
        bit RCART0
        iny
        cpy #64
        bne .Lk2
        ldy #0
        dex
        bne .Lk2
.Lk3:   rts
        .globl now
now:    lda ZP_TICKS+1
.Ln:    tax
        lda ZP_TICKS
        cpx ZP_TICKS+1
        beq .Ln1
        ldx ZP_TICKS+1
        txa
        bra .Ln
.Ln1:   rts
; X blocks from block A on to page KP+1
load:   sta ZP_KN
        lda #0
        sta ZP_KP
.Ll:    lda ZP_KN
        jsr cart_block
        ldy #0
.Ll1:   lda RCART0
        sta (ZP_KP),y
        iny
        lda RCART0
        sta (ZP_KP),y
        iny
        lda RCART0
        sta (ZP_KP),y
        iny
        lda RCART0
        sta (ZP_KP),y
        iny
        bne .Ll1
        inc ZP_KP+1
        lda ZP_KP+1
        and #7
        cmp ZP_KQ
        bne .Ll1
        inc ZP_KN
        dex
        bne .Ll
        rts
uiload: lda #>(REGION)
        ldx #UIBLOCKS
        ldy #BK_UI
        bra ld
prepload:
        lda #>(PREP)
        ldx #PREPBLOCKS
        ldy #BK_PREP
ld:     sta ZP_KP+1
        and #7
        sta ZP_KQ
        tya
        jmp load
; ---- a job of the search's C: A which. The screens go, and come back after it ----
        .globl job
job:    pha
        jsr preps
        stz ZP_KP               ; its variables: 0
        lda #>(PREPBSS)
        sta ZP_KP+1
        lda #0
        ldy #<(PREPBSS)
        ldx #9                  ; pages, 67 to 6F
.Lj:    sta (ZP_KP),y
        iny
        bne .Lj
        inc ZP_KP+1
        dex
        bne .Lj
        pla
        jsr PREP
        pha
        phx
        jsr uiload
        plx
        pla
        rts
; ---- the sweep: over the search's C, which is loaded again ----
        .globl run_sweep
run_sweep:
        lda #BK_SWEEP
        jsr ldlow
        lda #0x7D               ; and a page more
        sta ZP_KP+1
        ldx #1
        jsr .Lp
        jsr SWEEP
preps:  lda #BK_LO              ; the search's C: 3 KB below the position, the rest above it
        jsr ldlow
        jmp prepload
; two blocks from A on to LOCODE, only as far as the position: 3072 bytes
ldlow:  sta ZP_KN
        lda #>(LOCODE)
        sta ZP_KP+1
        stz ZP_KP
        lda ZP_KN
        jsr cart_block
        ldx #8
        jsr .Lp
        lda ZP_KN
        inc a
        jsr cart_block
        ldx #4
.Lp:    ldy #0
.Lp1:   lda RCART0
        sta (ZP_KP),y
        iny
        bne .Lp1
        inc ZP_KP+1
        dex
        bne .Lp
        rts
