#!/bin/zsh
# tools/mkrobot.sh: tools/ngr, the emulator with the robot of test/robot.c and the same engine for the desktop. After make and make emu
cd "$(dirname $0)/.."; O=build/rob; mkdir -p $O; setopt null_glob
F=(-O2 -w -DHOST -DMAXTOP=32 -DARMS=11 -DNBEST=10 -DMAXPLIES=4 -DSIMMAX=60000 -DCOUNT=u16 "-DWIDE=unsigned long long" -DLOWTIME=15 -DLAZY -DN64UI -DHEATLESS -Itest -Iengine/src -Ishared -Iscreen -Icommon -Isrc -Wno-implicit-function-declaration -fcommon)
for f in test/robot.c build/engine68.c engine/src/open68.c test/robopen.c engine/src/nerf_j.c engine/src/nerfc_j.c shared/sim.c common/game.c engine/src/review_j.c; do nice clang $F -c -o $O/$(basename $f .c).o $f || exit 1; done
ld -r -arch arm64 -exported_symbol _robot_run -o build/robot.o $O/{robot,engine68,open68,robopen,nerf_j,nerfc_j,sim,game,review_j}.o || exit 1
D=$PWD; G=$D/../tools-dl/neogeo-geolith/geolith-libretro; I=(-I$G/src -I$G/deps/miniz -I$G/deps/lzma/include -I$G/deps/zstd/lib -I$G/deps/speex)
nice clang -O3 -w $I -DNGBIOS="\"$D/build/bios\"" -o tools/ng tools/ng.c tools/nocd.c tools/z80pc.c build/geo/*.o -lm || exit 1
nice clang -O3 -w $I -DNGBIOS="\"$D/build/bios\"" -DROBOT -o tools/ngr tools/ng.c tools/nocd.c tools/z80pc.c build/geo/*.o build/robot.o -lm
