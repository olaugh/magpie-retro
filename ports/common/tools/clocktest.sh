#!/bin/zsh
# clocktest.sh [TREE]: the clocks of the Genesis and the Super NES on American and European consoles (a copy of the ROM with the other region in its header), and of the Game Boy, whose
# screen has one speed; TREE: whose ROMs, with their symbols in its common/build
cd "$(dirname "$0")/.."; T=${1:-..}; Y=$T/common/build; W=$(mktemp -d); P=${PIC:-$W/}; L=(build/NWL23.gen.lex build/NWL23.gen.lvs 1 3); export STOP=5 NOBOARD=1 BOOT=../tools-dl/sameboy/build/bin/BootROMs
cp $T/magpie-retro/play/build/magpie.bin $W/md60.bin; cp $T/magpie-snes/play/build/magpie.sfc $W/sn60.sfc
python3 -I -c "
import sys; w=sys.argv[1]; b=bytearray(open(w+'/md60.bin','rb').read()); b[0x1F0:0x200]=b'E'.ljust(16); open(w+'/md50.bin','wb').write(b)
b=bytearray(open(w+'/sn60.sfc','rb').read())
for a in (0xFFD9,0x40FFD9):
    if a<len(b): b[a]=2
open(w+'/sn50.sfc','wb').write(b)" $W
r=0; for h in 60 50; do for c in md sn; do x=bin; g=gx; [[ $c == sn ]] && { x=sfc; g=sx; }; FPS=$h PIC=$P$c$h tools/$g $W/$c$h.$x f 74 R $Y/$c.sym $L 2>&1 | grep -E "right|WRONG" | sed "s/^/$c $h: /"; r=$((r+pipestatus[1])); done; done
for m in dmg cgb; do FPS=60 PIC=$P$m tools/gbx $T/magpie-gameboy/play/build/magpie.gb $m f 414 R $Y/gb.sym $L 2>&1 | grep -E "right|WRONG" | sed "s/^/$m: /"; r=$((r+pipestatus[1])); done; exit $((r>0))
