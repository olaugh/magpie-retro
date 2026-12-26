/* The program from 80003100 on; the disc's loader lies at 81200000 while it reads it */
OUTPUT_FORMAT(elf32-powerpc)
ENTRY(_start)
SECTIONS {
  . = 0x80003100;
  .text : { *(.init) *(.text .text.*) . = ALIGN(32); }
  .data : { *(.rodata .rodata.* .srodata* .got .got2 .data .data.* .sdata .sdata.* .sdata2*) . = ALIGN(32); }
  .bss (NOLOAD) : { _bss = .; *(.sbss .sbss.* .sbss2* .bss .bss.* COMMON) . = ALIGN(32); _ebss = .; }
  _end = .;
  _stack = 0x817FFF00;
  _heapend = 0x817DF000;
  /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) *(.gnu*) *(.PPC*) }
}
