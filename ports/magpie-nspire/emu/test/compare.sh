#!/bin/zsh
# compare.sh SEED N: N random instructions here and in qemu; says which differ.
cd "$(dirname "$0")/.."; S=${1:-1} N=${2:-4000}; B=build/check$S; mkdir -p $B; Q=${QEMU:-qemu-system-arm}; L=${LLD:-/Users/john/sources/llvm-mos-dl/llvm-mos/bin/ld.lld}; A=(clang --target=armv5te-none-eabi -mcpu=arm926ej-s -O2 -ffreestanding -fno-builtin -w)
python3 -I test/gen.py $S $N $B/names > $B/blocks.s && $A -c -o $B/blocks.o $B/blocks.s && $A -c -o $B/bare.o test/bare.s && $A -c -o $B/check.o test/check.c && $L --defsym=ORG=0x10000 -T guest/emu.ld -o $B/check.elf $B/bare.o $B/check.o $B/blocks.o build/rt.o || exit 1
$Q -M versatilepb -m 64M -display none -monitor none -serial file:$B/qemu.txt -semihosting -kernel $B/check.elf & q=$!
build/nsx -base 0 $B/check.elf > $B/nsx.txt; wait $q
tr -d '\r' < $B/qemu.txt | cmp -s - $B/nsx.txt && [ $(wc -l < $B/nsx.txt) = $N ] && { echo "seed $S: $N instructions, 24 register sets each, the same as in qemu"; exit 0; }
wc -l $B/qemu.txt $B/nsx.txt; paste -d ' ' $B/names $B/nsx.txt <(tr -d '\r' < $B/qemu.txt) | awk '$(NF-1)!=$NF' > $B/bad; echo "seed $S: DIFFERENT in $(wc -l < $B/bad)"; head -${3:-25} $B/bad; exit 1
