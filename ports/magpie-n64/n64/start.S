# The first code after the open start program (libdragon's IPL3), and the one that every exception and interrupt goes through. n32: registers of 64 bits, pointers of 32
	.set noreorder
	.set noat
	.section .boot, "ax"
	.globl _start
_start:
	li	$t0, 0x34000000			# coprocessor 1 on with its 32 registers, no interrupts yet
	mtc0	$t0, $12
	mtc0	$zero, $13
	li	$t0, 0x01000000			# denormals are 0, no exceptions of the FPU
	ctc1	$t0, $31
	lui	$t0, 0xA400			# what the start program found
	lw	$s0, 0($t0)
	lw	$s1, 4($t0)
	lbu	$s2, 9($t0)
	lui	$gp, %hi(_gp)
	addiu	$gp, $gp, %lo(_gp)
	move	$sp, $s0			# its size of the memory, less what the emulators and we keep at the end
	lui	$t0, 0x8000
	or	$sp, $sp, $t0
	addiu	$sp, $sp, -64
	lui	$t0, %hi(__bss_start)
	addiu	$t0, $t0, %lo(__bss_start)
	lui	$t1, %hi(__bss_end)
	addiu	$t1, $t1, %lo(__bss_end)
1:	sd	$zero, 0($t0)
	addiu	$t0, $t0, 8
	sltu	$t2, $t0, $t1
	bnez	$t2, 1b
	nop
	move	$a0, $s0
	move	$a1, $s1
	jal	boot
	move	$a2, $s2
2:	b	2b
	nop

	.text
	.globl vector, vector_end
vector:	lui	$k0, %hi(trap)
	addiu	$k0, $k0, %lo(trap)
	jr	$k0
	nop
vector_end:

#define F(r, n) sd $r, (n * 8)($k0)
#define G(r, n) ld $r, (n * 8)($k0)
	.globl trap
trap:	lui	$k0, %hi(regs_)
	addiu	$k0, $k0, %lo(regs_)
	sd	$1, 8($k0)
	sd	$2, 16($k0)
	sd	$3, 24($k0)
	sd	$4, 32($k0)
	sd	$5, 40($k0)
	sd	$6, 48($k0)
	sd	$7, 56($k0)
	sd	$8, 64($k0)
	sd	$9, 72($k0)
	sd	$10, 80($k0)
	sd	$11, 88($k0)
	sd	$12, 96($k0)
	sd	$13, 104($k0)
	sd	$14, 112($k0)
	sd	$15, 120($k0)
	sd	$24, 192($k0)
	sd	$25, 200($k0)
	sd	$28, 224($k0)
	sd	$29, 232($k0)
	sd	$31, 248($k0)
	mflo	$t0
	mfhi	$t1
	sd	$t0, 0($k0)
	sd	$t1, 256($k0)
	mfc0	$a0, $13
	andi	$t0, $a0, 0x7C
	bnez	$t0, bad
	mfc0	$a1, $14
	lui	$sp, %hi(istack_top)
	addiu	$sp, $sp, %lo(istack_top)
	lui	$gp, %hi(_gp)
	jal	interrupt
	addiu	$gp, $gp, %lo(_gp)
	lui	$k0, %hi(regs_)
	addiu	$k0, $k0, %lo(regs_)
	ld	$t0, 0($k0)
	ld	$t1, 256($k0)
	mtlo	$t0
	mthi	$t1
	ld	$1, 8($k0)
	ld	$2, 16($k0)
	ld	$3, 24($k0)
	ld	$4, 32($k0)
	ld	$5, 40($k0)
	ld	$6, 48($k0)
	ld	$7, 56($k0)
	ld	$8, 64($k0)
	ld	$9, 72($k0)
	ld	$10, 80($k0)
	ld	$11, 88($k0)
	ld	$12, 96($k0)
	ld	$13, 104($k0)
	ld	$14, 112($k0)
	ld	$15, 120($k0)
	ld	$24, 192($k0)
	ld	$25, 200($k0)
	ld	$28, 224($k0)
	ld	$29, 232($k0)
	ld	$31, 248($k0)
	eret
	nop
	.globl on_stack
on_stack:				# on_stack(f, top): f() with its stack below top
	addiu	$a1, $a1, -32
	sd	$sp, 0($a1)
	sd	$ra, 8($a1)
	move	$sp, $a1
	jalr	$a0
	nop
	ld	$ra, 8($sp)
	ld	$sp, 0($sp)
	jr	$ra
	nop
bad:	mfc0	$a2, $8
	ld	$a3, 248($k0)
	lui	$sp, %hi(istack_top)
	jal	crashed
	addiu	$sp, $sp, %lo(istack_top)
3:	b	3b
	nop

	.section .bss
	.balign 16
regs_:	.space 272
	.space 8192
	.globl istack_top
istack_top:
	.space 64
