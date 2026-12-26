# The first code of the program, and the one that every exception and interrupt goes through once the BIOS has started us: from then on nothing of the BIOS is used, and its 64 KB of memory are ours
	.set noreorder
	.set noat
	.section .boot, "ax"
	.globl _start
_start:	mtc0	$zero, $12			# no interrupts
	lui	$t0, 0x1F80
	sw	$zero, 0x1074($t0)
	lui	$sp, 0x8020
	addiu	$sp, $sp, -32
	lui	$t0, %hi(__bss_start)
	addiu	$t0, $t0, %lo(__bss_start)
	lui	$t1, %hi(__bss_end)
	addiu	$t1, $t1, %lo(__bss_end)
1:	sw	$zero, 0($t0)
	addiu	$t0, $t0, 4
	bne	$t0, $t1, 1b
	nop
	jal	boot
	nop
2:	b	2b
	nop

	.text
	.globl vector, vector_end
vector:	lui	$k0, %hi(trap)
	addiu	$k0, $k0, %lo(trap)
	jr	$k0
	nop
vector_end:

	.globl trap
trap:	lui	$k0, %hi(regs_)
	addiu	$k0, $k0, %lo(regs_)
	sw	$1, 4($k0)
	sw	$2, 8($k0)
	sw	$3, 12($k0)
	sw	$4, 16($k0)
	sw	$5, 20($k0)
	sw	$6, 24($k0)
	sw	$7, 28($k0)
	sw	$8, 32($k0)
	sw	$9, 36($k0)
	sw	$10, 40($k0)
	sw	$11, 44($k0)
	sw	$12, 48($k0)
	sw	$13, 52($k0)
	sw	$14, 56($k0)
	sw	$15, 60($k0)
	sw	$24, 96($k0)
	sw	$25, 100($k0)
	sw	$29, 116($k0)
	sw	$31, 124($k0)
	mflo	$t0
	mfhi	$t1
	sw	$t0, 0($k0)
	sw	$t1, 128($k0)
	mfc0	$a0, $13
	mfc0	$a1, $14
	andi	$t0, $a0, 0x7C
	bnez	$t0, bad
	sw	$a1, 132($k0)
	lui	$sp, %hi(istack_top)
	jal	interrupt
	addiu	$sp, $sp, %lo(istack_top)
	lui	$k0, %hi(regs_)
	addiu	$k0, $k0, %lo(regs_)
	lw	$t0, 0($k0)
	lw	$t1, 128($k0)
	nop
	mtlo	$t0
	mthi	$t1
	lw	$1, 4($k0)
	lw	$2, 8($k0)
	lw	$3, 12($k0)
	lw	$4, 16($k0)
	lw	$5, 20($k0)
	lw	$6, 24($k0)
	lw	$7, 28($k0)
	lw	$8, 32($k0)
	lw	$9, 36($k0)
	lw	$10, 40($k0)
	lw	$11, 44($k0)
	lw	$12, 48($k0)
	lw	$13, 52($k0)
	lw	$14, 56($k0)
	lw	$15, 60($k0)
	lw	$24, 96($k0)
	lw	$25, 100($k0)
	lw	$29, 116($k0)
	lw	$31, 124($k0)
	lw	$k1, 132($k0)
	nop
	jr	$k1
	.word	0x42000010		# rfe
bad:	mfc0	$a2, $8
	lw	$a3, 124($k0)
	lui	$sp, %hi(istack_top)
	jal	crashed
	addiu	$sp, $sp, %lo(istack_top)
3:	b	3b
	nop

# on_stack(f, a, b, top): f(a, b) with its stack below top: the search has its own in the fast memory
	.globl on_stack
on_stack:
	addiu	$a3, $a3, -32
	sw	$sp, 16($a3)
	sw	$ra, 20($a3)
	move	$t9, $a0
	move	$a0, $a1
	move	$a1, $a2
	jalr	$t9
	move	$sp, $a3
	lw	$ra, 20($sp)
	lw	$sp, 16($sp)
	nop
	jr	$ra
	nop

# flush_code(): the instruction cache forgets everything. From psx-spx, as ps1-bare-metal (MIT) does it: from uncached memory, with the cache isolated in its tag test mode
	.globl flush_code
flush_code:
	lui	$v0, %hi(flush_)
	addiu	$v0, $v0, %lo(flush_)
	lui	$v1, 0x2000
	or	$v0, $v0, $v1
	jr	$v0
	lui	$a0, 0xFFFE
flush_:	mfc0	$a1, $12
	mtc0	$zero, $12
	lw	$a2, 0x130($a0)
	lui	$v0, 1
	ori	$v1, $a2, 0x804
	sw	$v1, 0x130($a0)
	mtc0	$v0, $12
	li	$v0, 4080
4:	sw	$zero, 0($v0)
	bgtz	$v0, 4b
	addiu	$v0, $v0, -16
	mtc0	$zero, $12
	nop
	sw	$a2, 0x130($a0)
	jr	$ra
	mtc0	$a1, $12

	.section .bss
	.balign 16
	.globl regs_
regs_:	.space 144
	.space 3072
	.globl istack_top
istack_top:
	.space 32
