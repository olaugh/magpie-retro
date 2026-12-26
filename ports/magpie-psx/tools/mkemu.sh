#!/bin/bash
# The emulator: Beetle PSX (GPL-2) with its built-in OpenBIOS (MIT), from the downloaded source, out of its tree: build/psx (no window) and build/psxplay (window, SDL3). 4 jobs, niced
set -e; cd "$(dirname "$0")/.."; S=$PWD/../tools-dl/psx-beetle/src; B=$PWD/build/emu; H=$PWD/tools/psxemu; mkdir -p $B/patched
D="-O3 -DNDEBUG -DGIT_VERSION=\"x\" -DGPU_HAVE_NEON=1 -DHAVE_PBP -DWANT_THREADING -DHAVE_THREADS -DNEED_DEINTERLACER -DWANT_32BPP -DNEED_CD -fwrapv -fsigned-char -fvisibility=hidden -w -fno-strict-aliasing -DMEDNAFEN_VERSION_NUMERIC=9386 -DSTDC_HEADERS -D__STDC_LIMIT_MACROS -D__LIBRETRO__ -D_LOW_ACCURACY_ -D_FILE_OFFSET_BITS=64 -D__STDC_CONSTANT_MACROS"
# what is added: no memory card with NOCARD=1; a disc without Sony's licence text passes, as in a console with a mod chip; the text port of PCSX-Redux at 1F802080, the clock, and the profile by instruction
sed -e 's|^   timestamp = CPU_Run(PSX_CPU, timestamp);|&\n   { extern unsigned long long psx_clock; psx_clock += timestamp; }|' -e 's|^         cdifs.scex_ids\[i\] = id;|         if (!id) id = "SCEA"; /* a disc without the licence text: as a console with a mod chip */\n&|' -e '/^void MDFN_FASTCALL PSX_MemWrite8/,/^{/s|^{|{ if (A == 0x1F802080) { extern void psx_tty(unsigned); psx_tty(V \& 255); return; }|' -e 's|^      emulate_memcard\[i\] = EmulateMemcards|& \&\& !getenv("NOCARD")|' $S/libretro.c > $B/patched/libretro.c
sed -e '1,/define CPU_FREE_FETCH()/s|^#define CPU_FREE_FETCH() do { instr = |extern unsigned long long *psx_prof, *psx_profn; static unsigned prof_pc; static int32_t prof_ts;\n#define CPU_FREE_FETCH() do { if (MDFN_UNLIKELY(psx_prof != 0)) { int32_t d_ = timestamp - prof_ts; if (d_ > 0) psx_prof[(prof_pc \& 0x1fffff) >> 2] += d_; prof_pc = PC; prof_ts = timestamp; psx_profn[(PC \& 0x1fffff) >> 2]++; } instr = |' $S/mednafen/psx/cpu.c > $B/patched/cpu.c
grep -q 'mod chip' $B/patched/libretro.c; grep -q NOCARD $B/patched/libretro.c; grep -q psx_clock $B/patched/libretro.c; grep -q psx_tty $B/patched/libretro.c; grep -q "PC; prof_ts" $B/patched/cpu.c
F=$(cd $S && make -n platform=osx HAVE_LIGHTREC=0 HAVE_CHD=0 GIT_VERSION='"x"' 2>/dev/null | sed -n 's/^cc -c -o[^ ]* \([^ ]*\.c\) .*/\1/p')
cat > $B/one.sh <<X
o=$B/\$(echo \$1 | tr / _ | sed 's/c\$/o/'); f=\$1; case \$1 in libretro.c) f=$B/patched/libretro.c;; mednafen/psx/cpu.c) f=$B/patched/cpu.c;; esac
[ \$o -nt \$f ] || (cd $S && cc -c -o \$o \$f $D -I. -Imednafen -Imednafen/include -Imednafen/psx -Ilibretro-common/include -Ideps/openbios) || exit 255
X
sed -i '' 's/GIT_VERSION="x"/GIT_VERSION=\\"x\\"/' $B/one.sh
F="$F $(cd $S && ls libretro-common/encodings/encoding_deflate.c) libretro-common/features/features_cpu.c $H/vram.c"
echo $F | tr ' ' '\n' | sort -u | nice xargs -P 4 -n 1 sh $B/one.sh
c++ -O2 -std=c++17 -w -I$S/libretro-common/include $H/psx.cpp $B/*.o -o build/psx
[ ! -f $H/play.cpp ] || c++ -O2 -std=c++17 -w -I$S/libretro-common/include -I/opt/homebrew/include $H/play.cpp $B/*.o -L/opt/homebrew/lib -lSDL3 -o build/psxplay
