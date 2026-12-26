__rc0 = 0x02;
INCLUDE imag-regs.ld
ASSERT(__rc31 == 0x21, "registers")
/* $7E:F400-FBFF: the leaves, with hw.s */
/* code in bank $FD, data in bank $7E: the addresses overlap. The code starts at $0100: in page 0 the linker would shorten addresses */
MEMORY { zp : ORIGIN = 0x22, LENGTH = 0xDE  rom (rx) : ORIGIN = 0x0100, LENGTH = 0xFF00  ram (rw) : ORIGIN = 0x2000, LENGTH = 0xD400 }
SECTIONS {
  .zp.bss (NOLOAD) : { *(.zp.bss .zp.bss.* .zp.noinit .zp.noinit.*) } > zp
  .text 0x0100 : { KEEP(*(.start)) *(.text .text.*) } > rom
  .data 0x2000 : { *(.rodata .rodata.*) *(.data .data.* .zp.data .zp.data.*) } > ram
  .bss (NOLOAD) : { *(.bss .bss.* .noinit .noinit.* COMMON) __end = .; } > ram
  /DISCARD/ : { *(.init .init.* .fini .fini.* .call_main) }
}
