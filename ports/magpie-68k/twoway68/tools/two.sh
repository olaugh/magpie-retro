# two.sh NAME DICT GRAPH "FLAGS" "r68 options" POS: the two-way search on r68. LEAF5=1: whole leaves. The graph ends at MEM KB - 8, the leaves lie before it, the positions before them
cd /private/tmp/claude-501/twoway68/w; E=/Users/john/sources/dec24-consoles/magpie-68k/twoway68; N=$1; d=$2; O=b_$N; mkdir -p $O; M=${MEM:-2048}; L=${LEAF5:-0}; [[ $L = 1 ]] && LF=C/build/$d.gen.lvs LO=0 || LF=$d.lv4 LO=10
z() { stat -f %z $1 }; GA=$(( (M*1024 - 8192 - $(z $3)) & ~255 )); LA=$(( (GA - $(z $LF)) & ~255 )); PA=$(( (LA - $(z $6)) & ~255 )); h() { printf %x $1 }
F="-m68000 -O2 -fno-builtin -ffreestanding -fomit-frame-pointer -DDICT_$d -w -DTWO -DASM68 -DPRES=${PRES:-5400} -I$E/src -IC -DGRAPHAT=0x$(h $GA) -DLVSAT=0x$(h $LA) -DPOSAT=0x$(h $PA) -DLEAF5=$L -DLVOFF=$LO $4"
python3 -I $E/tools/patch.py C/engine.c $O/engine2.c || exit 1
for f in $O/engine2.c C/game.c C/nerf.c $E/test/bench2.c ${SIM:-$E/test/stub.c}; do m68k-elf-gcc ${=F} -c -o $O/${f:t:r}.o $f || exit 1; done
for f in $E/test/start.s $E/src/*.s(N); do m68k-elf-gcc -m68000 -Wa,--defsym,PRES=${PRES:-5400} -c -o $O/${f:t:r}.o $f || exit 1; done
m68k-elf-gcc -m68000 -nostdlib -Wl,--no-warn-rwx-segments -T $E/test/bench.ld -o $O/p.elf $O/*.o -lgcc && m68k-elf-objcopy -O binary $O/p.elf $O/p.bin && m68k-elf-nm -n $O/p.elf > $O/p.sym
echo "$N: $(m68k-elf-size $O/p.elf | tail -1 | awk '{print "code and data",$1+$2,"bss",$3}'), ends at $(awk '/ _end$/{print $1}' $O/p.sym); positions $(h $PA) leaves $(h $LA) graph $(h $GA)"
./r68 ${=5} $O/p.bin $3@$(h $GA) $LF@$(h $LA) $6@$(h $PA) > $O/out; tail -${TAIL:-0} $O/out; python3 -I $E/test/stats.py $N freq_$d.txt < $O/out
