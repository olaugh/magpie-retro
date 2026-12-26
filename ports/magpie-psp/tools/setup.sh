#!/bin/bash
# The tools, from GitHub only, into ${PSPWORK:-/private/tmp/claude-501/psp}: the pspdev toolchain for Apple silicon, PPSSPP's source, its headless program with our timing. Needs cmake and ninja. About 6 minutes. What is there already stays
set -e; cd "$(dirname "$0")/.."; H=$PWD; W=${PSPWORK:-/private/tmp/claude-501/psp}; mkdir -p "$W"/{dl-pspdev,dl-ppsspp,build-ppsspp,data,logs,run}
get() { [ -f "$2" ] || curl -fL -o "$2" "$1"; echo "$3  $2" | shasum -a 256 -c -; }
URL_PSPDEV=https://github.com/pspdev/pspdev/releases/download/v20261203/pspdev-macos-latest-arm64.tar.gz; SUM_PSPDEV=30d5f148849959d7dfe5bb72846c3b3449fca2ee1cfd7a8af911dfec05fb5d0a
URL_PPSSPP=https://github.com/hrydgard/ppsspp/releases/download/v2.0.2/ppsspp-2.0.2.tar.xz; SUM_PPSSPP=e3d26045861453796908c3319fef7e2ffd55ebe8af269b8dfc903f1206849462
get "$URL_PSPDEV" "$W/dl-pspdev/$(basename "$URL_PSPDEV")" "$SUM_PSPDEV"; [ -d "$W/dl-pspdev/pspdev" ] || tar -xzf "$W/dl-pspdev/$(basename "$URL_PSPDEV")" -C "$W/dl-pspdev"
get "$URL_PPSSPP" "$W/dl-ppsspp/$(basename "$URL_PPSSPP")" "$SUM_PPSSPP"; if [ ! -d "$W/dl-ppsspp/ppsspp-2.0.2" ]; then tar -xf "$W/dl-ppsspp/$(basename "$URL_PPSSPP")" -C "$W/dl-ppsspp"; (cd "$W/dl-ppsspp/ppsspp-2.0.2" && patch -p0 Core/MIPS/MIPSTables.cpp < "$H/tools/ppsspp-model.patch"); fi
[ -x "$W/build-ppsspp/PPSSPPHeadless" ] || { cmake -S "$W/dl-ppsspp/ppsspp-2.0.2" -B "$W/build-ppsspp" -G Ninja -DCMAKE_BUILD_TYPE=Release -DHEADLESS=ON -DHEADLESS_CROSS=ON -DUSE_FFMPEG=OFF -DUSE_DISCORD=OFF -DUSE_MINIUPNPC=OFF -DUSE_CCACHE=OFF -DUSE_SYSTEM_LIBPNG=OFF; ninja -C "$W/build-ppsspp" -j4 PPSSPPHeadless; }
