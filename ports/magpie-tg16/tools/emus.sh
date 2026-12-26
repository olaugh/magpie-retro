#!/bin/zsh
# tools/emus.sh: px (Mesen's core) and gx (Geargrafx's) into $O. Sources in ../tools-dl; Mesen's objects are the NES version's (magpie-nes/tools/mesen.sh)
cd "$(dirname "$0")"; T=$PWD; D=$T/../../tools-dl; O=${O:-/private/tmp/claude-501/tg16}; M=${MESENO:-/private/tmp/claude-501/nes/mesen/o}
mkdir -p $O/gxo $O/pxhome
clang++ -O2 -w -std=c++17 -I$D/nes-mesen2 -I$D/nes-mesen2/Core -I$D/nes-mesen2/Utilities -o $O/px px.cpp $M/*.o -framework Foundation || echo px failed
S=$D/pce-geargrafx; P=$S/platforms/shared/dependencies
one='f=$1; o='$O'/gxo/$(basename $f).o; [[ -s $o ]] && exit 0; I=(-I'$S'/src -I'$P'/miniz -I'$P'/libchdr/include -I'$P'/lzma/include -I'$P'/zstd -I'$P'/minivorbis -I'$P'/qon -I'$P'/stb -I'$P'/json); case $f in *.c) clang -O2 -w -DZ7_ST -D_7ZIP_ST -DGG_DISABLE_DISASSEMBLER $I -c -o $o $f;; *) clang++ -O2 -w -std=c++17 -DGG_DISABLE_DISASSEMBLER $I -c -o $o $f;; esac || echo FAIL $f'
{ ls $S/src/*.cpp | grep -v -e libretro -e drive_linux -e drive_win32; ls $P/miniz/*.c $P/libchdr/src/*.c $P/lzma/src/{LzFind,LzmaEnc,LzmaDec,CpuArch}.c $P/minivorbis/*.c $P/qon/qon.cpp; } | xargs -P 2 -I{} zsh -c "$one" x {} 2>&1 | grep -v "^$" | head -40
clang++ -O2 -w -std=c++17 -DGG_DISABLE_DISASSEMBLER -I$S/src -I$P/miniz -I$P/libchdr/include -o $O/gx gx.cpp $O/gxo/*.o -framework CoreFoundation -framework IOKit -framework DiskArbitration || echo gx failed
