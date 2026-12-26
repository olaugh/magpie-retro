#!/bin/bash
# tools/mkr68.sh OUTDIR [MOIRA]: builds r68 with a copy of Moira set to precise timing
P=$(cd "$(dirname "$0")" && pwd); O=$1; M=${2:-$P/../../../tools-dl/m68k-moira/Moira}; mkdir -p "$O/moira" && cp -R "$M/." "$O/moira/" &&
sed -i '' -e 's/MOIRA_PRECISE_TIMING false/MOIRA_PRECISE_TIMING true/;s/EMULATE_ADDRESS_ERROR false/EMULATE_ADDRESS_ERROR true/;s/ENABLE_DASM true/ENABLE_DASM false/;s/EMULATE_FC true/EMULATE_FC false/' "$O/moira/MoiraConfig.h" &&
printf '%s\n' Moira MoiraCore68000 MoiraCore68010 MoiraCore68020 MoiraDebugger Cache/Cache FPU/MFloat80 FPU/FpuEnv FPU/FpuEnvMath FPU/FpuFormats FPU/FPU MMU/MMU030 MMU/MMU040 | xargs -P 2 -I{} sh -c 'o=$(echo {} | tr / _); clang++ -std=c++20 -O2 -w -I'"$O/moira"' -c -o '"$O"'/moira/$o.o '"$O"'/moira/{}.cpp' &&
clang++ -std=c++20 -O2 -w -I"$O/moira" -o "$O/r68" "$P/r68.cpp" "$O"/moira/*.o
