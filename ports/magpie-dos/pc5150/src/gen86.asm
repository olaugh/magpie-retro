; The inner parts of the 5150's search (fast86.h; search86.h says the same in C). nasm -f obj, medium model, 8086 only, DS = SS = DGROUP.
;
;   on86(square, arc, region * 2, left)   carries a word on, square by square, through the word graph; left: a bit for every tile still on the rack
;   tests86()                             the entries pin to pend of a level: those that may go on with a letter of want, carried on from there
;   level86()                             makes the next level from the entries pin to pend, at pout
;   ends86(square, all)                        the bounds of the words that start on a square: endb, lim; 0 when there are none
;   bounds86(line, start)                 the same for every start of a line, put on starts86.h's lists
;   mkline86(line, ...)                   brings one of lines[] up to date with the board and the rack; 0 when nothing is on it or crosses it
;   fits86(line, a, j, b)                 the letters that make a word of the tiles from a to b with themselves at j
;
; What makes it quick on an 8 bit bus: an arc that does not fit costs a string load, a table look-up, an AND and a jump, 7 bytes of code. tmask[arc byte] is
; the rack's tiles that are that letter (or blanks), with 80h for the last arc of the list; AND the tiles still there gives 0 to go on.
; On a square a word crosses, the tiles that fit it are masked in too.
; Registers of the walk: ES:SI next arc, BP its region * 2, BX tmask, CH 80h | tiles left, CL the same less what does not fit, DI the square, in the line itself, DL what the AND gave, DH arc byte
; Places on the line are kept as pointers too: lp its start, firstp the word's, joinp where the beginning ends, connp the first square that joins it to the board, limp the last worth reaching
	cpu 8086
	extern _tmask, _lim, _lp, _limp, _connp, _firstp, _joinp, _fullx, _thresh, _full, _letm, _blkm, _fitp, _LS, _opens, _fin86, _fitn, _fitl, _desc8, _want, _lwant, _pin, _pend, _pout, _tj
	extern _preseg, _bit8, _fullup, _keepval, _nrack, _plays_seen
	extern _word86, _start86, _stn, _stsq, _stdir, _stb, _sthead, _stnext
	group DGROUP _DATA
	segment _DATA public class=DATA
en2:	dw 0
en3:	dw 0
wm:	dw 0
pmask:	db 0
region:	db 0
setlo:	dw 0
sethi:	dw 0
kidoff:	dw 0
bitat:	db 1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 0, 64, 0, 0, 0, 0, 0, 0, 0, 128
entry:	dw 0                            ; the beginning whose letters are still to be put in ST, 0 none
all:	db 0
	segment GEN86_TEXT public class=CODE
	global _on86, _tests86, _level86, _ends86, _bounds86, _mkline86, _fits86
	global _setdelta, kid, kid.gap, kid.far, kid.back, kid.n8, kid.rank, score, score.c, tile, go, scan, again, hit, blank, next, lay, lay.out, fitting, _tests86.go, _level86.entry, _level86.again, _level86.hit, _level86.set, _level86.put, prem, l1, l2, l3, l0, ended, ended.max, _mkline86.cross, _mkline86.free, _mkline86.tile, _fits86.after, _fits86.on   ; names for host/prof.py
%define A_HI 1
%define A_ACC 2
%define A_END 4
; a line (fast86.h's Line), 16 squares a field; di points at a square's K
%define K 0                     ; 0 open, 1 crossed, 2 a tile, 3 the wall
%define XM 18                   ; the rack's tiles that fit a crossed square | 80h
%define TL 34                   ; a tile's letter << 3
%define ST 50                   ; the word being made: 0 where a tile was, else letter << 3, 1 more for a blank
%define P8 66                   ; eighths: a tile's points, or the most a crossed square adds to the word
%define SW 82                   ; 80h crossed, 2, 3 the word's multiplier
%define XB 98                   ; points of what crosses
%define PB 114                  ; the page of ST's points on this square, in eighths; 0 where the square does more than that
%define PQ 180                  ; the page, always
%define FL 130                  ; for the bounds: 1 letter premium, 2 a triple one, 4 double word, 8 triple word, 16 a tile, 32 a tile is next, 64 crossed, 128 no further
%define XL 148                  ; the most the crossing word makes, in eighths: low bytes, high bytes
%define XH 164
	extern _prelim                  ; no more entries from there on

; the word that ends on square di: worth looking at?
%macro WORD 0
	cmp byte [di + K + 1], 2        ; a tile follows: not the end
	je %%no
	cmp di, [_connp]
	jb %%no
	call score
%%no:
%endmacro

; to the list the arc before si (its byte in dh) leads to; %1 when there is none
%macro CHILD 1
	call kid
	jz %1
%endmacro

	extern _npop, _popo, _popr, _dirb, _dirseg, _midseg, _topseg
; the list the arc before si leads to, as host/mkpack.cpp packs them: zero flag when none. In: bp the region * 2, dh the arc. Out: es:si, bp, bx = tmask.
; Changes ax, cl, dx
kid:	dec si
.d:	mov al, [es:si + 7FF0h]         ; the codes are above the letters: how far, setdelta says
	test dh, A_HI
	jnz .far
	xor ah, ah
	or al, al
	jz .none
	sub al, [_npop]
	ja .gap
	add al, [_npop]
	mov si, ax
	mov al, [si + _popr - 1]
	mov bp, ax
	shl si, 1
	mov si, [si + _popo - 2]
	mov es, [bp + _LS]
	or sp, sp                       ; not zero
.none:	ret
.gap:	add si, ax                      ; a little further on, in the same region
	ret                             ; not zero: a place is never 0
	; its rank among the far arcs: the count kept for every 32 arcs, and what lies between, from the nearer end
.far:	push ax
	mov es, [_dirseg]
	mov ax, si
	mov bx, si
	shr bx, 1
	shr bx, 1
	shr bx, 1
	shr bx, 1
	and bl, 0FEh
	add bx, [bp + _dirb]
	xor dx, dx
	test al, 16
	jnz .back
	mov bx, [es:bx]
	mov es, [bp + _LS]
	and ax, 15
	jz .rank
	sub si, ax
	shr ax, 1
	jnc .even
	mov dl, [es:si]
	and dl, 1
	inc si
.even:	mov bp, ax
	shl bp, 1
	call [cs:bp + .n]
	add dl, dh
	xor dh, dh
	add bx, dx
.rank:	mov es, [_midseg]
	pop ax
	mov ah, [es:bx]
	mov si, ax
	mov cl, bl
	and cl, 3
	shl cl, 1
	shr bx, 1
	shr bx, 1
	mov es, [_topseg]
	mov al, [es:bx]
	shr al, cl
	and ax, 3
	shl si, 1                       ; 18 bits: a region is 32768 arcs
	rcl ax, 1
	shr si, 1
	shl ax, 1
	mov bp, ax
	mov bx, _tmask
	mov es, [bp + _LS]
	or sp, sp
	ret
.back:	mov bx, [es:bx + 2]
	mov es, [bp + _LS]
	and ax, 15
	neg ax
	add ax, 16
	shr ax, 1
	jnc .even2
	mov dl, [es:si]
	and dl, 1
	inc si
.even2:	mov bp, ax
	shl bp, 1
	call [cs:bp + .n]
	add dl, dh
	xor dh, dh
	sub bx, dx
	jmp .rank
.n8:
%assign i 8
%rep 8
.w%[i]:	es lodsw
	and ax, 101h
	add dx, ax
%assign i i-1
%endrep
.w0:	ret
.n:	dw .w0, .w1, .w2, .w3, .w4, .w5, .w6, .w7, .w8

; what the word from firstp to di comes to: if more than thresh, C has a look
score:	push si
	push cx
	push dx
	push bp
	cmp byte [_opens], 0
	jne .c
	mov bx, di
	sub bx, [_lp]
	shl bx, 1
	mov ax, [bx + _endb]
	cmp ax, [_thresh]
	jle .no
	mov si, [entry]
	or si, si
	jnz .fill
.full:	inc word [_plays_seen]
	mov bp, 1                       ; bp the word's multiplier, cx its points, dx the crossing words'
	xor cx, cx
	xor dx, dx
	mov si, [_firstp]
.l:	mov bl, [si + ST]
	or bl, bl
	jz .board
	mov bh, [si + PB]
	or bh, bh
	jz .more
	add cl, [bx]
	adc ch, 0
	inc si
	cmp si, di
	jbe .l
	jmp short .sum
.board:	add cl, [si + P8]
	adc ch, 0
.n:	inc si
	cmp si, di
	jbe .l
.sum:	mov ax, cx
	dec bp
	jz .one
	inc bp
	push dx
	mul bp
	pop dx
.one:	add ax, dx
	mov bp, sp
	mov bl, [bp + 5]                ; ch
	not bl
	and bl, [_full]
	xor bh, bh
	shl bx, 1
	add ax, [bx + _fin86]
	cmp ax, [_thresh]
	jg .c
.no:	pop bp
	pop dx
	pop cx
	pop si
	mov bx, _tmask
	ret
.fill:	push es                         ; the letters of the beginning, from the last back
	push di
	mov es, [_preseg]
	mov cx, [_tj]
	mov di, [_firstp]
	add di, cx
.f:	dec di
	mov ax, [es:si + 6]             ; al the tiles used, 80h for a blank; ah the letter << 3
	and ah, 0F8h
	shl al, 1
	adc ah, 0
	mov [di + ST], ah
	mov si, [es:si + 4]
	loop .f
	mov [entry], cx
	pop di
	pop es
	jmp .full
.more:	mov bh, [si + PQ]               ; crossed, or a word premium
	mov al, [bx]
	xor ah, ah
	add cx, ax
	mov bl, [si + SW]
	or bl, bl
	jns .word
	mov bh, ah
	push bx
	mov bl, [si + XB]
	shl bx, 1
	shl bx, 1
	shl bx, 1
	add ax, bx
	pop bx
	and bl, 7Fh
	jz .cs
	cmp bl, 2
	je .two
	add dx, ax
	add dx, ax
.two:	add dx, ax
.cs:	add dx, ax
	or bl, bl
	jz .n
.word:	cmp bl, 2
	je .dbl
	mov ax, bp
	shl bp, 1
	add bp, ax
	jmp .n
.dbl:	shl bp, 1
	jmp .n
.c:	push es
	mov bp, sp
	mov al, [bp + 7]
	push ax
	mov ax, di
	sub ax, [_lp]
	push ax
	cld
	call far _word86
	add sp, 4
	pop es
	jmp .no

; setdelta(n): the arcs of a region
_setdelta: push bp
	mov bp, sp
	mov ax, [bp + 6]
	mov [cs:kid.d + 3], ax
	pop bp
	retf

_on86:	push bp
	mov bp, sp
	push bx
	push cx
	push dx
	push si
	push di
	push es
	mov di, [bp + 6]
	add di, [_lp]
	mov word [entry], 0
	mov si, [bp + 8]
	mov ch, [bp + 12]
	or ch, 80h
	mov bp, [bp + 10]
	mov es, [bp + _LS]
	mov bx, _tmask
	cld
	call go
	pop es
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop bp
	retf

tile:	mov dl, [di + TL]               ; its letter << 3
.next:
%rep 3
	es lodsb
	xor al, dl
	test al, 0F8h
	jz .found
	test al, A_END
	jnz none
%endrep
	jmp .next
.found:	mov dh, al
	mov byte [di + ST], 0
	test al, A_ACC
	jz .on
	mov al, ch                      ; nothing laid yet: no word of ours
	cmp al, [_fullx]
	je .on
	WORD
.on:	cmp di, [_limp]
	jae none
	CHILD none
	inc di
go:	mov al, [di + K]
	cmp al, 1
	mov cl, ch
	jb scan
	ja .other
	and cl, [di + XM]               ; holds 80h
	jmp short scan
.other:	cmp al, 2
	je tile
none:	ret

scan:	test cl, 7Fh
	jz none
again:
%rep 12
	es lodsb
	xlatb
	and al, cl
	jnz hit
%endrep
	jmp again
hit:	mov dl, al
	mov dh, [es:si - 1]
	and al, 7Fh
	jz none
	and al, [_letm]
	jz blank
	mov ah, al                      ; one of the tiles that are this letter
	neg ah
	and ah, al
	mov al, dh
	and al, 0F8h
	call lay
blank:	mov al, dl
	and al, [_blkm]
	jz next
	mov ah, al
	neg ah
	and ah, al
	cmp byte [di + K], 0
	je .fits
	call fitting                    ; a blank fits by its letter
	jz next
.fits:	mov al, dh
	and al, 0F8h
	inc ax
	call lay
next:	or dl, dl
	js .end
	cmp di, [_limp]                 ; a word found may have brought the last square worth reaching nearer
	jbe again
.end:	ret

; lays tile al, the rack's tile ah, on square di by the arc dh, and goes on from there
lay:	push cx
	push dx
	push si
	push es
	push di
	push bp
	mov [di + ST], al
	not ah
	and ch, ah
	test dh, A_ACC
	jz .on
	WORD
.on:	cmp di, [_limp]
	jae .out
	CHILD .out
	inc di
	call go
.out:	pop bp
	pop di
	pop es
	pop si
	pop dx
	pop cx
	ret

; zero when the letter of dh does not fit square di: fitp, the line's letters, 4 bytes a square
fitting: push bx
	push cx
	mov bl, dh
	rol bl, 1
	rol bl, 1
	and bx, 3
	mov cx, di
	sub cx, [_lp]
	shl cx, 1
	shl cx, 1
	add bx, cx
	add bx, [_fitp]
	mov al, [bx]
	mov bl, dh
	and bx, 38h
	test [bx + bitat], al
	pop cx
	pop bx
	ret

; an entry of a level is 8 bytes: the list to go on from, the letters in it (16 kinds, letter << 3 in bit8 + 4), the entry before, the tiles used | 80h if the last is a
; blank, the last letter << 3 | the list's region. The entries with letters of want (or of the same kind): 8 in a row are looked at before asking whether the level has ended
_tests86: push bp
	push bx
	push cx
	push dx
	push si
	push di
	push es
	cld
	mov es, [_preseg]
	mov si, [_pin]
	mov cx, [_want]
.in:
%assign i 0
%rep 8
	test [es:si + i*8 + 2], cx
	jnz .h%[i]
%assign i i+1
%endrep
	add si, 64
	jc .done
	cmp si, [_pend]
	jb .in
	jmp short .done
%assign i 7
%rep 7
.h%[i]:	add si, byte 8
%assign i i-1
%endrep
.h0:	cmp si, [_pend]
	jb .go
.done:	pop es
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop bp
	retf
.go:	push si
	mov [entry], si                 ; its letters are asked for when there is a word (score)
	mov di, [_joinp]
	cmp di, [_firstp]
	jne .some
	mov word [entry], 0
.some:	mov ch, [es:si + 6]
	not ch
	and ch, [_full]
	or ch, 80h
	mov bl, [es:si + 7]
	and bx, 7                       ; the region
	shl bx, 1
	mov bp, bx
	mov si, [es:si]
	mov es, [bp + _LS]
	mov bx, _tmask
	call go
	pop si
	cmp word [_limp], 0
	je .stop
	mov es, [_preseg]
	mov cx, [_want]
	add si, 8
	jmp .in
.stop:	jmp .done

_level86: push bp
	push bx
	push cx
	push dx
	push si
	push di
	push es
	cld
.entry:	mov di, [_pin]
	cmp di, [_pend]
	jb .do
.done:	pop es
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop bp
	retf
.do:	mov es, [_preseg]
	mov ax, [es:di + 2]
	test ax, [_lwant]
	jnz .any
.next:	add word [_pin], 8
	jmp .entry
.any:	mov cx, [es:di + 6]
	mov al, ch
	and ax, 7
	shl ax, 1
	mov bp, ax
	mov ch, cl
	and cl, 7Fh
	mov [pmask], cl
	not ch
	and ch, [_full]
	or ch, 80h
	mov cl, ch
	mov si, [es:di]
	mov es, [bp + _LS]
	mov bx, _tmask
.again:
%rep 8
	es lodsb
	xlatb
	and al, cl
	jnz .hit
%endrep
	jmp .again
.hit:	mov dl, al
	mov dh, [es:si - 1]
	and al, 7Fh
	jz .next
	push si
	push es
	push bp
	push cx
	push dx
	CHILD .none
	mov [kidoff], si
	; the letters of that list
	mov ax, bp
	shr al, 1
	mov [region], al
	xor dx, dx
	xor bh, bh
.set:
%rep 3
	es lodsb
	mov bl, al
	and bl, 0F8h
	or dx, [bx + _bit8 + 4]
	test al, A_END
	jnz .all
%endrep
	jmp .set
.all:	mov [setlo], dx
	pop dx
	push dx
	mov es, [_preseg]
	mov di, [_pout]
	mov al, dl
	and al, [_letm]
	jz .blank
	mov ah, al
	neg ah
	and ah, al
	mov al, dh
	and al, 0F8h
	call .put
.blank:	mov al, dl
	and al, [_blkm]
	jz .put2
	mov ah, al
	neg ah
	and ah, al
	or ah, 80h
	mov al, dh
	and al, 0F8h
	call .put
.put2:	mov [_pout], di
.none:	pop dx
	pop cx
	pop bp
	pop es
	pop si
	mov bx, _tmask
	mov ax, [_pout]
	cmp ax, [_prelim]
	ja .fullup
	or dl, dl
	js .next1
	jmp .again
.next1:	jmp .next
.fullup: mov byte [_fullup], 1
	jmp .done
.put:	push ax
	mov ax, [kidoff]
	stosw
	mov ax, [setlo]
	stosw
	mov ax, [_pin]
	stosw
	pop ax
	xchg al, ah
	or al, [pmask]
	or ah, [region]
	stosw
	ret

; The bounds. For every end e of a word from square c: (the points on the board and the most the squares crossed can add + the rack's highest tiles on the open ones, again on
; the letter premiums) * the word's multiplier + the most the crossing words make + keepval of the tiles left. Then endb[e] is made the best from e on.
; cx the word's points, dx the crossing words', bx the tiles left * 2, bp the next of desc8 (the rack's tiles by points, in eighths), si FL's next square, di endb's.
; There is a loop for each multiplier, 1, 2, 3 and any
%macro VALUE 1                          ; the bound with multiplier %1 (0: that in wm)
	mov ax, cx
%if %1 = 2
	shl ax, 1
%elif %1 = 3
	shl ax, 1
	add ax, cx
%elif %1 = 0
	push dx
	mul word [wm]
	pop dx
%endif
	add ax, dx
	add ax, [bx + _keepval]
	stosw
%endmacro
%macro BY 3                             ; the loop for multiplier %1; a double word goes on in %2, a triple in %3
l%1:
%rep 3
	lodsb
	or al, al
	jnz %%some
	dec bx
	dec bx
	js %%out
	add cx, [bp]
	inc bp
	inc bp
	VALUE %1
%endrep
	jmp l%1
%%out:	jmp ended
%%some:	js %%out
	mov ah, al
	test al, 16
	jnz %%points
	dec bx
	dec bx
	js %%out
	test al, 64
	jnz %%cross
	add cx, [bp]
	inc bp
	inc bp
	test al, 1
	jz %%word
	call prem
	jmp short e%1
%%cross: add dl, [si + XL - FL - 1]
	adc dh, [si + XH - FL - 1]
%%points: add cl, [si + P8 - FL - 1]
	adc ch, 0
%%word:	test ah, 12
	jnz %%times
e%1:	test ah, 32                     ; a tile is next: no end
	jnz %%not
	VALUE %1
	jmp l%1
%%not:	mov ax, -32000
	stosw
	jmp l%1
%%times:
%if %1 = 0
	push cx
	mov cx, [wm]
	shl word [wm], 1
	test ah, 4
	jnz %%two
	add [wm], cx
%%two:	pop cx
	jmp e0
%else
	test ah, 4
	jz %%three
%if %1 > 1
	mov word [wm], %1 * 2
%endif
	jmp e%2
%%three:
%if %1 > 1
	mov word [wm], %1 * 3
%endif
	jmp e%3
%endif
%endmacro

prem:	xchg bp, [en2]                  ; an open square with a letter premium: the next highest tile once more, or twice
	add cx, [bp]
	inc bp
	inc bp
	xchg bp, [en2]
	test ah, 2
	jz .ret
	xchg bp, [en3]
	add cx, [bp]
	inc bp
	inc bp
	xchg bp, [en3]
.ret:	ret

; bounds86(line, dir << 8 | the line's square 0): puts the starts of a line whose bound is over thresh into the lists of starts86.h
_bounds86: push bp
	mov bp, sp
	push bx
	push cx
	push dx
	push si
	push di
	push es
	push ds
	pop es
	cld
	mov si, [bp + 6]
	mov [_lp], si
	mov byte [all], 0
	xor si, si
.c:	mov bx, [_lp]
	cmp byte [bx + si + K - 1], 2   ; for square 0 the line before's last byte, never 2
	je .next
	push bp
	push si
	call ends
	pop si
	pop bp
	jz .next                        ; none
	cmp dx, [_thresh]
	jle .next
	mov ax, [bp + 8]
	add ax, si
	mov bx, [_stn]
	cmp bx, 255
	je .over
	inc word [_stn]
	mov [bx + _stsq], al
	mov [bx + _stdir], ah
	mov cx, bx                      ; its list: 2 points each
	shl bx, 1
	mov [bx + _stb], dx
	xor bx, bx
	or dx, dx
	jle .list
	mov bl, 255
	cmp dx, 4096
	jge .list
	shr dx, 1
	shr dx, 1
	shr dx, 1
	shr dx, 1
	mov bl, dl
.list:	mov al, [bx + _sthead]
	mov [bx + _sthead], cl
	mov bx, cx
	mov [bx + _stnext], al
.next:	inc si
	cmp si, 15
	jne .c
	pop es
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop bp
	retf
.over:	push ax                         ; the lists are full: it is searched now
	call far _start86
	pop ax
	mov ax, [bp + 6]
	mov [_lp], ax
	mov byte [all], 0
	jmp .next

_ends86: push bp
	mov bp, sp
	push bx
	push cx
	push dx
	push si
	push di
	push es
	mov si, [bp + 6]
	mov al, [bp + 8]
	mov [all], al
	push ds
	pop es
	cld
	call ends
	mov ax, 0
	jz .ret
	inc ax
.ret:	pop es
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop bp
	retf
; zero when there is no word; else dx is the best of all. Changes everything
ends:	mov di, si
	shl di, 1
	add di, _endb
	push di
	add si, [_lp]
	add si, FL
	mov bp, _desc8
	mov [en2], bp
	mov [en3], bp
	mov bl, [_nrack]
	xor bh, bh
	shl bx, 1
	xor cx, cx
	xor dx, dx
	test byte [si], 16
	jz .open
.lead:	add cl, [si + P8 - FL]          ; tiles come first: no word yet
	adc ch, 0
	mov ax, -32000
	stosw
	inc si
	test byte [si], 16
	jnz .lead
	jmp l1
	; open squares before the first that joins the word to the board: no word yet either
.open:	mov word [wm], 1
.o:	lodsb
	test al, 0D0h
	jnz .joined
	dec bx
	dec bx
	js .out
	add cx, [bp]
	inc bp
	inc bp
	or al, al
	jz .o1
	mov ah, al
	test al, 1
	jz .w
	call prem
.w:	test ah, 12
	jz .o1
	push cx
	mov cx, [wm]
	shl word [wm], 1
	test ah, 4
	jnz .dbl
	add [wm], cx
.dbl:	pop cx
.o1:	mov ax, -32000
	stosw
	jmp .o
.out:	jmp ended
.joined: js .out
	dec si
	mov ax, [wm]
	dec ax
	jz .j1
	dec ax
	jz .j2
	dec ax
	jz .j3
	jmp l0
.j1:	jmp l1
.j2:	jmp l2
.j3:	jmp l3
	BY 1, 2, 3
	BY 2, 0, 0
	BY 3, 0, 0
	BY 0, 0, 0
ended:	pop bx                          ; di past the last end, bx the first
	mov byte [_lim], 255
	mov cx, di
	sub cx, bx
	jz .ret
	dec di
	dec di
	mov dx, [di]
	cmp dx, -32000
	je .ret
	shr cx, 1
	mov ax, di
	sub ax, _endb
	shr ax, 1
	mov [_lim], al
	mov si, di
	std
	cmp byte [all], 0
	je .top
.max:	lodsw
	cmp ax, dx
	jle .keep
	mov dx, ax
.keep:	mov ax, dx
	stosw
	loop .max
	cld
	or sp, sp
.ret:	ret
.t:	mov dx, ax
	dec cx
	jz .tz
.top:	lodsw                           ; the best of all is all that is asked
	cmp ax, dx
	jg .t
	loop .top
.tz:	cld
	or sp, sp
	ret

; mkline86(line, let, csc, crs, bon: the board's from the line's first square): what changed since the line was last looked at, and the squares crossed, which depend on the rack: fitl, fitn entries of 4 bytes, the tiles from the
; highest points down: which byte of the 32 letters, which bit, the tile's bit of the rack, its points
_mkline86: push bp
	mov bp, sp
	push bx
	push cx
	push dx
	push si
	push di
	push es
	cld
	mov di, [bp + 6]
	mov si, [bp + 8]
	mov ax, [bp + 12]
	mov [crsat], ax
	mov ax, [bp + 14]
	mov [bonat], ax
	mov bp, [bp + 10]               ; [bp + si] the points of what crosses, si being one on
	sub bp, si
	dec bp
	xor bx, bx                      ; the square
	xor dx, dx                      ; has
.l:	lodsb
	or al, al
	jnz .tile
	mov al, [bp + si]
	inc al
	jnz .cross
	cmp [di], al
	jne .free
.n:	inc di
	inc bx
	cmp bl, 15
	jne .l
	mov ax, dx
	pop es
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop bp
	retf
.tile:	inc dx
	mov ah, al
	and al, 31
	shl al, 1
	shl al, 1
	shl al, 1
	mov [di + TL], al
	mov byte [di], 2
	or byte [di + FL - 1], 32      ; for the first square, a byte nobody reads
	mov byte [di + FL], 16
	mov byte [di + SW], 0
	xor cx, cx
	or ah, ah
	js .blank
	push bx
	mov bl, ah
	mov cl, [bx + _pts8]
	pop bx
.blank:	mov [di + P8], cl
	jmp .n
.free:	cmp byte [di], 2                ; a tile or a crossing gone: another game, or the endgame's boards
	jne .f1
	and byte [di + FL - 1], 0DFh
.f1:	mov byte [di], 0
	push bx
	add bx, [bonat]
	mov bl, [bx]
	xor bh, bh
	mov ah, [di + PQ]
	mov al, [bx + swof]
	mov [di + SW], al
	or al, al
	jz .f2
	xor ah, ah
.f2:	mov [di + PB], ah
	mov al, [bx + flof]
	mov [di + FL], al
	pop bx
	jmp .n
.cross:	inc dx
	dec al
	push bx
	push dx
	push di
	push si
	mov [di + XB], al
	cmp byte [di], 2                ; a tile was here
	jne .c1
	and byte [di + FL - 1], 0DFh
.c1:	mov cl, al
	xor ch, ch                      ; cx what crosses
	mov byte [di], 1
	mov byte [di + PB], 0
	push bp
	mov si, bx                      ; its letters
	shl si, 1
	shl si, 1
	add si, [crsat]
	add bx, [bonat]
	mov bl, [bx]
	xor bh, bh
	push bx                         ; the premium
	push cx
	mov dx, 80h                     ; dl the mask, dh the points of the best that fits
	mov ax, [si]
	and ax, [_rmk]
	mov bx, [si + 2]
	and bx, [_rmk + 2]
	or ax, bx
	jz .none
	mov bp, _fitl
	xor bh, bh
	mov cl, [_fitn]
.t:	mov bl, [bp]
	mov al, [bp + 1]
	test [si + bx], al
	jz .no
	or dl, [bp + 2]
	mov al, [bp + 3]
	cmp al, dh
	jbe .no
	mov dh, al
.no:	add bp, 4
	dec cl
	jnz .t
	or dl, [_blkm]
.none:	pop cx
	pop bx
	mov [di + XM], dl
	mov al, [bx + swof]
	or al, 80h
	mov [di + SW], al
	mov ah, [bx + flof]
	and ah, 12
	or ah, 64
	cmp dl, 80h
	jne .fits
	mov ah, 128
.fits:	mov [di + FL], ah
	mov al, dh                      ; its points, on the premium
	cmp bl, 1
	jb .plain
	je .dl
	cmp bl, 2
	jne .plain
	add al, dh
.dl:	add al, dh
.plain:	shl al, 1
	shl al, 1
	shl al, 1
	mov [di + P8], al
	xor ah, ah
	shl cx, 1
	shl cx, 1
	shl cx, 1
	add cx, ax
	mov ax, cx
	cmp bl, 3
	jb .w1
	add ax, cx
	cmp bl, 4
	jb .w1
	add ax, cx
.w1:	pop bp
	pop si
	pop di
	pop dx
	pop bx
	mov [di + XL], al
	mov [di + XH], ah
	jmp .n

; dl is a letter << 3: the arc of the list es:si that has it, in dh, si after it. Not zero when there is none
%macro FIND 0
%%l:	es lodsb
	xor al, dl
	test al, 0F8h
	jz %%end
	test al, A_END
	jz %%l
%%end:	mov dh, al
%endmacro
; the letter of tile al << 3 into dl
%macro LET3 0
	mov dl, al
	shl dl, 1
	shl dl, 1
	shl dl, 1
%endmacro
; fits86(line, a, j, b): from the root over the tiles before square j; then every arc of that list, and the tiles after j from each
_fits86: push bp
	mov bp, sp
	push bx
	push cx
	push si
	push di
	push es
	cld
	xor ax, ax
	mov [setlo], ax
	mov [sethi], ax
	mov di, [bp + 6]
	mov ax, di
	add ax, [bp + 12]
	mov [endat], ax                 ; where the last tile is
	mov ax, di
	add ax, [bp + 10]
	mov [hole], ax
	add di, [bp + 8]
	mov si, 1
	xor bp, bp
	mov es, [_LS]
.pre:	cmp di, [hole]
	je .at
	mov al, [di]
	inc di
	LET3
	FIND
	test dh, 0F8h
	jnz .ret
	call kid
	jnz .pre
.ret:	mov ax, [setlo]
	mov dx, [sethi]
	pop es
	pop di
	pop si
	pop cx
	pop bx
	pop bp
	retf
.at:	xor bh, bh
	cmp di, [endat]
	jne .after
.acc:	es lodsb                        ; nothing after: the words that end here
	test al, A_ACC
	jz .a1
	mov bl, al
	and bl, 0F8h
	mov dx, [bx + _bit8]
	or [setlo], dx
	mov dx, [bx + _bit8 + 2]
	or [sethi], dx
.a1:	test al, A_END
	jz .acc
	jmp .ret
.after:	es lodsb
	push si
	push bp
	push es
	push ax
	mov dh, al
	call kid
	jz .no
	mov di, [hole]
.on:	inc di
	mov al, [di]
	LET3
	FIND
	test dh, 0F8h
	jnz .no
	cmp di, [endat]
	je .last
	call kid
	jnz .on
	jmp short .no
.last:	test dh, A_ACC
	jz .no
	pop ax
	push ax
	mov bl, al
	and bx, 0F8h
	mov dx, [bx + _bit8]
	or [setlo], dx
	mov dx, [bx + _bit8 + 2]
	or [sethi], dx
.no:	pop ax
	pop es
	pop bp
	pop si
	test al, A_END
	jz .after
	jmp .ret
	segment _DATA
crsat:	dw 0
bonat:	dw 0
swof:	db 0, 0, 0, 2, 3
flof:	db 0, 1, 3, 4, 8
hole:	dw 0
endat:	dw 0
	extern _pts8, _rmk
	global _endb
	align 2
_endb:	times 18 dw 0
