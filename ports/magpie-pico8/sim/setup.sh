#!/bin/sh
# setup.sh <folder with plain Lua 5.2.4 src>: makes lua/ again from the original source and patch.py
cd "$(dirname "$0")"; rm -rf lua; mkdir lua; cp "$1"/*.[ch] lua/; for f in lua luac loadlib lbitlib loslib liolib lmathlib; do rm lua/$f.c; done; python3 patch.py
