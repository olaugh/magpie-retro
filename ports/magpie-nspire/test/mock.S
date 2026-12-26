@ A stand-in for the calculator and Ndless on qemu's versatilepb (also an ARM926EJ-S): start, exceptions, the swi handler. See mock.c
	.syntax unified
	.arm
	.section .start, "ax"
	.global _start
_start:	ldr	sp, =0x00F00000
	msr	cpsr_c, #0xD1           @ FIQ
	ldr	sp, =0x00E00000
	msr	cpsr_c, #0xD7           @ abort
	ldr	sp, =0x00D00000
	msr	cpsr_c, #0xDB           @ undefined
	ldr	sp, =0x00D00000
	msr	cpsr_c, #0xD3           @ svc, the mode programs run in
	ldr	sp, =0x00F00000
	b	host_main
	.ltorg
	.text
	.global vectors, vectors_end, sys_table, ext_table, semi, run, mmu_on
vectors: ldr	pc, [pc, #24]
	ldr	pc, [pc, #24]
	ldr	pc, [pc, #24]
	ldr	pc, [pc, #24]
	ldr	pc, [pc, #24]
	nop
	ldr	pc, [pc, #24]
	ldr	pc, [pc, #24]
	.word	_start, undef, swi_in, prefetch, data, 0, irq, fiq
vectors_end:
undef:	mov	r0, #1
	sub	r1, lr, #4
	b	crash
prefetch: mov	r0, #2
	sub	r1, lr, #4
	b	crash
data:	mov	r0, #3
	sub	r1, lr, #8
	b	crash
irq:	mov	r0, #4
	sub	r1, lr, #4
	b	crash
fiq:	sub	lr, lr, #4
	push	{r0-r3, r12, lr}
	bl	script_tick
	ldm	sp!, {r0-r3, r12, pc}^

@ As ndless/src/resources/ints.c: lr is lost, the call itself runs in the caller's mode with its interrupt mask, in ARM state.
@ On the way back r1 to r4 and r12 are filled with rubbish, more than Ndless promises to spoil.
swi_in:	push	{r4, r5}
	ldr	r4, [lr, #-4]
	bic	r4, r4, #0xFF000000
	bic	r5, r4, #0x200000
	tst	r4, #0x200000
	ldrne	r12, =ext_table
	ldreq	r12, =sys_table
	ldr	r12, [r12, r5, lsl #2]
	cmp	r12, #0
	moveq	r0, #5
	moveq	r1, r4
	beq	crash
	pop	{r4, r5}
	push	{lr}
	mrs	lr, spsr
	msr	cpsr_c, lr
	sub	sp, sp, #4              @ 8-byte alignment
	blx	r12
	add	sp, sp, #4
	ldr	r1, =0xBAD00001
	add	r2, r1, #1
	add	r3, r1, #2
	add	r4, r1, #3
	add	r12, r1, #11
	pop	{pc}
	.ltorg
semi:	svc	0x123456
	bx	lr
@ run(entry, argc, argv, out): calls the program with known r4 to r11, and says in out what became of them and of sp
run:	push	{r3-r11, lr}
	mov	r12, r0
	mov	r0, r1
	mov	r1, r2
	ldr	r4, =0x11110004
	add	r5, r4, #1
	add	r6, r4, #2
	add	r7, r4, #3
	add	r8, r4, #4
	add	r9, r4, #5
	add	r10, r4, #6
	add	r11, r4, #7
	ldr	r2, =run_sp
	str	sp, [r2]
	blx	r12
	ldr	r2, =run_sp
	ldr	r2, [r2]
	ldr	r3, [r2]                @ out, from the stack as it was
	stm	r3, {r4-r11, sp}
	str	r2, [r3, #36]
	mov	sp, r2
	pop	{r3-r11, pc}
mmu_on:	mcr	p15, 0, r0, c2, c0, 0
	mvn	r1, #0
	mcr	p15, 0, r1, c3, c0, 0
	mov	r1, #0
	mcr	p15, 0, r1, c8, c7, 0
	mrc	p15, 0, r1, c1, c0, 0
	orr	r1, r1, #7              @ MMU, alignment faults, data cache
	orr	r1, r1, #0x1000
	mcr	p15, 0, r1, c1, c0, 0
	nop
	nop
	bx	lr
	.ltorg
	.bss
run_sp:	.space 4
