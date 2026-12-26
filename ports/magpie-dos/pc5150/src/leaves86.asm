; The leaves of a full rack for leaves86.h, which has the same in C. nasm -f obj, 8086 only, DS = SS = DGROUP
;   leavesum()                  the table read for every set of up to four tiles, and the sums of the values by size, by the tile and by the two tiles they hold (lprog says where)
;   leave56(w5, w6, k5, k6)     from those sums the leaves of five and six tiles
;   pool86()                    the shift by what is in the bag (poolw), and the best of each size
	cpu 8086
	extern _lprog, _lseg, _lval, _tot, _q1, _q2, _lcnt, _trw, _loffw, _rtile, _poolat, _poolwt, _pooln, _bestleave
	group DGROUP _DATA
	segment _DATA public class=DATA
	global _poolacc
	align 2
_poolacc: times 28 dw 0                 ; the leaves added up, by the weight of the tile added
fv:	times 128 dw 0
rows:	times 5 dw 0                    ; for each tile of the set and beyond the last: where its row of trw starts, and the number of the leave without
tile:	db 0, 0, 0, 0, 27
	align 2
mset:	dw 0
size:	dw 0
wat:	dw 0
to5:	dw 0
	segment GEN86_TEXT public class=CODE
	global _leavesum, _leave56, _pool86
_leavesum: push bp
	push bx
	push cx
	push si
	push di
	push es
	cld
	mov es, [_lseg]
	mov si, _lprog
	lodsw
.set:	mov bx, ax
	mov dx, [bx]
	lodsw
	mov bx, ax
	add dx, [bx]
	lodsw
	mov bx, ax
	mov [bx], dx
	lodsw
	add ax, dx
	mov bx, ax
	mov al, [es:bx]
	cbw
	shl ax, 1
	shl ax, 1
	mov dx, ax
	lodsw
	mov bx, ax
	mov [bx], dx
	lodsw
	mov cx, ax
.sum:	lodsw
	mov bx, ax
	add [bx], dx
	loop .sum
	lodsw
	or ax, ax
	jnz .set
	pop es
	pop di
	pop si
	pop cx
	pop bx
	pop bp
	retf

; for tiles i <= j left out: v[n] = tot[n] - q1[n][i] (- q1[n][j] + q2[n][i][j]), n 1 to 4; the value is the sum of w[n] * v[n], over 256, and k
_leave56: push bp
	mov bp, sp
	push bx
	push cx
	push si
	push di
	push es
	xor cx, cx                      ; cl i, ch j
.ij:	mov si, _q1 + 14                ; q1[n][i]
	mov al, cl
	cbw
	shl ax, 1
	add si, ax
	mov di, _q1 + 14
	mov al, ch
	cbw
	shl ax, 1
	add di, ax
	mov bx, _q2 + 98                ; q2[n][i][j]
	add bx, ax
	mov al, cl
	mov ah, 14
	mul ah
	add bx, ax
	push cx
	mov ax, [bp + 6]
	cmp cl, ch
	jne .five
	mov ax, [bp + 8]
.five:	mov [wat], ax                    ; weights, from n = 1
	xor ax, ax
	push ax                         ; the sum
	push ax
	push bp
	mov bp, sp
%assign n 1
%rep 4
	mov ax, [_tot + n*2]
	sub ax, [si + (n-1)*14]
	cmp cl, ch
	je .same%[n]
	sub ax, [di + (n-1)*14]
	add ax, [bx + (n-1)*98]
.same%[n]:	push bx
	mov bx, [wat]
	imul word [bx + (n-1)*2]
	pop bx
	add [bp + 2], ax
	adc [bp + 4], dx
%assign n n+1
%endrep
	pop bp
	pop ax
	pop dx
	mov al, ah
	mov ah, dl
	pop cx
	mov dx, [bp + 10]
	cmp cl, ch
	jne .k
	mov dx, [bp + 12]
.k:	add dx, ax
	mov bl, 1                       ; the set 1 << i | 1 << j
	shl bl, cl
	push cx
	mov cl, ch
	mov bh, 1
	shl bh, cl
	pop cx
	or bl, bh
	xor bh, bh
	shl bx, 1
	mov [bx + _lval], dx
	inc ch
	cmp ch, 7
	jb .on
	inc cl
	mov ch, cl
	cmp cl, 7
	je .done
.on:	jmp .ij
.done:	pop es
	pop di
	pop si
	pop cx
	pop bx
	pop bp
	retf

; f of a set S of up to three tiles: the sum, over every tile t, of poolw[t] * the leave S + t, over 256 (the table has half points, lval eighths: 1024 / 4). The leaves of tiles
; with the same weight are added up first. S + t in order: t goes before the tiles of S above it, so the number is taken from trw's row of t's place
_pool86: push bp
	push bx
	push cx
	push si
	push di
	push es
	cld
	mov word [mset], 0
.set:	mov bx, [mset]
	mov al, [bx + _lcnt]
	xor ah, ah
	mov [size], ax
	cmp al, 3
	jbe .small
	jmp .next
	; the tiles of S into tile[], lowest first; a set that has the second of two like tiles but not the first is the same as with the first
.small:	mov dl, bl
	xor si, si
	xor di, di
	mov cl, 255
.bits:	or dl, dl
	jz .got
	shr dl, 1
	mov al, [si + _rtile]
	jnc .skip
	cmp al, cl
	je .twin
	mov [di + tile], al
	inc di
	mov cl, 255
	inc si
	jmp .bits
.skip:	mov cl, al
	inc si
	jmp .bits
.twin:	mov cx, si                      ; less tile si, with si - 1
	mov ax, 1
	shl ax, cl
	xor bx, ax
	shr ax, 1
	or bx, ax
	shl bx, 1
	mov ax, [bx + fv]
	jmp .has
.got:	mov byte [di + tile], 27
	; the number of S with every tile one place on; as t passes a tile of S it falls back into its own
	mov bx, [size]
	shl bx, 1
	mov dx, [bx + _loffw + 2]
	mov bx, _trw + 54               ; the row of the second place
	xor di, di
	mov cx, [size]
	jcxz .n0
.num:	mov al, [di + tile]
	xor ah, ah
	mov si, ax
	shl si, 1
	add dx, [bx + si]
	add bx, 54
	inc di
	loop .num
.n0:	mov es, [_lseg]
	mov bp, dx
	xor cx, cx                      ; cl t, ch at
	mov si, _trw
	mov di, _poolat
.seg:	mov bl, ch
	xor bh, bh
	mov al, [bx + tile]             ; tiles from t to this one, itself too
	cmp al, 27
	je .n27
	inc al
.n27:	sub al, cl
	jz .none
	add cl, al
	mov bl, al
	shl bx, 1
	jmp [cs:bx + .run - 2]
%assign i 27
%rep 27
.r%[i]:	lodsw
	mov bx, bp
	add bx, ax
	mov al, [es:bx]
	cbw
	mov bx, [di]
	inc di
	inc di
	add [bx], ax
%assign i i-1
%endrep
.none:	cmp ch, [size]
	je .summed
	; past the tile at ch: it goes back to its own place, and t to the next row
	mov bl, ch
	xor bh, bh
	mov bl, [bx + tile]
	shl bx, 1
	push ax
	mov al, 54
	mul ch
	add bx, ax
	pop ax
	sub bp, [bx + _trw + 54]
	add bp, [bx + _trw]
	inc ch
	add si, 54
	jmp .seg
.summed: mov si, _poolwt
	mov di, _poolacc
	mov cx, [_pooln]
	xor bx, bx
	xor bp, bp
	jcxz .m0
.mul:	lodsw
	imul word [di]
	mov word [di], 0
	inc di
	inc di
	add bx, ax
	adc bp, dx
	loop .mul
.m0:	mov al, bh
	mov dx, bp
	mov ah, dl
.has:	mov bx, [mset]
	mov si, bx
	xor si, 127
	shl bx, 1
	shl si, 1
	mov [bx + fv], ax
	mov cx, 7
	sub cx, [size]
	mov dx, [si + _lval]
.times:	add dx, ax
	loop .times
	mov [si + _lval], dx
.next:	inc word [mset]
	cmp word [mset], 128
	je .big
	jmp .set
	; sets of four, then of five: from the mean of their parts'
.big:	mov byte [size], 4
.pass:	mov si, 1
.m:	mov al, [si + _lcnt]
	cmp al, [size]
	jne .mn
	xor cx, cx                      ; the sum
	mov dx, 1
.p:	test si, dx
	jz .pn
	mov bx, si
	xor bx, dx
	shl bx, 1
	add cx, [bx + fv]
.pn:	shl dl, 1
	jns .p
	mov bx, si
	xor bx, 127
	shl bx, 1
	mov ax, cx
	cmp byte [size], 5
	je .five
	sar ax, 1
	sar ax, 1
	mov di, si
	shl di, 1
	mov [di + fv], ax
	mov cx, ax
	shl ax, 1
	add ax, cx
	add [bx + _lval], ax
	jmp short .mn
.five:	shl ax, 1                       ; 13 / 32
	add ax, cx
	shl ax, 1
	shl ax, 1
	add ax, cx
	mov cl, 5
	sar ax, cl
	add [bx + _lval], ax
.mn:	inc si
	cmp si, 127
	jb .m
	inc byte [size]
	cmp byte [size], 6
	jb .pass
	pop es
	pop di
	pop si
	pop cx
	pop bx
	pop bp
	retf
.run:
%assign i 1
%rep 27
	dw .r%[i]
%assign i i+1
%endrep
