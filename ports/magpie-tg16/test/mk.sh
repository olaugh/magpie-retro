#!/bin/zsh
# test/mk.sh: the engine's banks for both lexica, with a small bank 0 for the tests: build/tb_NWL23.e1 ..
cd "$(dirname "$0")/.."; O=(-D PRES=${PRES:-1280}); for D in ${=DICTS:-NWL23 CSW24}; do for f in gen e2 set tab; do ca65 -D $D $O -I src -l build/${f}_$D.lst -g -o build/${f}_$D.o src/$f.s || exit 1; done; ca65 -D $D $O -I src -o build/tbo_$D.o test/tb.s || exit 1
 sed "s/build\/tb/build\/tb_$D/g" test/tb.cfg > build/tb_$D.cfg; ld65 -C build/tb_$D.cfg -m build/tb_$D.map -Ln build/tb_$D.lbl build/gen_$D.o build/e2_$D.o build/set_$D.o build/tab_$D.o build/tbo_$D.o || exit 1; done; python3 -I tools/zpcheck.py build/*_CSW24.lst
