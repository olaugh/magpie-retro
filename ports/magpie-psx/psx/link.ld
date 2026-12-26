ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS {
  . = 0x80010000;
  .text : { *(.boot) *(.text.hot*) *(.text*) } :all
  .rodata : ALIGN(16) { *(.rodata*) } :all
  .data : ALIGN(16) { *(.data*) *(.sdata*) *(.lit*) . = ALIGN(16); } :all
  . = ALIGN(16); __bss_start = .;
  .bss ALIGN(16) (NOLOAD) : { *(.sbss*) *(.scommon) *(.bss*) *(COMMON) . = ALIGN(64); } :all
  __bss_end = .;
  /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.MIPS.options) *(.pdr) *(.comment) *(.note*) *(.eh_frame*) *(.gnu.attributes) *(.mdebug*) }
}
