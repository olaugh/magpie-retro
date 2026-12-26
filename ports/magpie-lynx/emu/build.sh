#!/bin/sh
# emu/build.sh: host/bench and host/shot with each emulator, from the sources in tools-dl
set -e; cd "$(dirname "$0")/.."; T=../tools-dl; G=$T/lynx-gearlynx; H=$T/lynx-libretro-handy; mkdir -p build/g build/h
D="-DGLYNX_DISABLE_DISASSEMBLER -DGLYNX_DISABLE_VGMRECORDER"
Z=$(ls -d $G/platforms/shared/dependencies/miniz)
for f in audio bus el_cheapo_sd gearlynx_core game_drive input m6502 m6502_functors m6502_opcodes lcd_screen media memory mikey suzy eeprom trace_logger profiler vgm_recorder sd_card_filesystem_native; do [ -f build/g/$f.o ] || c++ -std=c++17 -O2 -w $D -I$G/src -I$Z -I$G/platforms/shared/dependencies -c -o build/g/$f.o $G/src/$f.cpp; done
[ -f build/g/miniz.o ] || cc -O2 -w -c -o build/g/miniz.o $Z/miniz.c
for f in lynxdec cart memmap mikie ram rom susie system eeprom; do [ -f build/h/$f.o ] || c++ -std=c++14 -O2 -w -DWANT_CRC32 -I$H/lynx -I$H/libretro -I$H -I$H/libretro-common/include -c -o build/h/$f.o $H/lynx/$f.cpp; done
for f in Blip_Buffer Stereo_Buffer; do [ -f build/h/$f.o ] || c++ -O2 -w -I$H -I$H/libretro-common/include -c -o build/h/$f.o $H/blip/$f.cpp; done
for f in streams/file_stream file/file_path file/file_path_io vfs/vfs_implementation compat/compat_strl compat/compat_posix_string compat/fopen_utf8 encodings/encoding_utf string/stdstring time/rtime; do o=build/h/c_$(basename $f).o; [ -f $o ] || cc -O2 -w -I$H/libretro-common/include -c -o $o $H/libretro-common/$f.c; done
c++ -std=c++17 -O2 -w $D -I$G/src -I$Z -I$G/platforms/shared/dependencies -c -o build/g/emu.o emu/gear.cpp
c++ -std=c++14 -O2 -w -I$H/lynx -I$H/libretro -I$H -I$H/libretro-common/include -c -o build/h/emu.o emu/handy.cpp
for p in bench shot; do [ -f host/$p.cpp ] || continue
c++ -std=c++17 -O2 -w -o build/${p}_g host/$p.cpp build/g/*.o build/h/lynxdec.o
c++ -std=c++17 -O2 -w -o build/${p}_h host/$p.cpp build/h/*.o || echo no handy; done
