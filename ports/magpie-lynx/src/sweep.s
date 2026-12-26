; The search turned round, for a 65C02 that can read its cartridge only forwards: one pass over the words does all starting squares of a batch.
; What waits is kept in lists, one for each block of the cartridge; when a block's turn comes its entries are dealt by the place in it, and so on to the end of the block.
; Children always stand after their parents (host/mkcart.cpp), so nothing is ever read twice in a pass, and a pass can not take longer than reading the words from end to end.
; host/hw.c does the same in C, a word at a time. All equities are biased by $8000, so that they compare without a sign. The position is written by position() in eng.c,
; the plays go into hits[], best first. ZP_STOP ends it at the next block. Called at SWEEP; mem.h says where everything lies
        .pc02
        .include "mem.inc"
        .import _hits, _nh, _want, _nerf
        .export st_over, st_states, st_sweeps
RCART0  = $FCB2
SYSCTL1 = $FD87
IODIR   = $FD8A
IODAT   = $FD8B
BUF     = $7000                 ; the block being read
BHL     = $7800                 ; what waits, by block
BHH     = $7900
GHL     = $7A00                 ; within the block, by offset / 8
GHH     = $7B00
DIRL    = $7C00                 ; where the block's chunks start
LETT    = $7E00                 ; four pages of the words' file, and
KIND    = $7F00
PB      = $8000
PN      = $8100
ADV     = $8200                 ; bytes to the next arc; with $80: the last arc, or one that needs a look
SLOT    = $8300                 ; the places of the rack that fit an arc
HIB     = $8400
POPC    = $8500
GSUM    = POPC+$80              ; 32 bytes: not 0 if one of eight places holds something
FTILE   = $8600                 ; the squares of the starts in this batch, 16 for each
FACR    = $8700
FWB     = $8800
FLBP    = $8900
FAVS    = $8A00
FSET    = $8B00                 ; four pages, a byte of the set of letters in each
FEND    = $8F00                 ; $80: a word may end here
FEL     = $9000
FEH     = $9100
POOL    = $9200
REC     = 17                    ; the next one, the list, the square, the tiles used, ms, cs, wm, and from LET0 on the letters laid
LET0    = 10
        .zeropage
p:      .res 2                  ; the list
r:      .res 2                  ; the entry
q:      .res 2
s:      .res 2
free:   .res 2
top:    .res 2
T:      .res 2
off:    .res 2
fil:    .res 2                  ; the block is in memory up to here
pos:    .res 1
used:   .res 1
ms:     .res 1
cs:     .res 2
wm:     .res 1
avail:  .res 1
tl:     .res 1
yy:     .res 1
code:   .res 1
u2:     .res 1
v:      .res 1
m:      .res 1
chk:    .res 1                  ; the child: 0 none, 1 at chl/chh in this block, 2 block chh, chunk chl
chl:    .res 1
chh:    .res 1
ynext:  .res 1
lett:   .res 1
nms:    .res 1
ncs:    .res 2
nwm:    .res 1
blk:    .res 1
gr:     .res 1
bound:  .res 2                  ; the granule's end
pend:   .res 2
cnt:    .res 1
kk:     .res 1
kmax:   .res 1
zb:     .res 1
zz:     .res 1
nl:     .res 1                  ; the letters laid so far, as the entry had it
nn:     .res 1                  ; and now
absent: .res 1                  ; the places the rack does not have, always "used"
zcur:   .res 1
zsave:  .res 1
bsz:    .res 1
glo:    .res 1
ghi:    .res 1
gstep:  .res 1
tmp:    .res 2
gate:   .res 1                  ; the first letters of this pass count
ovsp:   .res 1
pl:     .res 7
off2:   .res 1
zof:    .res 16                 ; the batch's starts as the position numbers them
BPOP:   .res 1                  ; popular children
        .bss
kf:     .res 9
kn:     .res 16
page:   .res 9
st_sweeps: .res 2
st_states: .res 3
st_over: .res 2
        .segment "EXTRA"
wmul3:  .repeat 28, i
        .byte i*3
        .endrepeat
bitt:   .byte 1,2,4,8,16,32,64,128
        .segment "ENTRY"
        jmp sweep
        .code
; the cartridge's block A: eight bits into the shift register, highest first. 0 is where the next byte comes from then. Only bit 1 of the port is an output
.macro shiftbit
        sta IODAT
        stx SYSCTL1
        sty SYSCTL1
.endmacro
select: ldx #2
        stx IODIR
        inx
        ldy #2
        asl a
        rol a
        rol a
        shiftbit
        .repeat 7
        rol a
        shiftbit
        .endrepeat
        rts
; the four tables of the words' file, from the block before the words; and those that are worked out
        .segment "EXTRA"        ; a page in the middle of the tables
tables:
        lda #<(BK_DICT)
        jsr select
        lda RCART0
        sta BPOP
        lda RCART0
        stz p
        lda #>LETT
        sta p+1
        ldx #4
        ldy #0
@a:     lda RCART0
        sta (p),y
        iny
        bne @a
        inc p+1
        dex
        bne @a
        ldx #0
@b:     lda KIND,x
        and #7
        cmp #3
        beq @far
        ldy KIND,x
        bmi @far
        inc a                   ; 0: not used but last; 2: three bytes? no, code and one more
        and #2
        ora #2
        .byte $2C
@far:   lda #$80
        sta ADV,x
        txa                     ; the highest bit
        ldy #0
        cmp #0
        beq @h0
        ldy #128
        sty tmp
@h:     txa
        and tmp
        bne @h1
        lsr tmp
        bra @h
@h1:    ldy tmp
@h0:    tya
        sta HIB,x
        txa
        ldy #0
@c:     lsr a
        bcc @d
        iny
@d:     cmp #0
        bne @c
        tya
        sta POPC,x
        inx
        bne @b
        rts

        .code
; the list at off in memory, whole; p points to it
need:   lda off
        sta p
        lda off+1
        ora #>BUF
        sta p+1
        lda off
        cmp fil
        lda off+1
        sbc fil+1
        bcs @new
        rts
@new:   phx
        lda fil
        sta q
        lda fil+1
        ora #>BUF
        sta q+1
        ldy #0
        sec
        lda off                 ; what stands between: copied, for another list of these 8 bytes may be in it
        sbc fil
        beq @parse
        tax
@gap:   lda RCART0
        sta (q),y
        iny
        dex
        bne @gap
        tya
        clc
        adc q
        sta q
        bcc @g1
        inc q+1
@g1:    ldy #0
@parse: lda RCART0
        sta (q),y
        iny
        tax
        lda ADV,x
        bmi @look
        lda RCART0              ; code and one byte
        sta (q),y
        iny
        bra @parse
@look:  lda KIND,x
        and #7
        cmp #2
        bcc @two
        beq @one
        lda RCART0
        sta (q),y
        iny
        inc a
        bne @one
        lda RCART0
        sta (q),y
        iny
@one:   lda RCART0
        sta (q),y
        iny
@two:   lda KIND,x
        bpl @parse
        tya
        clc
        adc q
        sta fil
        lda q+1
        adc #0
        and #7
        sta fil+1
        bcc @end
@end:   bne @ok                 ; at the block's end fil is 2048
        lda fil
        bne @ok
        lda #8
        sta fil+1
@ok:    plx
        rts

; the search. A batch of starts, a pass; with blanks, or when the room for what waits is too small, a pass for some of the first letters only
sweep:  jsr tables
        stz st_sweeps
        stz st_sweeps+1
        stz st_states
        stz st_states+1
        stz st_states+2
        stz st_over
        stz st_over+1
        lda B_FULL
        eor #$7F
        sta absent
        jsr enough
        ldx #0                  ; the rack's places by arc
@sl:    ldy LETT,x
        lda B_LSLOT,y           ; with those of the blanks, for the letters a blank may be
        sta SLOT,x
        stz BHH,x
        stz GHH,x
        inx
        bne @sl
        ldx B_BLANK
        ldy POPC,x
        lda bsizes,y
        sta bsz
        lda gsteps,y
        sta gstep
        stz zcur
@batch: lda zcur
        sta zsave
        jsr gather
        lda zb
        bne @go
@end:   rts
@go:    lda #1
        sta glo
@grp:   lda glo
        clc
        adc gstep
        dec a
        cmp #27
        bcc @g1
        lda #26
@g1:    sta ghi
        jsr pass
        lda ZP_STOP
        bne @end
        bcs @over
        lda ghi
        cmp #26
        bcs @batch
        inc a
        sta glo
        bra @grp
@over:  inc st_over
        bne @o1
        inc st_over+1
@o1:    jsr wipe
        lda gstep               ; fewer first letters; at one letter, fewer starts
        lsr a
        beq @half
        sta gstep
        bra @grp
@half:  lda bsz
        lsr a
        bne @o2
        inc a
@o2:    sta bsz
        lda zsave
        sta zcur
        jsr gather
        bra @grp
        .segment "EXTRA"
bsizes: .byte 16,16,16
gsteps: .byte 26,13,3
        .code
wipe:   ldx #0
@a:     stz BHH,x
        stz GHH,x
        inx
        bne @a
        ldx #31
@b:     stz GSUM,x
        dex
        bpl @b
        rts

; up to bsz starts whose bound is over T, their squares into the batch's tables. zb: how many
gather: ldx #8
@k:     lda #$FF
        sta kf,x
        dex
        bpl @k
        stz zb
        stz kmax
@next:  ldx zcur
        cpx B_N
        bcc @t0
        rts
@t0:    lda zb
        cmp bsz
        bcc @t1
        rts
@t1:    inc zcur
        lda B_ORD,x
        tax
        stx zz
        jsr epoint
        ldy B_ZF,x
        lda T
        cmp (p),y
        lda T+1
        sbc (q),y
        bcs @next
        lda zb                  ; bounds
        asl a
        asl a
        asl a
        asl a
        sta pos
        tax
        ldy #0
@e:     lda (p),y
        sta FEL,x
        lda (q),y
        sta FEH,x
        inx
        iny
        cpy #15
        bne @e
        ldx zz                   ; the line's squares
        lda B_ZLINE,x
        stz p+1
        asl a
        asl a
        asl a
        asl a
        rol p+1
        sta p
        lda p+1
        clc
        adc #>B_LINES
        sta p+1
        lda pos
        sta q
        lda #>FTILE
        sta q+1
        ldx #9
@f:     ldy #15
@g:     lda (p),y
        sta (q),y
        dey
        bpl @g
        inc p+1
        inc p+1
        inc q+1
        dex
        bne @f
        ldx zz                   ; where words may end, and how many open squares come first
        lda B_ZCN,x
        sta cnt
        sec
        sbc B_ZF,x
        tay
        cpy kmax
        bcc @m
        sty kmax
@m:     ldx zb
        lda zz
        sta zof,x
        lda kf,y
        sta kn,x
        txa
        sta kf,y
        lda cnt
        sta zcn,x
        ldx pos
        ldy #0
@h:     lda #0
        cpy cnt
        bcc @i
        lda FTILE+1,x
        beq @j
        lda #0
        .byte $2C
@j:     lda #$80
@i:     sta FEND,x
        inx
        iny
        cpy #15
        bne @h
        inc zb
        jmp @next
; p, q: the bounds of start x, low and high bytes
epoint: stz p+1
        txa
        asl a
        rol p+1
        asl a
        rol p+1
        asl a
        rol p+1
        asl a
        rol p+1
        sta p
        sta q
        lda p+1
        clc
        adc #>B_EL
        sta p+1
        lda q
        clc
        adc #<(B_EH-(B_EL&$FF00))
        sta q
        lda p+1
        adc #>(B_EH-(B_EL&$FF00))
        sta q+1
        rts

; one pass. Carry set: no room, begin again with less
pass:   inc st_sweeps
        bne @n
        inc st_sweeps+1
@n:     tsx
        stx ovsp
        stz free+1
        lda #<POOL
        sta top
        lda #>POOL
        sta top+1
        stz pend
        stz pend+1
        ldx #1
        lda glo
        dec a
        bne @g0
        lda ghi
        cmp #26
        beq @g2
@g0:    dex
@g2:    stx gate
        jsr alloc               ; the empty beginning, at block 0, chunk 0
        ldy #2
        lda #0
        sta (r),y
        ldy #5
        lda absent
        ora #$80
        sta (r),y
        ldy #1
        lda #0
        sta (r),y
        lda r
        sta BHL
        lda r+1
        sta BHH
        stz blk
@blk:   ldx blk
        lda BHH,x
        bne @do
@skip:  lda ZP_STOP
        bne @fin
        inc blk
        bne @blk
@fin:   clc
        rts
@do:    jsr block
        lda pend
        ora pend+1
        beq @fin
        bra @skip
overflow:
        ldx ovsp
        txs
        sec
        rts

fresh:  lda top
        sta r
        lda top+1
        sta r+1
        cmp #>(REGEND-REC)
        bcs overflow
        lda top
        adc #REC
        sta top
        bcc @a
        inc top+1
@a:     inc pend
        bne @b
        inc pend+1
@b:     rts
alloc:  lda free+1
        beq fresh
        sta r+1
        lda free
        sta r
        lda (r)
        sta free
        ldy #1
        lda (r),y
        sta free+1
        inc pend
        bne @a
        inc pend+1
@a:     rts

block:  lda blk
        clc
        adc #<(BK_DICT+1)
        jsr select
        ldx RCART0              ; the chunks and their sizes
        stx cnt
        inx
        stx fil
        stz fil+1
        bne @s0
        inc fil+1
@s0:    ldx #7
        lda #$FF
@s9:    sta page,x
        dex
        bpl @s9
        ldy #0
        ldx #0
        clc
        lda fil
@s:     sta DIRL,x
        adc RCART0
        inx
        bcs @up
@s1:    cpx cnt
        bcc @s
        bra @s2
@up:    pha                     ; chunks from x on stand a page further
        txa
        sta page,y
        iny
        pla
        clc
        cpx cnt
        bcc @s
@s2:
        ldx blk                 ; what waits, by offset / 8
        lda BHL,x
        sta r
        lda BHH,x
        sta r+1
        stz BHH,x
@d:     ldy #2
        lda (r),y
        tax
        lda DIRL,x
        sta (r),y
        sta off
        jsr dirh
        sta off+1
        ldy #3
        sta (r),y
        lda (r)
        sta q
        ldy #1
        lda (r),y
        sta q+1
        jsr hang
        lda q
        sta r
        lda q+1
        sta r+1
        bne @d
        ldy #0
@g8:    lda GSUM,y
        bne @s8
@n8:    iny
        cpy #32
        bne @g8
        rts
@s8:    tya                     ; one of these eight, or more
        asl a
        asl a
        asl a
        tax
@g:     lda GHH,x
        bne @work
@gn:    inx
        txa
        and #7
        bne @g
        txa
        dec a
        lsr a
        lsr a
        lsr a
        tay
        lda #0
        sta GSUM,y
        bra @n8
@work:  stx gr
        stz tmp                 ; leave out what stands before it
        txa
        asl a
        rol tmp
        asl a
        rol tmp
        asl a
        rol tmp
        sta q
        sec
        sbc fil
        tay
        lda tmp
        sbc fil+1
        bcc @have
        tax
        lda q
        sta fil
        lda tmp
        sta fil+1
        stx tmp                 ; tmp, y: how many. 64 reads in a row, entered so that the rest come first
        tya
        and #63
        beq @x0
        eor #$FF
        sec
        adc #64
        sta q
        asl a
        clc
        adc q
        adc #<skips
        sta q
        lda #>skips
        adc #0
        sta q+1
        jsr @into
@x0:    tya
        lsr tmp
        ror a
        lsr tmp
        ror a
        lsr tmp
        ror a
        lsr a
        lsr a
        lsr a
        tax
        beq @have
@x1:    jsr skips
        dex
        bne @x1
        bra @have
@into:  jmp (q)
@have:  ldx gr
@pop:   lda GHL,x
        sta r
        lda GHH,x
        sta r+1
        lda (r)
        sta GHL,x
        ldy #1
        lda (r),y
        sta GHH,x
        jsr entry
        ldx gr
        lda GHH,x
        bne @pop
        jmp @gn
; the high byte of where chunk x starts
dirh:   ldy #$FF
@a:     iny
        txa
        cmp page,y
        bcs @a
        tya
        rts
skips:  .repeat 64
        bit RCART0
        .endrepeat
        rts
; the entry r into the list for off
hang    = *
        lda off+1
        sta tmp
        lda off
        lsr tmp
        ror a
        lsr tmp
        ror a
        lsr tmp
        ror a
        tax
        lda GHL,x
        sta (r)
        ldy #1
        lda GHH,x
        sta (r),y
        lda r
        sta GHL,x
        lda r+1
        sta GHH,x
        txa
        lsr a
        lsr a
        lsr a
        tay
        lda #1
        sta GSUM,y
        rts

; one entry: out of its record, which is free again, and through its list
entry:  inc st_states
        bne @c
        inc st_states+1
        bne @c
        inc st_states+2
@c:     ldy #2
        lda (r),y
        sta off
        iny
        lda (r),y
        sta off+1
        iny
        lda (r),y
        sta pos
        iny
        lda (r),y
        sta used
        bmi @begin
        iny
        lda (r),y
        sta ms
        iny
        lda (r),y
        sta cs
        iny
        lda (r),y
        sta cs+1
        iny
        lda (r),y
        sta wm
        lda #$FF
        sta kk
        ldx used                ; the letters laid
        lda POPC,x
        ldx absent
        sec
        sbc POPC,x
        sta nl
        tax
        inc a
        sta nn
        txa
        beq @n1
        clc
        adc #LET0-1
        tay
@n0:    lda (r),y
        sta pl-1,x
        dey
        dex
        bne @n0
@n1:    jsr give
        ldx pos
        lda T                   ; can a word that ends here or later still be enough?
        cmp FEL,x
        lda T+1
        sbc FEH,x
        bcs @no
        jsr need
        jmp scan
@no:    rts
@begin: and #$7F
        sta used
        tax
        lda POPC,x
        ldx absent
        sec
        sbc POPC,x
        sta kk
        sta nl
        inc a
        sta nn
        dec a
        beq @l0
        ldy #LET0
        ldx #0
@l:     lda (r),y
        sta pl,x
        iny
        inx
        cpx kk
        bne @l
@l0:    jsr give
        jsr need
        ldx kk                  ; the starts whose first square that joins the board comes now
        lda kf,x
        bmi @on
@st:    sta zb
        jsr begins
        ldx zb
        lda kn,x
        bpl @st
@on:    lda kk                  ; a longer beginning
        cmp kmax
        bcs @no
        lda used
        eor #$7F
        beq @no
        sta avail
        jmp longer
give:   lda free
        sta (r)
        ldy #1
        lda free+1
        sta (r),y
        lda r
        sta free
        lda r+1
        sta free+1
        lda pend
        bne @g
        dec pend+1
@g:     dec pend
        rts

; start zb goes on from the kk tiles pl
begins: lda nl
        inc a
        sta nn
        lda zb
        asl a
        asl a
        asl a
        asl a
        sta tmp
        ldy zb                  ; its first square: 16 zb + CN, CN found from the entry kept with it
        lda zcn,y
        ora tmp
        sta pos
        tax
        lda T
        cmp FEL,x
        lda T+1
        sbc FEH,x
        bcs @no
        lda FTILE,x
        bne @ok
        lda used
        eor #$7F
        and FAVS,x
        beq @no
@ok:    stz ms
        stz cs
        stz cs+1
        lda #1
        sta wm
        lda kk
        beq @go
        txa
        sec
        sbc kk
        tax
        ldy #0
@m:     lda pl,y
        bmi @w
        ora FLBP,x
        phy
        tay
        lda B_PTS,y
        ply
        clc
        adc ms
        sta ms
@w:     lda FWB,x
        beq @w0
        phx
        ldx wm
        lsr a
        bcc @w3
        txa
        asl a
        bra @w4
@w3:    lda wmul3,x
@w4:    sta wm
        plx
@w0:    inx
        iny
        cpy kk
        bne @m
        ldx pos
@go:    jmp scan
@no:    rts
        .bss
zcn:    .res 16
        .code

; the list p at square x = pos: every arc that fits, laid
scan:   lda FTILE,x
        beq @sq
        jmp tile
@sq:
        lda used
        eor #$7F
        and FAVS,x
        beq none
        sta avail
        ldy #0
        clc
        lda gate                ; 0: the empty beginning, in a pass for some first letters only
        ora kk
        bne arcs
        jmp first
arcs:   lda (p),y
        tax
        lda SLOT,x
        and avail
        bne hit
next:   lda ADV,x
        bmi odd
        tya                     ; every arc but a far one or the last has two bytes
        adc #2
        tay
        bcc arcs
odd:    lda KIND,x
        bmi done
        iny
        lda (p),y
        inc a
        bne @o
        iny
@o:     iny
        iny
        clc
        bra arcs
done:   rts
none    = done
hit:    sta m
        stx code
        sty yy
        jsr child
        ldx m
        ldy #0
        lda B_BLANK
        and m
        beq @t
        eor m                   ; both a tile and a blank?
        tax
        phx
        lda B_BLANK
        and m
        tax
        jsr blank
        plx
@t:     cpx #0
        beq @e
        lda HIB,x
        ora used
        sta u2
        ldx pos
        ldy nl
        lda lett
        sta pl,y
        ora FLBP,x
        tay
        lda B_PTS,y
        sta v
        jsr put
@e:     ldy yy
        ldx code
        clc
        jmp next
; a blank as letter lett, if the square takes it
blank:  lda HIB,x
        ora used
        sta u2
        lda lett
        lsr a
        lsr a
        lsr a
        clc
        adc #>FSET
        sta s+1
        lda pos
        sta s
        lda lett
        and #7
        tay
        lda (s)
        and bitt,y
        beq @no
        stz v
        ldy nl
        lda lett
        ora #$80
        sta pl,y
        jmp put
@no:    rts
; a tile stands there
tile:   sta tl
        lda gate
        ora kk
        bne @in
        lda tl
        cmp glo
        bcc @done
        cmp ghi
        beq @in
        bcs @done
@in:
        ldy #0
@a:     lda (p),y
        tax
        lda LETT,x
        cmp tl
        beq @f
        lda ADV,x
        bmi @odd
        iny
        iny
        bra @a
@odd:   lda KIND,x
        bmi @done
        iny
        lda (p),y
        inc a
        bne @o
        iny
@o:     iny
        iny
        bra @a
@f:     stx code
        sty yy
        jsr child
        ldx pos
        lda FACR,x              ; its points
        clc
        adc ms
        sta nms
        lda cs
        sta ncs
        lda cs+1
        sta ncs+1
        lda wm
        sta nwm
        lda used
        sta u2
        lda nl
        sta nn
        jmp ends                ; nothing else comes of this entry
@done:  rts
; the first letters of this pass only
first:  lda (p),y
        tax
        lda LETT,x
        cmp glo
        bcc @no
        cmp ghi
        beq @y
        bcs @no
@y:     lda SLOT,x
        and avail
        beq @no
        lda ADV,x               ; as hit does, but back here
        pha
        phy
        phx
        lda SLOT,x
        and avail
        jsr hit1
        plx
        ply
        pla
@no:    lda KIND,x
        bmi @d
        and #7
        cmp #3
        bne @2
        iny
        lda (p),y
        inc a
        bne @2
        iny
@2:     iny
        iny
        cpy #110
        bcc first
@d:     rts
hit1:   sta m
        stx code
        sty yy
        jsr child
        lda B_BLANK
        and m
        beq @t
        tax
        jsr blank
@t:     lda B_BLANK
        eor #$FF
        and m
        beq @e
        tax
        lda HIB,x
        ora used
        sta u2
        ldx pos
        ldy nl
        lda lett
        sta pl,y
        ora FLBP,x
        tay
        lda B_PTS,y
        sta v
        jmp put
@e:     rts

; the arc at yy, its code in code: lett, and where its child is
child:  ldx code
        lda LETT,x
        sta lett
        lda KIND,x
        sta tl+0
        and #7
        beq @none
        cmp #2
        bcc @here
        beq @near
        iny
        lda (p),y
        cmp #$FF
        bne @f
        lda #$40                ; a word ends here
        tsb tl
        iny
        lda (p),y
@f:     sta chh
        iny
        lda (p),y
        tax
        lda chh
        cmp blk
        beq @same
        stx chl
        lda #2
        sta chk
        rts
@none:  stz chk
        rts
@here:  tya
        sec
        adc off
        sta chl
        lda off+1
        adc #0
        sta chh
        lda #1
        sta chk
        rts
@near:  iny
        lda (p),y
        cmp #254
        beq @none
        cmp BPOP
        bcc @pop
        sbc BPOP
        sec
        adc off
        sta chl
        lda off+1
        adc #0
        sta chh
        tya
        clc
        adc chl
        sta chl
        bcc @n1
        inc chh
@n1:    lda #1
        sta chk
        rts
@pop:   tax
        lda PB,x
        sta chh
        ldy PN,x
        sty chl
        cmp blk
        bne @p2
        tya
        tax
@same:  lda DIRL,x              ; a chunk of this block
        sta chl
        jsr dirh
        sta chh
        lda #1
        sta chk
        rts
@p2:    lda #2
        sta chk
        rts

; a tile laid at pos: v its points, u2 the places used then
put:    ldx pos
        lda FACR,x
        cmp #$FF
        beq @free
        clc                     ; the word across
        adc v
        sta tmp
        stz tmp+1
        lda FWB,x
        beq @one
        lsr a
        lda tmp
        bcc @tri
        asl a
        rol tmp+1
        bra @add
@tri:   asl a
        rol tmp+1
        adc tmp
        bcc @add
        inc tmp+1
        bra @add
@one:   lda tmp
@add:   clc
        adc cs
        sta ncs
        lda tmp+1
        adc cs+1
        sta ncs+1
        bra @w
@free:  lda cs
        sta ncs
        lda cs+1
        sta ncs+1
@w:     clc
        lda ms
        adc v
        sta nms
        ldy wm
        lda FWB,x
        beq @w1
        lsr a
        bcc @w3
        tya
        asl a
        tay
        bra @w1
@w3:    lda wmul3,y
        tay
@w1:    sty nwm
; a word may end at pos, or go on
ends:   lda FEND,x
        bpl @on
        bit tl
        bvc @on
        lda ncs                 ; (cs + wm ms) 8 + fin
        sta tmp
        lda ncs+1
        sta tmp+1
        ldy nwm
        lda tmp
@mu:    clc
        adc nms
        bcc @m1
        inc tmp+1
@m1:    dey
        bne @mu
        asl a
        rol tmp+1
        asl a
        rol tmp+1
        asl a
        rol tmp+1
        sta tmp
        lda u2
        and B_FULL
        tay
        lda tmp
        clc
        adc B_FINL,y
        sta tmp
        lda tmp+1
        adc B_FINH,y
        sta tmp+1
        lda T
        cmp tmp
        lda T+1
        sbc tmp+1
        bcs @on
        jsr found
@on:    lda chk
        beq @no
        lda T
        cmp FEL+1,x
        lda T+1
        sbc FEH+1,x
        bcs @no
        lda pos
        and #15
        cmp #14
        beq @no
        jsr alloc
        ldy #2
        lda chl
        sta (r),y
        iny
        lda chh
        sta (r),y
        iny
        lda pos
        inc a
        sta (r),y
        iny
        lda u2
        sta (r),y
        iny
        lda nms
        sta (r),y
        iny
        lda ncs
        sta (r),y
        iny
        lda ncs+1
        sta (r),y
        iny
        lda nwm
        sta (r),y
        ldx nn
        beq @l1
        ldy #LET0
        lda pl
        sta (r),y
        dex
        beq @l1
        iny
        lda pl+1
        sta (r),y
        dex
        beq @l1
        iny
        lda pl+2
        sta (r),y
        dex
        beq @l1
        iny
        lda pl+3
        sta (r),y
        dex
        beq @l1
        iny
        lda pl+4
        sta (r),y
        dex
        beq @l1
        iny
        lda pl+5
        sta (r),y
        dex
        beq @l1
        iny
        lda pl+6
        sta (r),y
@l1:    jmp link
@no:    rts
; the entry r to where its list is
link:   lda chk
        lsr a
        bcs @here
        ldx chh
        lda BHL,x
        sta (r)
        ldy #1
        lda BHH,x
        sta (r),y
        lda r
        sta BHL,x
        lda r+1
        sta BHH,x
        rts
@here:  lda chl
        sta off2
        lda chh
        lsr a
        ror off2
        lsr a
        ror off2
        lsr a
        ror off2
        ldx off2
        lda GHL,x
        sta (r)
        ldy #1
        lda GHH,x
        sta (r),y
        lda r
        sta GHL,x
        lda r+1
        sta GHH,x
        txa
        lsr a
        lsr a
        lsr a
        tay
        lda #1
        sta GSUM,y
        rts
; every arc the rack has a tile for: a beginning one tile longer
longer: ldy #0
@a:     lda (p),y
        tax
        lda SLOT,x
        and avail
        bne @hit
@next:  lda ADV,x
        bmi @odd
        iny
        iny
        bra @a
@odd:   lda KIND,x
        bmi @done
        iny
        lda (p),y
        inc a
        bne @o
        iny
@o:     iny
        iny
        bra @a
@done:  rts
@hit:   sta m
        stx code
        sty yy
        lda kk
        bne @ok
        lda LETT,x
        cmp glo
        bcc @e
        cmp ghi
        beq @ok
        bcs @e
@ok:    jsr child
        lda chk
        beq @e
        lda B_BLANK
        and m
        beq @t
        tax
        lda lett
        ora #$80
        jsr @new
@t:     lda B_BLANK
        eor #$FF
        and m
        beq @e
        tax
        lda lett
        jsr @new
@e:     ldy yy
        ldx code
        bra @next
@new:   sta v
        lda HIB,x
        ora used
        ora #$80
        sta u2
        jsr alloc
        ldy #2
        lda chl
        sta (r),y
        iny
        lda chh
        sta (r),y
        ldy #5
        lda u2
        sta (r),y
        ldy #LET0-1
        ldx #0
        cpx kk
        beq @l1
@l:     iny
        lda pl,x
        sta (r),y
        inx
        cpx kk
        bne @l
@l1:    iny
        lda v
        sta (r),y
        jmp link

; ---- the best so far ----
; T: what the next play must beat
        .segment "EXTRA"
enough: lda _want               ; fewer than are wanted: any
        dec a
        cmp _nh
        bcs @any
        asl a
        asl a
        asl a
        asl a
        tax
        lda _hits,x
        sta T
        lda _hits+1,x
        sta T+1
        rts
@any:   lda #<($8000-4000)
        sta T
        lda #>($8000-4000)
        sta T+1
        rts
        .code
; a word that ends at pos, worth tmp
found:  phx
        lda pos
        lsr a
        lsr a
        lsr a
        lsr a
        tax
        lda zof,x
        tax
        stx fz
        lda nn                  ; one tile only: a play down that makes a word across as well is found there
        dec a
        bne @many
        lda B_ZLINE,x
        cmp #15
        bcc @many
        lda ncs
        ora ncs+1
        beq @many
        plx
        rts
@many:  lda B_OPEN
        beq @val
        ldy B_ZF,x              ; the first play: 6 less for every vowel laid beside a square that doubles a letter
        ldx #0
@o:     cpy #2
        beq @o1
        cpy #6
        beq @o1
        cpy #8
        beq @o1
        cpy #12
        bne @o2
@o1:    lda pl,x
        and #31
        cmp #1
        beq @o3
        cmp #5
        beq @o3
        cmp #9
        beq @o3
        cmp #15
        beq @o3
        cmp #21
        bne @o2
@o3:    lda tmp
        sec
        sbc #6
        sta tmp
        bcs @o2
        dec tmp+1
@o2:    iny
        inx
        cpx nn
        bcc @o
        lda T
        cmp tmp
        lda T+1
        sbc tmp+1
        bcs @out
@val:   lda _nerf
        beq @in
        jsr known
        bcs @out
@in:    lda _nh                 ; X: the place behind the last, or the last if all are taken
        cmp _want
        bcs @full
        inc _nh
        inc a
@full:  dec a
        asl a
        asl a
        asl a
        asl a
        tax
@up:    beq @here
        lda _hits-16,x
        cmp tmp
        lda _hits-15,x
        sbc tmp+1
        bcs @here
        ldy #13
@mv:    lda _hits-16,x
        sta _hits,x
        inx
        dey
        bne @mv
        txa
        sec
        sbc #13+16
        tax
        bra @up
@here:  lda tmp
        sta _hits,x
        lda tmp+1
        sta _hits+1,x
        ldy fz
        lda B_ZLINE,y
        sta _hits+2,x
        lda B_ZF,y
        sta _hits+3,x
        lda pos
        and #15
        sta _hits+4,x
        lda u2
        and B_FULL
        sta _hits+5,x
        ldy #0
@pl:    lda pl,y
        sta _hits+6,x
        inx
        iny
        cpy #7
        bne @pl
        jsr enough
@out:   plx
        rts
; a rated player: carry set if it does not know the word
known:  clc
        rts
        .bss
fz:     .res 1
