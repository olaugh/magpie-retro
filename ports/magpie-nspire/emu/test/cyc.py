# the pipeline's costs: each line a snippet and the cycles it should take, 64 times over with the caches perfect. cyc.py > cyc.s
T = '''mov r0, r1; mov r2, r3 | 2 | nothing in the way
add r0, r0, r1, lsl #3; add r0, r0, r1 | 2 | shifts by a constant are free
add r0, r1, r2, lsl r3 | 2 | a shift by a register
ldr r0, [r4]; mov r1, r2 | 2 | a load whose value waits
ldr r0, [r4]; add r1, r0, r0 | 3 | load, use
ldr r0, [r4]; mov r1, r2; add r1, r0, r0 | 3 | load, other, use
ldrb r0, [r4]; add r1, r0, r0 | 4 | byte load, use
ldrb r0, [r4]; mov r1, r2; add r1, r0, r0 | 4 | byte load, other, use
ldrb r0, [r4]; mov r1, r2; mov r1, r2; add r1, r0, r0 | 4 | byte load, two others, use
ldrsh r0, [r4]; add r1, r0, r0 | 4 | halfword load, use
ldr r0, [r4, r5, lsl #2]; mov r1, r2 | 3 | load with a shifted offset
ldr r0, [r4, r5]; mov r1, r2 | 2 | load with a plain offset
str r0, [r4]; str r0, [r4] | 2 | stores
ldr r0, [r4]; str r0, [r4] | 3 | load, store of it
ldm r4, {r0-r3}; mov r6, r0 | 5 | four loaded, the first used
ldm r4, {r0-r3}; mov r6, r3 | 6 | four loaded, the last used
stm r4, {r0-r3} | 4 | four stored
ldm r4, {r0}; mov r1, r2 | 3 | one loaded
ldrd r0, [r4]; mov r6, r7 | 3 | a doubleword
strd r0, [r4] | 2 | a doubleword stored
mul r0, r1, r2; mov r3, r6 | 3 | multiply
mul r0, r1, r2; add r3, r0, r0 | 4 | multiply, use
mul r0, r1, r2; mla r3, r1, r2, r0; mov r6, r7 | 5 | multiply, then add it in a multiply
muls r0, r1, r2; mov r3, r6 | 5 | multiply with flags
umull r0, r1, r2, r3; mov r6, r7 | 4 | long multiply
umull r0, r1, r2, r3; mov r6, r1 | 5 | long multiply, use
smulbb r0, r1, r2; mov r6, r7 | 2 | 16 by 16
smulbb r0, r1, r2; mov r6, r0 | 3 | 16 by 16, use
smlabb r0, r1, r2, r0 | 1 | a chain of 16 by 16, added
smlalbb r0, r1, r2, r3; mov r6, r7 | 3 | 16 by 16 into 64
qadd r0, r1, r2; mov r6, r0 | 3 | saturating, use
clz r0, r1; mov r6, r0 | 2 | leading zeros
swp r0, r1, [r4]; mov r6, r7 | 3 | swap
mrs r0, cpsr; mov r6, r7 | 3 | read the flags
b 1f; 1: mov r0, r0 | 4 | a branch
cmp r0, r0; bne 1f; mov r0, r0; 1: | 3 | a branch not taken
cmp r0, r0; movne r1, r2 | 2 | a condition that fails
mov lr, pc; add lr, lr, #4; bx lr; mov r0, r0 | 6 | bx to the next
bl 1f; mov r0, r0; 1: mov r0, r0 | 4 | a call
ldr r0, [r4]; b 1f; 1: add r1, r0, r0 | 5 | load, branch, use: hidden by the branch
adr r0, 1f; str r0, [r4]; ldr pc, [r4]; 1: | 7 | ldr pc
adr r0, 1f; str r0, [r4]; ldm r4, {pc}; 1: | 8 | ldm pc
svc #7 | 3 | a hook, its own cost set to 0'''.split('\n')
print('        .syntax unified\n        .arm\n        .text\n        .globl cases, ncases\n        .type run,%function')
rows = []
for i, t in enumerate(T):
    code, want, name = [x.strip() for x in t.split('|')]; rows.append((want, code + '  (' + name + ')'))
    body = '\n'.join('        ' + x.strip() for x in code.split(';'))
    print('t%d:   push {r4-r11, lr}\n        ldr r4, =room\n        mov r5, #0\n        svc #7\n        mov r11, r0\n        .rept 64\n%s\n        .endr\n        svc #7\n        sub r0, r0, r11\n        sub r0, r0, #4\n        pop {r4-r11, pc}\n        .ltorg' % (i, body))
print('        .section .rodata\n        .balign 4\nncases: .word %d\ncases:' % len(rows))
for i, (w, n) in enumerate(rows): print('        .word t%d, %s, n%d' % (i, w, i))
for i, (w, n) in enumerate(rows): print('n%d:    .asciz "%s"' % (i, n))
print('        .bss\n        .balign 32\nroom:   .space 64')
