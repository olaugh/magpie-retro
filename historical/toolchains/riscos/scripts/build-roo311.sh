#!/bin/sh
# Builds ROO311, a free RISC OS for 26-bit Archimedes machines, as a ROM image of 2 MB for ArcEm. About half a
# minute. Needs the cross compiler of build-cross.sh and its asasm.
#
#   build-roo311.sh [DIR]    DIR is the work copy; without it, toolchains/riscos/build/roo311
#
# Source: https://github.com/jameshansen/ROO311, Apache 2.0, commit aab057015361b89744058d37098d437757af50dc
# (16 November 2026). It is a port of the sources of RISC OS Open and a modern system; its README says its
# author looked at the commercial RISC OS 3.11 to a limited extent. Not a system of 1989.
# patches/roo311-macos.diff: two lines of its build.sh, written for Linux, that macOS wants otherwise:
#   cp -n ends with status 1 when it left a file out, which stopped the build without a message
#   sed -i wants an argument
# PATH must have the cross tools first, and LC_ALL must be C, as the sources are Latin-1.
set -e
T=$(cd "$(dirname "$0")/.." && pwd); D=${1:-$T/build/roo311}
if [ ! -d "$D" ]; then
  git clone -q "${ROO311:-https://github.com/jameshansen/ROO311}" "$D"
  git -C "$D" checkout -q aab057015361b89744058d37098d437757af50dc
  patch -s -d "$D" -p1 < "$T/patches/roo311-macos.diff"
fi
cd "$D"
PATH="$T/cross/bin:$PATH" LC_ALL=C nice -n 10 sh build.sh rom > build.log 2>&1 || { tail -5 build.log; echo "failed; see $D/build.log"; exit 1; }
grep -i 'failed' build.log && exit 1
tail -1 build.log; shasum -a 256 "$D/build/A5000/rom"
