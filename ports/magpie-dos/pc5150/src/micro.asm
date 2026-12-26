; small loops of known make, to set the emulators against Intel's tables, and the skipping of arcs of a DAWG and of the consoles' GADDAG
	cpu 8086
	extern _tmask, _LS
	group DGROUP _DATA
	segment _DATA public class=DATA
	segment GEN86_TEXT public class=CODE
	global _mnop, _mmul, _mread, _mstos, _mgad
_mnop:
%rep 1000
	nop
%endrep
	retf
_mmul:	push cx
	mov ax, 5555h
	mov cx, 5555h
%rep 100
	mul cx
%endrep
	pop cx
	retf
_mread:	push si
%rep 500
	mov ax, [si]
%endrep
	pop si
	retf
_mstos:	push di
	push es
	push cx
	mov es, [_LS]
	xor di, di
	mov cx, 4096
	rep stosw
	pop cx
	pop es
	pop di
	retf
; 4000 near arcs of the consoles' graph, two bytes each, none of which fits: child, then F E A lllll
_mgad:	push si
	push es
	push bx
	push cx
	push dx
	mov es, [_LS]
	xor si, si
	mov bx, _tmask
	mov ch, 7Fh
	mov cl, 0
.again:
%rep 8
	es lodsw
	mov al, ah
	xlatb
	and al, ch
	jnz .end
	or ah, ah                       ; a far child: two bytes more
	js .far
%endrep
	cmp si, 8000
	jb .again
.end:	pop dx
	pop cx
	pop bx
	pop es
	pop si
	retf
.far:	inc si
	inc si
	jmp .again
