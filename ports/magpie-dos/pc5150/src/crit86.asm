; DOS's questions that nobody could answer on a graphics screen: a disk error fails the call (from DOS 3; before that it can only be ignored) and is remembered in crithit, so that what
; was read is not trusted; Ctrl-C does nothing. And the sum over a table as it is read: 21 clocks a word
cpu 8086
segment CRIT86_TEXT public align=1 class=CODE
global crit86_, brk86_, _critans, _crithit, sum86_, _bios86, restart86_
_critans: db 3
_crithit: db 0
crit86_: mov byte [cs:_crithit], 1
 mov al, [cs:_critans]
 iret
brk86_: iret
; void bios86(u8 n, u16 *r), cdecl: interrupt n with ax, bx, cx, dx from r, and they and the flags back to it. The BIOS may change bp, si and di
_bios86: push bp
 mov bp, sp
 push si
 push di
 push ds
 push es
 mov al, [bp+6]
 mov [cs:.int+1], al
 mov si, [bp+8]
 mov ax, [si]
 mov bx, [si+2]
 mov cx, [si+4]
 mov dx, [si+6]
 push bp
 jmp short .int                 ; so that the number just written is fetched
.int: int 0
 pop bp
 mov ds, [bp-6]
 mov si, [bp+8]
 mov [si], ax
 mov [si+2], bx
 mov [si+4], cx
 mov [si+6], dx
 pushf
 pop word [si+8]
 cld
 pop es
 pop ds
 pop di
 pop si
 pop bp
 retf
; the computer starts again. In C a call of a constant far address becomes a near call through a wild pointer (Open Watcom)
restart86_: jmp 0FFFFh:0
; u16 sum86(u8 __far *p, u16 words of 16 bytes, u16 sum): dx:ax, bx, cx; the sum with the carry put back, so that every bit counts
sum86_: push ds
 push si
 mov ds, dx
 mov si, ax
 cld
 xchg bx, cx                    ; bx the sum, cx the count
 clc
.next: jcxz .done
%rep 8
 lodsw
 adc bx, ax
%endrep
 dec cx                         ; leaves the carry alone
 jmp .next
.done: adc bx, 0
 mov ax, bx
 pop si
 pop ds
 retf
