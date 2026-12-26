; The cartridge as the engine sees it: MMC5, windows of 8 KB. Every write to the mapper in the engine goes through these macros.
; One table for each lexicon: PB banks a plane of the word graph (letters, low bytes, high bytes of the children), REGS regions of 8 banks
.ifdef CSW24
PB      = 22
REGS    = 3
.else
PB      = 16
REGS    = 2
.endif
LVBANK  = 3*PB                  ; leaves, 4 banks: 48 or 66
WKBANK  = 3*PB+4                ; the rated players' words, 16 or 32 banks: 52 or 70
E1BANK  = 125                   ; the search
E3BANK  = 123                   ; what comes before it, and the exchanges
E2BANK  = 124                   ; rack and leaves, board, words
W6      = $5113                 ; RAM bank at $6000
W8      = $5114                 ; $8000, $80 | bank for ROM
WA      = $5115                 ; $A000
WC      = $5116                 ; $C000
MA      = $5205                 ; the product's low byte when read
MB      = $5206                 ; its high byte
ramb    = $90                   ; the bank at $6000: the interrupt puts it back
.macro  RAMB n
        lda #n
        sta ramb
        sta W6
.endmacro
.macro  RAMBA                   ; the bank in A
        sta ramb
        sta W6
.endmacro
PLACEC  = $FFE0                 ; bank 127: jmp e_place_c, a play for the rated players
