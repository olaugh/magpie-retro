#!/bin/sh
# builds the headless Game Boy runner (common/tools/gbx) from tools-dl/sameboy. Its own directory comes first: tools-dl may be a link to somewhere else
cd "$(dirname "$0")" && T=$PWD && cd ../../tools-dl/sameboy && cc -O3 -flto -w -std=gnu11 -DGB_INTERNAL -DGB_DISABLE_DEBUGGER -DGB_DISABLE_CHEATS -DGB_DISABLE_CHEAT_SEARCH -D_GNU_SOURCE -DGB_VERSION='"x"' -DGB_COPYRIGHT_YEAR='"x"' -ICore -I"$T" -o "$T/gbx" "$T/gbx.c" "$T/robot.o" $(ls Core/*.c | grep -v -E "debugger|cheat|disassembler|symbol_hash") -lm
