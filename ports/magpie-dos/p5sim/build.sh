#!/bin/bash
# Build everything into $WORK/bin: the QEMU plugin, the native check, the DOS benchmarks.
set -euo pipefail
cd "$(dirname "$0")"; source ./env.sh
mkdir -p "$WORK/bin"
cc -O2 -Wall -Wextra -Wno-unused-function -o "$WORK/bin/everest" everest.c
cc -O2 -Wall -Wextra -shared -undefined dynamic_lookup -I"$QEMU_INC" $(pkg-config --cflags glib-2.0) \
  -o "$WORK/bin/p5mem.dylib" p5mem.c $(pkg-config --libs glib-2.0)
"${DJ}gcc" -std=gnu99 -O2 -march=pentium-mmx -fomit-frame-pointer -Wall -Wextra -o "$WORK/bin/MEMBENCH.EXE" membench.c
