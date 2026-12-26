; KEYS.COM, a test's tool: stays resident and types the keys of a script into the BIOS's keyboard buffer, one every 5 ticks when the last one has been taken, so that the MAGPIE.EXE that is
; given out can be driven without a person. nasm -f bin -DSCRIPT='"file"'. The script: words, a BIOS key code each; FFFE n waits n ticks; FFFD waits until the screen's message is still: not needed; FFFF the end
cpu 8086
org 100h
 jmp install
old dd 0
at_ dw script
wait_ dw 40
tick: pushf
 call far [cs:old]
 push ax
 push bx
 push si
 push ds
 dec word [cs:wait_]
 jnz .out
 mov word [cs:wait_], 5
 mov ax, 40h
 mov ds, ax
 mov bx, [1Ch]
 cmp bx, [1Ah]
 jne .out
 mov si, [cs:at_]
 mov ax, [cs:si]
 cmp ax, 0FFFFh
 je .out
 add si, 2
 cmp ax, 0FFFEh
 jne .key
 mov ax, [cs:si]
 mov [cs:wait_], ax
 add si, 2
 mov [cs:at_], si
 jmp .out
.key: mov [cs:at_], si
 and byte [17h], 0F0h
 cmp al, 26
 ja .plain
 cmp al, 0
 je .plain
 cmp al, 13
 je .plain
 cmp al, 27
 je .plain
 or byte [17h], 4               ; a control letter
.plain: mov [bx], ax
 add bx, 2
 cmp bx, 3Eh
 jb .in
 mov bx, 1Eh
.in: mov [1Ch], bx
.out: pop ds
 pop si
 pop bx
 pop ax
 iret
script: incbin SCRIPT
theend:
install: mov ax, 351Ch
 int 21h
 mov [old], bx
 mov [old+2], es
 mov dx, tick
 mov ax, 251Ch
 int 21h
 mov dx, theend + 15
 mov cl, 4
 shr dx, cl
 mov ax, 3100h
 int 21h
