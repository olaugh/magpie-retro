#!/bin/zsh
# timing.sh, or CHECK=1 timing.sh for the test of the assembly against the C, on the consoles.
# timing.sh [ENGINE.c] [FLAGS]: the engine's seconds a turn on each console, in the emulators. NAME=x keeps builds apart
cd "$(dirname "$0")/.."; C=$PWD; E=${1:-$C/engine.c}; N=${NAME:-timing}; R=$C/..; export BOOT=$R/tools-dl/sameboy/build/bin/BootROMs XF="$2 -DGAMES=${GAMES:-6}"
[[ -n $CHECK ]] && { XF+=" -DCHECK -DCHECKL"; N=${NAME:-check}; }
report() { python3 -I -c "
import sys
L=[l for l in sys.stdin.read().split('\n') if l.strip() and l[0] not in 'WM']; s,w,lo,hi=[int(l.split()[0]) for l in L[1:4]]+[int(L[3].split()[1])]; print('%-8s %s: %d searches of an anchor in C and in assembly, %d plays, %d differ %s'%('$1',L[0],s,lo|hi<<16,w,L[4] if w else '')); print('         %s bounds in C and in assembly, %s differ %s'%(L[5].strip(),L[6].strip(),L[7] if L[6].strip()!='0' else '')); print('         %s racks of leaves, %s of them pool-shifted, %s differ %s'%(L[8].strip(),L[9].strip(),L[10].strip(),L[11] if L[10].strip()!='0' else ''))"; }
show() { python3 -I $C/tools/timing.py $1 $2; }
md() { cd $R/magpie-retro/play; mkdir -p build/$N; for o in build/$N/*.o(N); do mv $o $o.last; done; F=(-m68000 -O2 -fno-late-combine-instructions -fno-builtin -ffreestanding -fomit-frame-pointer -I. -I$C -DDICT_NWL23 '-DFASTGEN="fast68.h"' ${=XF}); for f in $E $C/game.c $C/nerf.c $C/sim.c $C/timing.c; do b=${f:t:r}; [[ $f == $E ]] && b=engine; m68k-elf-gcc $F -c -o build/$N/$b.o $f & done; for f in *.s; do m68k-elf-gcc -m68000 -c -o build/$N/$f.o $f & done; wait
  m68k-elf-gcc -m68000 -nostdlib -Wl,--no-warn-rwx-segments -T linker.ld -o build/$N.elf build/$N/*.o -lgcc && m68k-elf-objcopy -O binary build/$N.elf build/$N.bin || return; S=$(m68k-elf-nm build/$N.elf); a(){ echo $S | awk -v n=$1 '$3==n{print substr($1,3)}'; }
  [[ -n $CHECK ]] && { $C/tools/gx build/$N.bin u $(a tm_done) 1 400000 d $(a ck_searches) 1 d $(a ck_wrong) 1 d $(printf %x $((0x$(a ck_plays)+2))) 1 d $(a ck_plays) 1 d $(a ck_first) 6 d $(a ck_shadows) 1 d $(a ck_swrong) 1 d $(a ck_sfirst) 4 d $(a ck_racks) 1 d $(a ck_pools) 1 d $(a ck_rwrong) 1 d $(a ck_rfirst) 5 | python3 -I -c "import sys; L=sys.stdin.read().split(chr(10)); L[3]=L[3].strip()+' '+L[4]; del L[4]; print(chr(10).join(L))" | report genesis; return; }
  $C/tools/gx build/$N.bin u $(a tm_done) 1 400000 d $(a tm_n) 1 l $(a tm_sum) d $(a tm_out) 510 | show genesis; }
sn() { cd $R/magpie-snes/play; [[ -e build/$N.sfc ]] && mv build/$N.sfc build/$N.last; ./mk.sh $N lex.c $C/timing.c $E $C/game.c $C/nerf.c $C/sim.c 2>&1 | grep -iE "error|code"; [[ -e build/$N.sfc ]] || { echo 'snes: did not build'; return 1; }; a(){ awk -v n=$1 '$5==n{print $1;exit}' build/$N.map; }
  [[ -n $CHECK ]] && { $C/tools/sx build/$N.sfc u $(a tm_done) 1 400000 d $(a ck_searches) 1 d $(a ck_wrong) 1 d $(a ck_plays) 2 d $(a ck_first) 6 d $(a ck_shadows) 1 d $(a ck_swrong) 1 d $(a ck_sfirst) 4 d $(a ck_racks) 1 d $(a ck_pools) 1 d $(a ck_rwrong) 1 d $(a ck_rfirst) 5 | report snes; return; }
  $C/tools/sx build/$N.sfc u $(a tm_done) 1 200000 d $(a tm_n) 1 d $(a tm_sum) 2 d $(a tm_out) 510 | grep -v ^Map | show snes; }
# the search and the leaves in builds of their own: with both ways of both the engine is too big for its bank
gbcheck() { for k in S L; do ( [[ $k == S ]] && XF=${XF/ -DCHECKL/} || XF=${XF/ -DCHECK /' '}; n=$N$k; [[ -e build/$n.gb ]] && mv build/$n.gb build/$n.last; ./mk.sh $n x "0:tmain.c 0:lex.c 1:$E 2:$C/game.c 4:$C/nerf.c 4:$C/sim.c 2:$C/timing.c" 2>&1 | grep -iE "error|undefined|failed|overflow|exceed"
    a(){ grep -E "^DEF _$1 " build/$n.tmp.noi | sed 's/.*0x//'; }; [[ $((0x$(grep "DEF l__CODE_1 " build/$n.tmp.noi | sed 's/.*0x//'))) -le 16384 ]] || echo "$n: too big for its bank"
    if [[ $k == S ]]; then X=(d $(a ck_searches) 1 d $(a ck_wrong) 1 d $(a ck_plays) 2 d $(a ck_first) 6 d $(a ck_shadows) 1 d $(a ck_swrong) 1 d $(a ck_sfirst) 4); else X=(d $(a ck_racks) 1 d $(a ck_pools) 1 d $(a ck_rwrong) 1 d $(a ck_rfirst) 5); fi
    $C/tools/gbx build/$n.gb cgb f 60 u $(a tm_done) 1 400000 $X > build/$n.out ) & done; wait; cat build/${N}S.out <(grep -v until build/${N}L.out) | report gameboy; }
gb() { cd $R/magpie-gameboy/play; [[ -n $CHECK ]] && { gbcheck; return; }; [[ -e build/$N.gb ]] && mv build/$N.gb build/$N.last; ./mk.sh $N x "0:tmain.c 0:lex.c 1:$E 2:$C/game.c 4:$C/nerf.c 4:$C/sim.c 2:$C/timing.c" 2>&1 | grep -iE "error|undefined|failed|overflow|exceed"; [[ -e build/$N.gb ]] || { echo 'gameboy: did not build'; return 1; }; a(){ grep -E "^DEF _$1 " build/$N.tmp.noi | sed 's/.*0x//'; }
  for m in cgb dmg; do $C/tools/gbx build/$N.gb $m f 400 u $(a tm_done) 1 400000 d $(a tm_n) 1 d $(a tm_sum) 2 d $(a tm_out) 510 | show $m & done; wait; }
for t in ${=ON:-md sn gb}; do $t & done; wait
