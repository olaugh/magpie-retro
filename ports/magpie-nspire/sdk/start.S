@ Start and end of a program under Ndless, and its system calls. Ndless enters the first instruction as int entry(int argc, char **argv), ARM state, svc mode, interrupts off.
	.syntax unified
	.arm
	.section .start, "ax"
	.global _start, exit
_start:
	push	{r4-r11, lr}
	ldr	r2, =saved_sp
	str	sp, [r2]
	bic	sp, sp, #7
	bl	main
exit:                                   @ exit(code) may be called at any depth
	ldr	r2, =saved_sp
	ldr	sp, [r2]
	pop	{r4-r11, pc}
	.ltorg

	.bss
	.p2align 2
saved_sp: .space 4

@ A system call is a swi with the call's number; arguments and result as in the AAPCS. The handler destroys lr (we are in svc mode ourselves).
@ The number does not fit a Thumb swi, hence ARM state.
	.macro SYS name, nr
	.section .text.\name, "ax"
	.global \name
	.type \name, %function
\name:	push	{r4, lr}
	swi	\nr
	pop	{r4, pc}
	.endm
	SYS os_fopen, 0
	SYS os_fread, 1
	SYS os_fwrite, 2
	SYS os_fclose, 3
	SYS os_malloc, 5
	SYS os_free, 6
	SYS os_unlink, 19
	SYS os_puts, 22
	SYS os_touch_read, 75
	SYS os_touch_write, 76
	SYS os_documents, 297
	SYS nl_rev, 0x200006
	SYS nl_hwsubtype, 0x200009
	SYS nl_lcd_blit, 0x20000D           @ gives the function that copies a picture of this type to the screen
	SYS nl_lcd_init, 0x20000F

	.section .text.wfi, "ax"
	.global cpu_wait
	.type cpu_wait, %function
cpu_wait: mov	r0, #0
	mcr	p15, 0, r0, c7, c0, 4       @ stop the clock until an interrupt is pending; masked ones count
	bx	lr
