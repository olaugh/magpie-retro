/* The program from 80004000 on: below lie the system software's own words (80003100) and the loader that we go back to (80001800). The words' lists are part of it (words.S) */
OUTPUT_FORMAT(elf32-powerpc)
ENTRY(_start)
SECTIONS {
  . = 0x80004000;
  .text : { *(.init) *(.text .text.*) . = ALIGN(32); }
  .data : { *(.rodata .rodata.* .srodata* .got .got2 .data .data.* .sdata .sdata.* .sdata2*) . = ALIGN(32); }
  .bss (NOLOAD) : { _bss = .; *(.sbss .sbss.* .sbss2* .bss .bss.* COMMON) . = ALIGN(32); _ebss = .; }
  _end = .;
  _stack = 0x817FFF00;
  _heapend = 0x817EF000;
  /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) *(.gnu*) *(.PPC*) }
}
