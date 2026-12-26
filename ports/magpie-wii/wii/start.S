/* The start: memory translation, caches, stack, the interrupts' entries. The order of the steps follows libogc2's system_asm.S and cache_asm.S (Michael Wiedenbauer, Dave Murphy, Extrems; zlib licence) */
/* The program may have been started by the Homebrew Channel or by Dolphin: nothing is taken for granted but that it lies where link.ld says */
	.set HID0, 1008
	.set HID2, 920
	.set L2CR, 1017
	.section .init,"ax"
	.globl _start
_start:	mfmsr 3
	rlwinm 3,3,0,17,15		/* no interrupts */
	mtmsr 3
	lis 3,real@h
	ori 3,3,real@l
	clrlwi 3,3,2
	mtsrr0 3
	li 3,0x2000			/* floating point on, translation off */
	mtsrr1 3
	rfi
real:	lis 3,0x0091			/* caches off and forgotten, branch history on */
	ori 3,3,0x0c64
	mtspr HID0,3
	isync
	lis 3,0x8200			/* HID4: the second four of the block translations may be used, for the second memory. By this instruction Dolphin also knows a program for the Wii */
	mtspr 1011,3
	isync
	li 0,0
	mtspr 528,0; mtspr 530,0; mtspr 532,0; mtspr 534,0; mtspr 536,0; mtspr 538,0; mtspr 540,0; mtspr 542,0
	mtspr 560,0; mtspr 562,0; mtspr 564,0; mtspr 566,0; mtspr 568,0; mtspr 570,0; mtspr 572,0; mtspr 574,0
	isync
	lis 0,0x8000
	mtsr 0,0; mtsr 1,0; mtsr 2,0; mtsr 3,0; mtsr 4,0; mtsr 5,0; mtsr 6,0; mtsr 7,0; mtsr 8,0; mtsr 9,0; mtsr 10,0; mtsr 11,0; mtsr 12,0; mtsr 13,0; mtsr 14,0; mtsr 15,0
	isync
	lis 3,0x8000			/* 80000000: memory with the caches; C0000000: without, and the chips */
	addi 3,3,0x1fff
	li 4,2
	mtspr 529,4; mtspr 528,3; mtspr 537,4; mtspr 536,3
	isync
	addis 6,4,0x1000		/* 90000000: the second memory, 64 MB, with the caches; D0000000: without */
	addis 5,3,0x1000
	mtspr 561,6; mtspr 560,5; mtspr 569,6; mtspr 568,5
	isync
	addis 3,3,0x4000
	addi 4,4,0x28
	mtspr 539,4; mtspr 538,3
	isync
	addis 6,4,0x1000
	addis 5,3,0x1000
	mtspr 571,6; mtspr 570,5
	isync
	lis 3,virt@h
	ori 3,3,virt@l
	mtsrr0 3
	li 3,0x2030
	mtsrr1 3
	rfi
virt:	mfspr 3,HID0			/* the first caches */
	ori 3,3,0xC000
	mtspr HID0,3
	isync
	sync
	mfspr 3,L2CR			/* the second: off, forgotten, on */
	clrlwi 3,3,1
	mtspr L2CR,3
	sync
	oris 3,3,0x0020
	mtspr L2CR,3
1:	mfspr 3,L2CR
	clrlwi. 0,3,31
	bne 1b
	rlwinm 3,3,0,11,9
	mtspr L2CR,3
2:	mfspr 3,L2CR
	clrlwi. 0,3,31
	bne 2b
	oris 3,3,0x8000
	rlwinm 3,3,0,11,9
	mtspr L2CR,3
	mfspr 3,HID0			/* no guesses at the bus beyond the memory */
	ori 3,3,0x0200
	mtspr HID0,3
	isync
	lis 3,0xA000			/* paired singles on, the write pipe is turned on by gx.c */
	mtspr HID2,3
	isync
	li 3,0
	mtspr 912,3; mtspr 913,3; mtspr 914,3; mtspr 915,3; mtspr 916,3; mtspr 917,3; mtspr 918,3; mtspr 919,3
	mtfsb1 29
	lis 1,_stack@h
	ori 1,1,_stack@l
	li 0,0
	stwu 0,-16(1)
	lis 3,_bss@h
	ori 3,3,_bss@l
	lis 4,_ebss@h
	ori 4,4,_ebss@l
3:	cmplw 3,4
	bge 4f
	stw 0,0(3)
	addi 3,3,4
	b 3b
4:	bl boot_
5:	b 5b

	.text
	.globl vector_irq, vector_irq_end, vector_bad, vector_bad_end
/* copied to 80000500 */
vector_irq:				/* the chip turns the translation off: back on, and to the handler */
	mtsprg 0,3
	mfsrr0 3
	mtsprg 1,3
	mfsrr1 3
	mtsprg 2,3
	lis 3,irq_entry@h
	ori 3,3,irq_entry@l
	mtsrr0 3
	li 3,0x2030
	mtsrr1 3
	rfi
vector_irq_end:
irq_entry:
	stwu 1,-256(1)
	stw 0,8(1)
	stmw 4,16(1)
	mfsprg 4,0
	stw 4,12(1)
	mfctr 4
	stw 4,128(1)
	mflr 4
	stw 4,132(1)
	mfxer 4
	stw 4,136(1)
	mfcr 4
	stw 4,140(1)
	mfsprg 4,1
	stw 4,144(1)
	mfsprg 4,2
	stw 4,148(1)
	stfd 0,152(1)
	stfd 1,160(1)
	stfd 2,168(1)
	stfd 3,176(1)
	mffs 0
	stfd 0,184(1)
	bl irq_
	lfd 0,184(1)
	mtfsf 255,0
	lfd 0,152(1)
	lfd 1,160(1)
	lfd 2,168(1)
	lfd 3,176(1)
	mfmsr 4
	rlwinm 4,4,0,17,15
	mtmsr 4
	lwz 4,144(1)
	mtsrr0 4
	lwz 4,148(1)
	mtsrr1 4
	lwz 4,140(1)
	mtcr 4
	lwz 4,136(1)
	mtxer 4
	lwz 4,132(1)
	mtlr 4
	lwz 4,128(1)
	mtctr 4
	lwz 3,12(1)
	lmw 4,16(1)
	lwz 0,8(1)
	addi 1,1,256
	rfi
/* copied to every other entry: what was wrong */
vector_bad:
	mtsprg 0,3
	mfsrr0 3
	mtsprg 1,3
	mflr 3
	mtsprg 2,3
	bl 1f
1:	mflr 3
	mtsprg 3,3
	lis 3,bad_entry@h
	ori 3,3,bad_entry@l
	mtsrr0 3
	li 3,0x2030
	mtsrr1 3
	rfi
vector_bad_end:
bad_entry:
	mfsprg 3,3
	mfsprg 4,1
	mfsprg 5,2
	mfdar 6
	bl bad_
6:	b 6b
