#!/bin/zsh
# tools/mkares.sh: tools/ares from ../tools-dl/neogeo-ares (read only: a copy of the CPU's directory gets a clock counter)
cd "$(dirname $0)/.."; D=$PWD; A=$D/../tools-dl/neogeo-ares/ares; O=$D/build/ares; mkdir -p $O/inc/ng $O/inc/ares/resource
cp -R $A/ares/ng/cpu $O/inc/ng/; python3 -I - $O/inc/ng/cpu/cpu.cpp <<'P'
import sys
p = sys.argv[1]; s = open(p).read(); s = s.replace('namespace ares::NeoGeo {', 'extern "C" unsigned long long ares_clk; extern "C" void ares_hook();\nnamespace ares::NeoGeo {', 1)
assert s.count('  instruction();\n') == 1 and s.count('  watchdog(clocks);\n') == 2
s = s.replace('  instruction();\n', '  instruction();\n  ares_hook();\n').replace('  watchdog(clocks);\n', '  watchdog(clocks); ares_clk += clocks;\n'); open(p, 'w').write(s)
P
sed 's/#include <ares\/resource\/resource.cpp>//; s/@[A-Z_]*@/x/' $A/ares/ares/ares.cpp.in > $O/ares.cpp
F=(-std=c++20 -O2 -w -DPROFILE_PERFORMANCE -DSLJIT_HAVE_CONFIG_PRE=1 -DSLJIT_HAVE_CONFIG_POST=1 -I$O/inc -I$A/ares -I$A -I$A/nall -I$A/thirdparty -I$A/thirdparty/sljit/sljit_src -I$A/thirdparty/ymfm/src)
c() { [ $O/$1.o -nt $2 ] || clang++ $F -c -o $O/$1.o $2 }
c ares $O/ares.cpp & c ng $A/ares/ng/ng.cpp; wait; c m68000 $A/ares/component/processor/m68000/m68000.cpp & c z80 $A/ares/component/processor/z80/z80.cpp; wait; c rtc $A/ares/component/rtc/upd4990a/upd4990a.cpp & c dip $A/ares/component/arcade/dip-switches.cpp; wait; c fixed $A/ares/ares/memory/fixed-allocator.cpp & c nall $A/nall/nall/nall.cpp; wait
for f in $A/thirdparty/ymfm/src/*.cpp; do c ymfm_$(basename $f .cpp) $f; done; clang -O2 -w -c -o $O/libco.o $A/libco/libco.c
clang++ $F -o tools/ares tools/ares.cpp $O/*.o -framework CoreFoundation -framework IOKit
