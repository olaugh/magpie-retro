#!/bin/zsh
# loops.sh R68: clocks of the loops in loops.s, 1000 times each. R68: the emulator built by magpie-68k/engine/tools/mkr68.sh
P=${0:a:h}; O=/private/tmp/claude-501/twodawg; m68k-elf-gcc -m68000 -c -o $O/loops.o $P/loops.s && m68k-elf-ld -Ttext 0x1000 -e _start -o $O/loops.elf $O/loops.o && m68k-elf-objcopy -O binary $O/loops.elf $O/loops.bin || exit 1
set -- $(${1:-$O/e68/r68} $O/loops.bin); for n in "scan, two planes" "scan, 4 bytes" "scan, arc-compressed" "child, two planes, next region" "child, two planes, region table" "child, 4 bytes" "child, compressed, near" "child, compressed, popular" "child, compressed, escape"; do printf '%-34s %6.1f clocks\n' $n $(($1/1000.)); shift; done
