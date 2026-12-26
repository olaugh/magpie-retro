#!/bin/sh
# run.sh: the test on this Mac (every play worth the same as the graph's), then cycles on the emulated ARM926. B: scratch, C: the shared engine, E: a built copy of emu/
B=${B:-/private/tmp/claude-501/nspire/wmpwork}; C=${C:-/private/tmp/claude-501/nspire/common}; E=${E:-$B/emu}; cd "$(dirname "$0")"; D=${D:-NWL23}
AF="--target=armv5te-none-eabi -mcpu=arm926ej-s -O2 -ffreestanding -fno-builtin -fomit-frame-pointer -w -DGUEST -I$E/guest"
for k in ${K:-blanks words}; do f=; [ $k = blanks ] && f=-DW_BLANKS
  clang -O2 -w -DHOST -DCOUNTS -DDICT_$D $f -I$C -I$C/host -o $B/wt_$k wtest.c || exit 1
  clang $AF -DDICT_$D $f $X -Iguest -I$C -c -o $B/wt_$k.o wtest.c && /Users/john/sources/llvm-mos-dl/llvm-mos/bin/ld.lld -T $E/guest/emu.ld -o $B/wt_$k.elf $B/wt_$k.o $E/build/start.o $E/build/rt.o $E/build/sys_emu.o || exit 1
  for i in 0 1 2; do [ "$HOSTTOO" = 0 ] || $B/wt_$k $C/build/$D.gen.lex $C/build/$D.gen.lvs $B/$D.cwm $B/pos/n$i.pos
    d=$B/g$i; mkdir -p $d; ln -sf $C/build/$D.gen.lex $d/lex; ln -sf $C/build/$D.gen.lvs $d/lvs; ln -sf $B/$D.cwm $d/cwm; head -c $((280 * ${N:-100})) $B/pos/n$i.pos > $d/pos; echo "$k, $i blanks: $($E/build/nsx $O -dir $d $B/wt_$k.elf)"; done; done
