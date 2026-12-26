#!/bin/zsh
# tools/mkplay.sh: tools/play, the emulator in a window (SDL2), after make emu
cd "$(dirname $0)/.."; D=$PWD; G=$D/../tools-dl/neogeo-geolith/geolith-libretro
exec nice clang -O3 -w -I$G/src -I$G/deps/miniz -I$G/deps/lzma/include -I$G/deps/zstd/lib -I$G/deps/speex $(sdl2-config --cflags) -DNGBIOS="\"$D/build/bios\"" -o tools/play tools/play.c tools/nocd.c tools/z80pc.c build/geo/*.o $(sdl2-config --libs) -lm
