#!/bin/zsh
# mk.sh NAME FILES...: compiles, links and puts the ROM together (4 MB HiROM)
# JOBS=n: so many compilers at a time
cd "$(dirname "$0")"; room() { while (( ${#jobstates} >= ${JOBS:-15} )); do sleep 0.05; done }; M=~/sources/llvm-mos-dl/llvm-mos/bin; C=../../common; N=$1; shift; CL=; [[ $N == magpie* ]] && CL=-DCLOCKS
ca65 --cpu 65816 -D DICT_${DICT:-NWL23} -o build/hw.o hw.s && ld65 -C snes.cfg -o build/hw.bin build/hw.o || exit 1
B=(-mcpu=mos65c02 -flto -fno-jump-tables -w -I. $CL -DCONSOLE_SNES -DDICT_${DICT:-NWL23} ${=XF}); OBJ=(); mkdir -p build/$N.o
# all for size, the code having one bank: the hot parts are assembly, and the engine is no faster with -O2
for f in $@; do b=${f:t:r}; o=-Os; [[ $b == (engine|lex|bench) ]] && o=${OPT:--Oz}; [[ $b == (app|panel|hint|sim|nerf|review|game|sn|big|keep) ]] && o=-Oz; room; $M/mos-common-clang $B $o -c -o build/$N.o/$b.o $f & OBJ+=(build/$N.o/$b.o); done; wait
$M/mos-common-clang $B -Os -nostartfiles -T link.ld -Wl,--no-check-sections -Wl,-Map=build/$N.map -o build/$N.elf crt.s $OBJ || exit 1
for j in text data; do $M/llvm-objcopy -O binary -j .$j build/$N.elf build/$N.$j || exit 1; done
python3 -I rom.py build/hw.bin build/$N.text build/$N.data $C/build/${DICT:-NWL23}.snes.lex $C/build/${DICT:-NWL23}.snes.lvs build/$N.sfc
