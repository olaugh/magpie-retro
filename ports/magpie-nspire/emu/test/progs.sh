#!/bin/zsh
# the same C program on this machine, in qemu and on the Mac, as ARM and as Thumb, at four levels of optimization
cd "$(dirname "$0")/.."; B=build/prog; mkdir -p $B; Q=${QEMU:-qemu-system-arm}; L=${LLD:-/Users/john/sources/llvm-mos-dl/llvm-mos/bin/ld.lld}; A=(clang --target=armv5te-none-eabi -mcpu=arm926ej-s -ffreestanding -fno-builtin -w); bad=0
clang -O1 -fwrapv -w -DMAC -o $B/mac test/prog.c && $B/mac > $B/mac.txt; $A -c -o $B/bare.o test/bare.s
for m in marm mthumb; do for o in O0 O1 O2 Os; do t=$m$o; $A -$m -$o -fwrapv -c -o $B/$t.o test/prog.c && $L --defsym=ORG=0x10000 -T guest/emu.ld -o $B/$t.elf $B/bare.o $B/$t.o build/rt.o || exit 1
  $Q -M versatilepb -m 64M -display none -monitor none -serial file:$B/$t.qemu -semihosting -kernel $B/$t.elf; build/nsx -base 0 $B/$t.elf > $B/$t.txt; if cmp -s $B/$t.txt $B/mac.txt && tr -d '\r' < $B/$t.qemu | cmp -s - $B/mac.txt; then echo "$m $o: the same on all three"; else echo "$m $o: DIFFERENT"; bad=1; fi; done; done; exit $bad
