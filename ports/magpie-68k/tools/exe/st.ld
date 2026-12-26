/* TOS loads text, data and bss one after the other, anywhere: linked at 0, with --emit-relocs for elf2exe.py */
OUTPUT_FORMAT("elf32-m68k") OUTPUT_ARCH(m68k) ENTRY(_start)
SECTIONS {
  .text 0 : { *(.start) *(.text .text.*) . = ALIGN(4); } =0x4E71
  .data ALIGN(4) : { *(.rodata .rodata.*) . = ALIGN(4); *(.data .data.*) *(.chip) . = ALIGN(4); }
  .bss ALIGN(4) (NOLOAD) : { *(.bss .bss.*) *(COMMON) *(.chipbss) . = ALIGN(4); }
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) } }
