#!/bin/zsh
# builds the headless Super NES runner (common/tools/sx, or sxCSW24 with DICT=CSW24) from snes9x's source in tools-dl/snes9x-orig
# snes9x itself is unchanged: apu.cpp is compiled from a copy that can leave the sound chip off (the ROM never talks to it; if one did, the runner stops)
D=$DICT; [[ $D == NWL23 ]] && D=; cd "$(dirname "$0")"; S=../../tools-dl/snes9x-orig/snes9x; O=../build/sxcore2; mkdir -p $O/src
# and it is built from a copy that tells the robot of every write to the battery RAM (getset.h)
rsync -a --exclude getset.h --exclude .git $S/ $O/src/; sed 's/CPU\.SRAMModified = TRUE;/{ extern void sx_wrote(uint32); CPU.SRAMModified = TRUE; sx_wrote(Address); }/' $S/getset.h > $O/getset.new; cmp -s $O/getset.new $O/src/getset.h || cp $O/getset.new $O/src/getset.h; S=$O/src
sed -e 's/^void S9xAPUExecute(void)$/int sx_nosound;\nvoid S9xAPUExecute(void)/' $S/apu/apu.cpp | awk '/^uint8 S9xAPUReadPort/||/^void S9xAPUWritePort/{print; getline; print; print "    { extern int sx_nosound; if (sx_nosound) { fputs(\"the program uses the sound chip: run with SOUND=1\\n\", stderr); exit(3); } }"; next} /^void S9xAPUExecute\(void\)/||/^void S9xAPUEndScanline\(void\)/{print; getline; print; print "    if (sx_nosound) return;"; next} {print}' > $O/apu.cpp
F=(-O3 -flto -w -DRIGHTSHIFT_IS_SAR -D__LIBRETRO__ -DALLOW_CPU_OVERCLOCK -DHAVE_STDINT_H -DHAVE_STRINGS_H -I$S/libretro -I$S/libretro/libretro-common/include -I$S -I$S/apu -I$S/apu/bapu)
for f in $(grep -o '(CORE_DIR)/[a-z0-9_/-]*\.\(cpp\|c\)' $S/libretro/Makefile.common | sed 's/(CORE_DIR)//' | sort -u) ; do o=$O/${f//\//_}.o; s=$S$f; [[ $f == /apu/apu.cpp ]] && s=$O/apu.cpp; [[ $o -nt $s ]] || echo "$s $o"; done > $O/todo
while read s o; do echo "$o $s"; done < $O/todo | xargs -P ${JOBS:-8} -L 1 zsh -c 'x=(clang++ -std=c++17); [[ $1 == *.c ]] && x=(clang); $x '"${F[*]}"' -c -o $0 $1' || exit 1
clang++ -std=c++17 ${F[@]} -o sx$D sx.cpp robot$D.o $O/*.o -lz -framework CoreFoundation
