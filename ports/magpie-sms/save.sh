#!/bin/zsh
# save.sh: cartridge RAM over a reset, Pause and START, on both emulators
cd "$(dirname "$0")"; B=../tools-dl/gbdk/gbdk/bin
for t in sms gg; do O=build/save/$t; mkdir -p $O; F=(-mz80 --std-sdcc99 -I src); g=(); [[ $t == gg ]] && F+=(-DGG) && g=(-gg)
cp src/crt0.s $O/crt0.asm; (cd $O; ../../../$B/sdasz80 -plosgff crt0.rel crt0.asm); $B/sdcc $F -c -o $O/save.rel src/demo/save.c; $B/sdcc -mz80 --no-std-crt0 --code-loc 0x0200 --data-loc 0xC040 -o $O/save.ihx $O/crt0.rel $O/save.rel; python3 -I tools/mkplain.py $O/save.ihx build/save/save.$t $t; python3 -I tools/pad.py build/save/save.$t ${SIZE:-131072}   # at 32 KB Genesis Plus GX takes it for a cartridge without a mapper, and there is no RAM
for e in gpgx gear; do echo "$t $e: starts, wrong, menu key, buttons"; build/$e build/save/save.$t $g f 300 b C000 5 v f 300 k S 5 k 1 5 k 2 5 k U 5 k D 5 k L 5 k R 5 b C000 5 2>&1 | grep -E "^([0-9a-f]{2} ){5}$"; done; done
