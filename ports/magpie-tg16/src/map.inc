; The card as the engine sees it. Windows of 8 KB, set with TAM: $0000 the hardware, $2000 the RAM, $4000 letters of the word graph (or leaves), $6000 its other planes,
; $A000 the tables of tab.s, $C000 the engine's banks, $E000 bank 0, always: interrupt, start, calls.
; PB banks a plane, REGS regions of 8 banks. The letters begin at bank $20, so that bank = $20 | region * 8 | page >> 5
.ifdef CSW24
PB      = 22
REGS    = 3
.else
PB      = 16
REGS    = 2
.endif
NWB     = $20
LVBANK  = NWB+3*PB              ; leaves, 4 banks
WKBANK  = LVBANK+4              ; the rated players' words; CSW24's 32 banks go on after $7F at $1A
E1BANK  = 1                     ; the search
E3BANK  = 2                     ; what comes before it, and the exchanges
E2BANK  = 3                     ; rack and leaves, board, words
TBANK   = 4                     ; tables of products
.define W8 #$04                 ; $4000: tam W8
.define WA #$08                 ; $6000
.define WT #$20                 ; $A000
.define WC #$40                 ; $C000
; ---- the video RAM that the picture does not use, word addresses. The picture has $0000 to VPK - 1
VCRS    = $7300                 ; the letters that fit a crossed square: [2][256] of 2 words
VROW    = $7700                 ; the lines as the search sees them: [30] of 48 words
VST     = $7D00                 ; [255] of 2 words: a starting square, the next in its list; its bound
VSH     = $7F00                 ; [256]: heads of the lists
.ifndef PRES
PRES    = 1280                  ; beginnings: 4 words each
.endif
VPR     = VCRS - 3*PRES         ; tiles left | the last tile << 8 (its region << 5, $80 a blank); its parent; its list
VPK     = VPR - PRES            ; the kinds of letters that may follow
VSTASH  = VPK - 1024            ; the board put aside by a simulation (stash.s)
.define VL a:$0002
.define VH a:$0003
; read, or write, from this address on
.macro  VREAD lo, hi
        st0 #1
        lda lo
        sta VL
        lda hi
        sta VH
        st0 #2
.endmacro
.macro  VWRITE lo, hi
        st0 #0
        lda lo
        sta VL
        lda hi
        sta VH
        st0 #2
.endmacro
PLACEC  = $FFE0                 ; bank 0: jmp e_place_c, a play for the rated players
