/* each output section becomes a hunk, which AmigaDOS puts where it likes; .chip and .chipbss go to chip memory (planes, blitter data) */
OUTPUT_FORMAT("elf32-m68k") OUTPUT_ARCH(m68k) ENTRY(_start)
SECTIONS {
  .text 0 : { *(.start) *(.text .text.*) . = ALIGN(4); } =0x4E71
  .data ALIGN(4) : { *(.rodata .rodata.*) . = ALIGN(4); *(.data .data.*) . = ALIGN(4); }
  .chip ALIGN(4) : { *(.chip) . = ALIGN(4); }
  .bss ALIGN(4) (NOLOAD) : { *(.bss .bss.*) *(COMMON) . = ALIGN(4); }
  .chipbss ALIGN(4) (NOLOAD) : { *(.chipbss) . = ALIGN(4); }
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) } }
