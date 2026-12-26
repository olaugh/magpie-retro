#!/bin/zsh
# tools/mkemu.sh: the free BIOS (ngdevkit's nullbios), and the headless emulator tools/ng around Geolith. Sources in ../tools-dl, only read; results in build/
set -e; cd "$(dirname $0)/.."; D=$PWD; T=$D/../tools-dl; K=$T/neogeo-ngdevkit/ngdevkit; G=$T/neogeo-geolith/geolith-libretro
B=$D/build/bios; mkdir -p $B
F="-m68000 -O2 -std=gnu99 -fomit-frame-pointer -ffreestanding -w -I$K/include"
for c in credits controllers gfx; do m68k-elf-gcc ${=F} -c -o $B/$c.o $K/nullbios/$c.c; done
for c in bios-ram bios-backup-ram; do m68k-elf-gcc ${=F} -O0 -fno-toplevel-reorder -c -o $B/$c.o $K/runtime/libngdevkit/$c.c; done
sed 's/DIP_SU_PTR/DIP_US_PTR/' $K/nullbios/biosstart.S > $B/start.S
for h in 0 1; do m68k-elf-gcc -m68000 -DBIOS_ROM_HARDWARE=$h -DBIOS_ROM_COUNTRY=2 -I$K/include -c -o $B/s$h.o $B/start.S
 m68k-elf-gcc -m68000 -nostdlib -Wl,--no-warn-rwx-segments -T $K/nullbios/bios.ld -o $B/b$h.elf $B/s$h.o $B/{credits,controllers,gfx,bios-ram,bios-backup-ram}.o -lgcc
 m68k-elf-objcopy -O binary -S -R .comment --reverse-bytes=2 $B/b$h.elf $B/b$h.bin; done
python3 -I tools/mkbios.py $B $K/nullbios/zoom-rom.py
O=$D/build/geo; mkdir -p $O; I="-I$G/src -I$G/deps/miniz -I$G/deps/lzma/include -I$G/deps/zstd/lib -I$G/deps/speex -Isnap/common/tools"
sed -n '/static unsigned geo_input/p' /dev/null
# a console of 312 lines: the core knows only 264
printf '#include <stdint.h>\n#include <stdbool.h>\n#include <stddef.h>\n#include "geo.h"\n#include "geo_lspc.h"\n#undef LSPC_SCANLINES\nint geo_lines = 264;\n#define LSPC_SCANLINES geo_lines\n' > $O/lines.h
ls $G/src/*.c $G/src/m68k/m68k{cpu,ops}.c $G/src/ymfm/*.c $G/src/z80/*.c $G/deps/miniz/*.c | grep -vE 'ymfm_shim|/geo\.c|geo_(z80|cd|chd|cue|disc|lc8951|vfs|mixer|_none)\.c' > $O/list
xargs -P 2 -L 1 sh -c 'o='$O'/$(basename $0 .c).o; [ $o -nt $0 ] || { X=; case $0 in */geo_lspc.c) X="-Dgeo_lspc_mode_rd=geo_lspc_mode0 -include '$O'/lines.h";; */geo_m68k.c) X="-Dm68k_read_memory_8=geo_rd8 -Dm68k_read_memory_16=geo_rd16 -Dm68k_read_memory_32=geo_rd32 -Dm68k_write_memory_8=geo_wr8 -Dm68k_write_memory_16=geo_wr16 -Dm68k_write_memory_32=geo_wr32 -Dm68k_modify_timeslice(x)=";; esac; clang -O3 -w '"$I"' $X -c -o $o $0; }' < $O/list
clang -O3 -w ${=I} -DNGBIOS="\"$B\"" -DK_B_=16 -o tools/ng tools/ng.c tools/nocd.c tools/z80pc.c $O/*.o -lm
for L in CSW24 NWL23; do [ -e build/robot$L.o ] && clang -O3 -w ${=I} -DNGBIOS="\"$B\"" -DK_B_=16 -DROBOT -o tools/ng$L tools/ng.c tools/nocd.c tools/z80pc.c $O/*.o build/robot$L.o -lm; done; true
