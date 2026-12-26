#!/bin/sh
# builds the two emulators with the robot in them, in tools-dl/m68k-tools; nothing is installed. Sources: tools-dl/m68k-src (GitHub)
set -e
H=$(cd "$(dirname "$0")" && pwd); D=$H/../../../tools-dl; S=$(cd $D/m68k-src && pwd); mkdir -p $D/m68k-tools; T=$(cd $D/m68k-tools && pwd)
if [ "$1" != amiga ]; then
  [ -d $T/hatari ] || rsync -a --exclude .git $S/hatari $T/
  python3 -I $H/hatari_patch.py $T/hatari/src
  cp $H/robot.c $H/robot.h $T/hatari/src/; cp $H/hatari_robot.c $T/hatari/src/robot_hatari.c; cp $H/robot.h $T/hatari/src/includes/
  [ -f $T/hatari-build/build.ninja ] || cmake -S $T/hatari -B $T/hatari-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DENABLE_OSX_BUNDLE=0 > $T/hatari-cmake.log
  nice ninja -C $T/hatari-build -j2 src/hatari | tail -3
fi
if [ "$1" != st ]; then
  [ -f $S/vamiga-build/build.ninja ] || cmake -S $S/vAmiga/Core -B $S/vamiga-build -G Ninja -DCMAKE_BUILD_TYPE=Release > $T/vamiga-cmake.log
  nice ninja -C $S/vamiga-build -j2 | tail -1
  # the include directories and definitions that vAmiga's own main file is compiled with
  F=$(ninja -C $S/vamiga-build -t commands VAHeadless | grep Headless.cpp.o | tr ' ' '\n' | grep -E '^-(I|D)')
  c++ -std=c++20 -O2 -fno-access-control -w $F -I$H -c $H/vamiga.cpp -o $T/vamiga.o
  cc -std=gnu11 -O2 -I$H -c $H/robot.c -o $T/robot.o
  c++ -o $T/varobot $T/vamiga.o $T/robot.o $(find $S/vamiga-build -name '*.a') $(find $S/vamiga-build -name '*.a') -lz -framework CoreMIDI -framework CoreFoundation && ls -la $T/varobot
fi
