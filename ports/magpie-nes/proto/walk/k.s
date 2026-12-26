; the walk of the search, for timing: from an entry of the table of beginnings, on over the squares of a line
        .macpack longbranch
        .setcpu "6502"
LB = $5114
CB = $5115
MA = $5205
MB = $5206
c = $00
av = $01
m = $02
arcb = $03
b = $04
v = $05
e = $06
th = $08
lim = $0A
conn = $0B
first = $0C
blk = $0D
nblk = $0E
bank = $0F
pg = $10
lo = $11
hi = $12
dn = $13
bestav = $14
beste = $15
en = $16
ec = $18
j = $1A
p = $1B
dead = $1D
scan = $40
SPG = $42
sav = $47
T = $0300
FINL = $0400
FINH = $0480
LOW = $0500
ONE = $0580
PTS = $0600             ; rows of 32: 0, 1, 2, 3 times
BITS = $0680            ; per letter: bit
BYTE = $06A0
SETS = $06C0            ; 4 x 16: allowed letters of a crossed square
TL = $0700              ; tile there (letter) or 0
SQM = $0710             ; tiles that fit
LM = $0720              ; row of PTS for a tile
WF = $0730              ; 0, 2, 3 word multiplier
XF = $0740              ; crossed?
XP = $0750              ; points of the word across
NX = $0760              ; next square holds a tile
TP = $0770              ; points of the tile there
MS = $0780              ; running, before square c
CL = $0790
CH = $07A0
WM = $07B0              ; times 8
SAV = $07C0
SY = $07D0
SP_ = $07E0
SM = $07F0
SB = $0110
STRIP = $0120
SW = $0130
ENDL = $0140
ENDH = $0150
        .code
        .org $E000
; entries at $6000: node low, page hi byte, region|..: bank, avail, then strip from first: see the harness. 16 bytes each
start:  lda ec
        ora ec+1
        beq fin
        ldy #0
        lda (en),y      ; lo
        sta lo
        iny
        lda (en),y
        sta pg
        iny
        lda (en),y
        sta bank
        iny
        lda (en),y
        sta av
        iny
        lda (en),y      ; square to go on at
        sta c
        iny             ; running sums at that square, as the harness worked them out
        lda (en),y
        ldx c
        sta MS,x
        iny
        lda (en),y
        sta CL,x
        iny
        lda (en),y
        sta CH,x
        iny
        lda (en),y
        sta WM,x
        stx first
        lda bank
        sta LB
        lda pg
        ora #$80
        sta SPG
        jsr on0
        lda en
        clc
        adc #16
        sta en
        bcc :+
        inc en+1
:       lda ec
        bne :+
        dec ec+1
:       dec ec
        lda dead
        beq start
fin:    .byte $02
on0:    ldy lo
; ---- square c, list at pg:y in bank
onsq:   ldx c
        lda TL,x
        bne tile
        lda av
        and SQM,x
        beq ret
        ora #$80
        sta sav
        jmp scan
ret:    ldx c
        lda dead
        bne out
        cpx first
        beq out
        dex
        stx c
        lda TL,x
        bne ret
        cpx lim
        beq :+
        bcs ret
:       lda SAV,x       ; put back
        sta av
        lda SM,x
        bmi rend        ; that was the last arc
        and blk
        bne rblk
        lda SB,x
        sta bank
        sta LB
        lda SP_,x
        sta pg
        ora #$80
        sta SPG
        lda av
        and SQM,x
        ora #$80
        sta sav
        ldy SY,x
        iny
        jmp scan
rend:   and blk
        beq ret
rblk:   ; the same arc again with a blank
        lda SB,x
        sta bank
        sta LB
        lda SP_,x
        sta pg
        ora #$80
        sta SPG
        ldy SY,x
        sty dn
        lda SW,x
        sta arcb
        lda SM,x
        sta m
        jmp blank
out:    rts
tile:   sta b
        lda pg          ; already in SPG when we come from scan
        ora #$80
        sta p+1
        lda #0
        sta p
        ldx c
:       lda (p),y
        and #$1F
        cmp b
        beq found
        lda (p),y
        jmi ret
        iny
        bne :-
found:  lda (p),y
        sta arcb
        sty dn
        lda MS,x
        clc
        adc TP,x
        sta MS+1,x
        lda CL,x
        sta CL+1,x
        lda CH,x
        sta CH+1,x
        lda WM,x
        sta WM+1,x
        lda #0
        sta STRIP,x
        jsr word
        ldx c
        cpx lim
        jcs ret
        jmp down
hitf:   sta m
        stx arcb
        sty dn
        and nblk
        bne real
        lda m
        and blk
        jne blank
        jeq ret         ; the end
; a tile of the rack. A: the bits it could be
real:   tay
        lda LOW,y
        sta b
        ldx c
        lda arcb
        and #$1F
        sta STRIP,x
        ora LM,x
        tay
        lda PTS,y
lay:    sta v
        clc
        adc MS,x
        sta MS+1,x
        lda av
        sta SAV,x
        eor b
        sta av
        lda XF,x
        ora WF,x
        jne hard
        lda CL,x
        sta CL+1,x
        lda CH,x
        sta CH+1,x
        lda WM,x
        sta WM+1,x
laid:   jsr word
        ldx c
        cpx lim
        bcs nodown
        lda m
        sta SM,x
        lda dn
        sta SY,x
        lda bank
        sta SB,x
        lda pg
        sta SP_,x
        lda arcb
        sta SW,x
; to the child of the arc dn, arcb
down:   lda pg
        ora #$A0
        sta p+1
        lda #0
        sta p
        ldy dn
        lda bank
        clc
        adc #22
        sta CB
        lda (p),y
        sta lo
        lda bank
        adc #44
        sta CB
        lda (p),y
        tay             ; high byte: 3 bits of bank, 5 of page
        ora lo
        beq none
        and #0
        lda #$40
        and arcb
        cmp #$40        ; carry: next region
        ldx bank
        lda RB,x        ; region * 8 | $80, or of the next
        bcc :+
        lda RB2,x
:       ora BK,y
        sta bank
        sta LB
        tya
        and #$1F
        sta pg
        ora #$80
        sta SPG
        inc c
        ldy lo
        jmp onsq
none:   ldx c
        lda TL,x
        bne ret2
        lda SAV,x
        sta av
        jmp after
ret2:   jmp ret
nodown: ldx c
        lda SAV,x
        sta av
        cpx lim         ; nothing further is enough: up
        beq after
        bcc after
        jmp ret
; after an arc without children: the blank, the next arc
after:  lda m
        and blk
        bne blank
aft2:   lda m
        bmi ret2
        lda av
        and SQM,x
        ora #$80
        sta sav
        ldy dn
        iny
        jmp scan
; m holds blank bits: lay one as the arc's letter if it fits
blank:  ldx c
        lda m
        and blk
        tay
        lda LOW,y
        sta b
        lda m           ; no blank next time
        and #$80
        sta m
        lda XF,x
        beq bfits
        lda arcb
        and #$1F
        tay
        txa
        ora BYTE,y
        tax
        lda SETS,x
        and BITS,y
        php
        ldx c
        plp
        beq aft2
bfits:  lda arcb
        and #$1F
        ora #$80
        sta STRIP,x
        lda #0
        jmp lay
; crossed or a word multiplier
hard:   lda WF,x
        bne wmul
        lda WM,x
        sta WM+1,x
        lda v
        clc
        adc XP,x
        ldy #0
        sty hi
        jmp cadd
wmul:   cmp #3
        beq :+
        lda WM,x
        asl
        bne :++
:       lda WM,x
        asl
        adc WM,x
:       sta WM+1,x
        lda XF,x
        bne :+
        lda CL,x
        sta CL+1,x
        lda CH,x
        sta CH+1,x
        jmp laid
:       lda v
        clc
        adc XP,x
        sta MA          ; times 2 or 3
        lda WF,x
        sta MB
        lda MB
        sta hi
        lda MA
cadd:   asl             ; to eighths
        rol hi
        asl
        rol hi
        asl
        rol hi
        clc
        adc CL,x
        sta CL+1,x
        lda hi
        adc CH,x
        sta CH+1,x
        jmp laid
; a word that ends at c? x = c
word:   lda arcb
        and #$20
        beq nw
        lda NX,x
        bne nw
        cpx conn
        bcc nw
        ldy av
        lda ONE,y       ; none laid: no. One, down: only if nothing crosses it
        bne few
wgo:
        lda MS+1,x
        sta MA
        lda WM+1,x
        sta MB
        lda MA
        clc
        adc CL+1,x
        sta e
        lda MB
        adc CH+1,x
        sta e+1
        lda e
        clc
        adc FINL,y
        sta e
        lda e+1
        adc FINH,y
        sta e+1
        lda th
        cmp e
        lda th+1
        sbc e+1
        bvc :+
        eor #$80
:       bpl nw
        lda e
        sta th
        lda e+1
        sta th+1
        sty bestav
        stx beste
        ldy #15
:       lda STRIP,y
        sta $0160,y
        dey
        bpl :-
        ldy lim
:       lda th          ; the last square still worth it
        cmp ENDL,y
        lda th+1
        sbc ENDH,y
        bvc :+
        eor #$80
:       bmi :+
        dey
        bpl :--
        inc dead
        iny
:       sty lim
nw:     rts
few:    lsr
        bcs nw
        stx p
:       lda TL,x
        beq :+
        dex
        bpl :-
:       lda XF,x
        ldx p
        cmp #0
        bne nw
        jmp wgo
        .res $FC00-*
BK = $FC00
RB = $FD00
RB2 = $FE00
