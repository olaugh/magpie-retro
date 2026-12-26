#!/bin/zsh
# size.sh: every file of common/ compiled for the Z80, one size line each: what the whole program would take (calls counted as near ones, 3 bytes; a far one takes 8)
cd "$(dirname "$0")"; B=../tools-dl/gbdk/gbdk/bin; O=build/size; D=CSW24/bench
grep -v "^#define PHASE" build/CSW24/bench/banks.h > $O/banks.h
F=(-mz80 --std-sdcc99 --disable-warning 84 --disable-warning 85 --disable-warning 110 -I src -I src/gg -I ../common -I $O -DDICT_CSW24 -DASM86 -DDAWG -DLEAVES4 -DMAXTOP=16 -DNARROW -DGG -DCLOCKS --include banks.h --opt-code-size --max-allocs-per-node ${ALLOCS:-1000})
one() { r=$O/$(basename $1 .c); ../tools-dl/gbdk/gbdk/bin/sdcc $=F -S -o $r.asm $1 > $r.err 2>&1; (cd $O; ../../$B/sdasz80 -plosgff $(basename $r).rel $(basename $r).asm >> $(basename $r).err 2>&1); [[ -s $r.rel ]] && python3 -I tools/areas.py $r.rel || { echo "$1 failed"; grep -m3 -i error $r.err; } }
C=(app big font game hint keep nerf panel rackfont11 review sim tilefont)
i=0; for c in $C; do one ../common/$c.c & (( ++i % 2 )) || wait; done; wait
