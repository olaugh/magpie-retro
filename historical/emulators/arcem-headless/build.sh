#!/bin/sh
# Builds emulators/build/arcem-headless/arcem: ArcEm without window, sound and SDL, for scripts.
# ArcEm: https://github.com/ArcEm-emu/ArcEm, GPL, commit 020f258f474265a4823442ba811e74efac40ec0a, cloned into
# emulators/src/ArcEm. The clone is not touched: a copy is patched with arcem-timing.diff:
#   - the time of a memory access as MEMC has it (arc_timing.h); ArcEm counts one tick for each
#   - always 8 MHz; ArcEm sets its timers by the speed of the host
#   - one line that lets headless.c look at each SWI before the ROM gets it
set -e
H=$(cd "$(dirname "$0")" && pwd); A=$H/../src/ArcEm; B=$H/../build/arcem-headless
mkdir -p "$B"
rm -rf "$B/src"; mkdir "$B/src"
cp -R "$A"/*.c "$A"/*.h "$A/arch" "$A/libs" "$B/src/"
patch -s -d "$B/src" -p1 < "$H/arcem-timing.diff"
cp "$H/headless.c" "$H/arc_timing.h" "$B/src/"
cd "$B/src"
clang -O2 -w -I. -Ilibs/inih -include arc_timing.h -DEXTNROM_SUPPORT -DHOSTFS_SUPPORT -o "$B/arcem" headless.c \
    armcopro.c armemu.c arminit.c armsupp.c dagstandalone.c eventq.c hostfs.c libs/inih/ini.c \
    arch/ArcemConfig.c arch/archio.c arch/armarc.c arch/cp15.c arch/displaydev.c arch/extnrom.c arch/fdc1772.c \
    arch/filecommon.c arch/fileunix.c arch/hdc63463.c arch/i2c.c arch/keyboard.c arch/newsound.c -lz
mkdir -p "$B/extnrom"
cp "$A"/support_modules/hostfs/*,ffa "$A"/support_modules/support/*,ffa "$B/extnrom/"
echo "$B/arcem"
