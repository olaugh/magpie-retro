#!/bin/sh
# Builds Graham Toal's scrab.c, unchanged, as a RISC OS application image for an ARM2.
#   build/scrab,ff8      the program with the whole word list (needs a 4 MB machine)
#   build/scrabq,ff8     the author's own -DTESTING form, a quarter of each word list (fits 1 MB)
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); B=$H/build
P=$R/toolchains/riscos/cross/bin/arm-unknown-riscos-
CC="${P}gcc -mlibscl -march=armv2 -mfloat-abi=hard -mfpu=fpa -std=gnu89 -ffreestanding -fno-builtin -fno-strict-aliasing -fwrapv -fno-common -w -nostdinc -isystem $(${P}gcc -print-file-name=include) -I$H/src/include"
mkdir -p $B
${P}as -march=armv2 -mfpu=fpa -mfloat-abi=hard -o $B/crt0.o $H/src/crt0.s
$CC -O2 -c -o $B/rt.o $H/src/rt.c
build() { # name, defines
  n=$1; shift
  $CC -O2 -DTTY "$@" -I$R/original/toal -c -o $B/$n.o $R/original/toal/scrab.c
  ${P}ld -T $H/src/app.ld -Map $B/$n.map -o $B/$n.elf $B/crt0.o $B/$n.o $B/rt.o "$(${P}gcc -mlibscl -mfloat-abi=hard -mfpu=fpa -print-libgcc-file-name)"
  ${P}objcopy -O binary $B/$n.elf "$B/$n,ff8"
  ${P}objdump -d -Mreg-names-apcs $B/$n.elf > $B/$n.dis
  ls -l "$B/$n,ff8"
}
build scrab
build scrabq -DTESTING
