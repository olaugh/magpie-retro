@ What the compiler calls and libgcc and newlib would have given: division (the ARM926 has none) and the memory functions
	.syntax unified
	.arm
	.macro FN name
	.global \name
	.type \name, %function
\name:
	.endm

	.section .text.div, "ax"
	FN __aeabi_idiv
	FN __aeabi_idivmod                  @ r0 / r1: quotient r0, rest r1
	push	{r4, lr}
	eor	r4, r0, r1
	mov	r12, r0
	cmp	r0, #0
	rsbmi	r0, r0, #0
	cmp	r1, #0
	rsbmi	r1, r1, #0
	bl	__aeabi_uidivmod
	cmp	r4, #0
	rsbmi	r0, r0, #0
	cmp	r12, #0
	rsbmi	r1, r1, #0
	pop	{r4, pc}
	FN __aeabi_uidiv
	FN __aeabi_uidivmod                 @ keeps r12. By 0: 0, rest the dividend
	clz	r2, r0
	clz	r3, r1
	subs	r3, r3, r2
	mov	r2, #0
	blt	2f
	cmp	r1, #0
	beq	2f
1:	cmp	r0, r1, lsl r3
	subcs	r0, r0, r1, lsl r3
	adc	r2, r2, r2
	subs	r3, r3, #1
	bpl	1b
2:	mov	r1, r0
	mov	r0, r2
	bx	lr

	.section .text.mem, "ax"
	FN __aeabi_memmove
	FN __aeabi_memmove4
	FN __aeabi_memmove8
	FN memmove
	subs	r3, r0, r1                  @ up is right unless src < dst < src + n
	cmpne	r3, r2
	bhs	memcpy
	push	{r0, lr}
	add	r0, r0, r2
	add	r1, r1, r2
1:	subs	r2, r2, #1
	ldrbhs	r3, [r1, #-1]!
	strbhs	r3, [r0, #-1]!
	bhi	1b
	pop	{r0, pc}
	FN __aeabi_memcpy
	FN __aeabi_memcpy4
	FN __aeabi_memcpy8
	FN memcpy
	push	{r0, r4-r9, lr}
	orr	r3, r0, r1
	tst	r3, #3
	bne	3f
1:	subs	r2, r2, #32
	ldmhs	r1!, {r3-r9, r12}
	pld	[r1, #32]
	stmhs	r0!, {r3-r9, r12}
	bhs	1b
	add	r2, r2, #32
2:	subs	r2, r2, #4
	ldrhs	r3, [r1], #4
	strhs	r3, [r0], #4
	bhs	2b
	add	r2, r2, #4
3:	subs	r2, r2, #1
	ldrbhs	r3, [r1], #1
	strbhs	r3, [r0], #1
	bhs	3b
	pop	{r0, r4-r9, pc}
	FN __aeabi_memclr
	FN __aeabi_memclr4
	FN __aeabi_memclr8
	mov	r2, #0
	FN __aeabi_memset                   @ (dst, n, c): not the order of memset
	FN __aeabi_memset4
	FN __aeabi_memset8
	mov	r3, r1
	mov	r1, r2
	mov	r2, r3
	FN memset
	push	{r0, r4-r9, lr}
	and	r1, r1, #255
	orr	r1, r1, r1, lsl #8
	orr	r1, r1, r1, lsl #16
1:	tst	r0, #3
	beq	2f
	subs	r2, r2, #1
	strbhs	r1, [r0], #1
	bhs	1b
	pop	{r0, r4-r9, pc}
2:	mov	r3, r1
	mov	r4, r1
	mov	r5, r1
	mov	r6, r1
	mov	r7, r1
	mov	r8, r1
	mov	r9, r1
3:	subs	r2, r2, #32
	stmhs	r0!, {r1, r3-r9}
	bhs	3b
	add	r2, r2, #32
4:	subs	r2, r2, #4
	strhs	r1, [r0], #4
	bhs	4b
	add	r2, r2, #4
5:	subs	r2, r2, #1
	strbhs	r1, [r0], #1
	bhs	5b
	pop	{r0, r4-r9, pc}
