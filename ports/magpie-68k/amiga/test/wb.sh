#!/bin/sh
# test/wb.sh: $B/wb.adf, which starts MAGPIE from a drawer the way the Workbench does (wb.c)
set -e; cd "$(dirname "$0")/.."; A=${B:-/private/tmp/claude-501/m68k/am}; E=../engine2/build/NWL23/NWL23
CC="m68k-elf-gcc -m68000 -Os -fno-late-combine-instructions -fomit-frame-pointer -ffreestanding --param=min-pagesize=0 -fno-builtin -I../tools/mach -I../tools/draw -Isrc"
sed 's/movem.l	(%a5),%d0-%d3\/%a0-%a3/movem.l (%a5),%d0-%d3\/%a0-%a3; move.l #8192,%d4/' src/am0.s > $A/wb0.s
$CC -c $A/wb0.s -o $A/wb0.o; $CC -c test/wb.c -o $A/wb.o
m68k-elf-gcc -m68000 -nostdlib --param=min-pagesize=0 -Wl,--emit-relocs -T ../tools/exe/amiga.ld -o $A/wb.elf $A/wb0.o $A/wb.o $A/log.o -lgcc
python3 -I ../tools/exe/elf2exe.py amiga $A/wb.elf $A/WB; echo WB > $A/wbss
python3 -I ../tools/exe/mkadf.py $A/wb.adf -b $A/boot.bin -n WBTEST $A/wbss=s/startup-sequence $A/WB=WB $A/MAGPIE=games/MAGPIE $E.d68=games/NWL23.d68 $E.lv4=games/NWL23.lv4
