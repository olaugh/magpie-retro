/* The image of a program: linked at BASE (0 for the file), one block of memory for all, the zeroed part last */
ENTRY(_start)
SECTIONS
{
	.text BASE : ALIGN(8) { KEEP(*(.start)) *(.text .text.*) }
	.data : ALIGN(8) { *(.data .data.*) *(.rodata .rodata.*) }
	.bss : ALIGN(8) { *(.bss .bss.* COMMON) . = ALIGN(4); }
	/DISCARD/ : { *(.ARM.exidx* .ARM.extab* .comment .note*) }
	ASSERT(SIZEOF(.text) + SIZEOF(.data) < 0x1000000, "relocations reach the first 16 MB only")
}
