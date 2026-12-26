ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS {
  . = 0x80000400;
  .text : { *(.boot) *(.text.hot*) *(.text*) } :all
  .rodata : ALIGN(16) { *(.rodata*) } :all
  .data : ALIGN(16) { *(.data*) . = ALIGN(8); _gp = . + 0x7ff0; *(.sdata*) *(.lit*) } :all
  __bss_start = ALIGN(8);
  .bss ALIGN(8) (NOLOAD) : { . = ALIGN(8192); *(.hot8k*) *(.sbss*) *(.scommon) *(.bss*) *(COMMON) . = ALIGN(64); } :all
  __bss_end = .;
  /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.MIPS.options) *(.pdr) *(.comment) *(.note*) *(.eh_frame*) *(.gnu.attributes) *(.mdebug*) }
}
