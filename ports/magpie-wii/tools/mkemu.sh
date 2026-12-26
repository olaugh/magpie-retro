#!/bin/bash
# The emulator: Dolphin (GPL-2.0-or-later) from the downloaded source, a copy of it with the small changes of tools/emu/edit.py: wiiemu (no window, buttons from a script, pictures and text out) and wiiplay (a window). 4 jobs, niced; about 12 minutes
set -e; cd "$(dirname "$0")/.."; [ -d build/dolphin-src ] || { mkdir -p build; cp -Rc ../tools-dl/gc-dolphin build/dolphin-src.new; rm -rf build/dolphin-src.new/.git; mv build/dolphin-src.new build/dolphin-src; }
python3 tools/emu/edit.py build/dolphin-src; mkdir -p build/dolphin; cd build/dolphin
[ -f build.ninja ] || cmake -G Ninja ../dolphin-src -DCMAKE_BUILD_TYPE=Release -DENABLE_QT=OFF -DENABLE_NOGUI=ON -DENABLE_TESTS=OFF -DENABLE_ANALYTICS=OFF -DENABLE_AUTOUPDATE=OFF -DUSE_RETRO_ACHIEVEMENTS=OFF -DUSE_MGBA=OFF -DUSE_DISCORD_PRESENCE=OFF -DENABLE_LLVM=OFF -DUSE_UPNP=OFF -DENCODE_FRAMEDUMPS=OFF -DENABLE_VULKAN=OFF -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DSKIP_POSTPROCESS_BUNDLE=ON -DMACOS_CODE_SIGNING=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5
nice ninja -j 4 ${TARGETS:-wiiemu wiiplay}
