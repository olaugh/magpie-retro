#!/bin/zsh
# test/run.sh NAME DICT "compiler flags" "r68 flags" [POSITIONS]: a test on the emulated machine; what it prints goes to $W/b_NAME/out
#   ENGINE=engine: the other engine, to compare. KB=1024: memory ends there, with 8 KB of stack, 126,976 bytes of screen and system that nobody may touch, and below them the engine's memory:
#   SZ bytes, unless given what the ST's program has free with that much memory (the rest of the program is then counted as large as the ST's); MA, MB, SB: block one elsewhere, block two and its size
#   T=another test than times.c, SIM=sim.c in the place of stub.c, XTRA=more files, LVF=the leaves, ARGS2, FILES: other files for r68
set -e; E=${0:A:h:h}; M=${E:h}; C=${COMMON:-$M/../common}; C=${C:A}; W=${W:-$E/build}; N=$1; d=$2; O=$W/b_$N; mkdir -p $O; rm -f $O/*.o(N); cd $W
X=${ENGINE:-engine2}; A=$M/$X; B=""; [ $X = engine ] && B=-DBASE; TB=${TAB:-$M/engine/build}
KB=${KB:-1024}; TOP=$((KB*1024)); G0=$((TOP-8192-126976)); G1=$((TOP-8192))
D0=743856; [ $X = engine2 ] && D0=742448        # what the ST port of 24 December, 20:50, has after its screen; engine2 is 1.4 KB larger
SZ=${SZ:-$((D0+(KB-1024)*1024))}; MA=${MA:-$(( (G0-SZ) & ~1 ))}; h() { printf 0x%x $1; }
F="-m68000 -O2 -fno-late-combine-instructions -fno-builtin -ffreestanding -fomit-frame-pointer -w -DASM68 -DCLOCKS -DDICT_$d -I$A/src -I$C -I$E/test $B -DMEMA=$(h $MA) -DSIZEA=$SZ -DMEMB=${MB:-0} -DSIZEB=${SB:-0} $3"
python3 -I $A/tools/patch.py $C/engine.c $O/engine68.c
L="$O/engine68.c $A/src/open68.c $C/game.c $C/nerf.c ${T:-$E/test/times.c} ${SIM:-$E/test/stub.c} $XTRA"
# engine2 with its Makefile's options. OPTE: others for engine68.c (the Amiga's own Makefile has -O2)
for f in $=L; do o=""; [ $X = engine2 ] && case ${f:t} in engine68.c) o=${OPTE:--O1};; game.c|sim.c|nerf.c|open68.c) o=-Os;; esac; m68k-elf-gcc $=F $=o -c -o $O/${f:t:r}.o $f; done
for f in $E/test/start.s $A/src/*.s; do m68k-elf-gcc -m68000 -c -o $O/${f:t:r}_s.o $f; done
m68k-elf-gcc -m68000 -nostdlib -Wl,--no-warn-rwx-segments -T $E/test/bench.ld -o $O/p.elf $O/start_s.o $(ls $O/*.o | grep -v start_s) -lgcc
m68k-elf-objcopy -O binary $O/p.elf $O/p.bin; m68k-elf-nm -n $O/p.elf > $O/p.sym; END=$((0x$(awk '/ _end$/{print $1}' $O/p.sym))); [ $END -le $MA ] || { echo "the program ends at $END, its memory begins at $MA"; exit 1; }
P=${5:-$W/$d/$d.pos}; [ -e $P ] || P=/dev/null        # only times.c reads them; make bench makes them
nice $W/r68 -m $KB $=4 -g $(printf %x $G0)-$(printf %x $G1) -d $TB/$d/$d.d68 -d ${LVF:-$TB/$d/$d.lv4} ${=ARGS2:--d $C/build/$d.wk -d $P} $O/p.bin $=FILES > $O/out || { echo "$N: exit $?"; tail -2 $O/out; exit 1; }
