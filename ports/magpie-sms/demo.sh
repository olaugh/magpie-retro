#!/bin/zsh
# demo.sh: the screens. build/demo/demo.sms and demo.gg
cd "$(dirname "$0")"; B=../tools-dl/gbdk/gbdk/bin; mkdir -p build/demo
for t in sms gg; do (O=build/demo/$t; mkdir -p $O; F=(-mz80 --std-sdcc99 --disable-warning 85 --disable-warning 110 -I src -I ../common -I ../samplepos --opt-code-speed --max-allocs-per-node 3000); [[ $t == gg ]] && F+=(-DGG); R=()
cp src/crt0.s $O/crt0.asm; (cd $O; ../../../$B/sdasz80 -plosgff crt0.rel crt0.asm) || exit 1; R=($O/crt0.rel)
for f in src/demo/demo.c ../common/font.c ../common/tilefont.c ../common/rackfont11.c; do r=$O/$(basename $f .c).rel; $B/sdcc $F -c -o $r $f || exit 1; R+=($r); done
$B/sdcc -mz80 --no-std-crt0 --code-loc 0x0200 --data-loc 0xC040 -L ../tools-dl/gbdk/gbdk/lib/z80 -lz80.lib -o $O/demo.ihx $R || exit 1
python3 -I tools/areas.py $O/demo.rel; python3 -I tools/mkplain.py $O/demo.ihx build/demo/demo.$t $t) & done; wait
