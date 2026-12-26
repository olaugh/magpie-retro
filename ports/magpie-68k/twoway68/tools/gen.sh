# gen.sh NAME DICT "r68 options" POS: for reference, the consoles' engine with the Genesis assembly and the two-way graph (GADDAG) of 3.4 or 4.4 MB: 8 MB of memory
cd /private/tmp/claude-501/twoway68/w; E=/Users/john/sources/dec24-consoles/magpie-68k/twoway68; R=/Users/john/sources/dec24-consoles/magpie-retro/play; N=$1; d=$2; O=b_$N; mkdir -p $O
F="-m68000 -O2 -fno-builtin -ffreestanding -fomit-frame-pointer -DDICT_$d -w -I$R -IC -DCONSOLE -DFASTGEN=\"fast68.h\" -DPOSAT=0x680000 -DGRAPHAT=0x20000 -DLVSAT=0x600000 $5"
for f in C/engine.c C/game.c C/nerf.c $E/test/bench2.c ${SIM:-$E/test/stub.c}; do m68k-elf-gcc ${=F} -c -o $O/${f:t:r}.o $f || exit 1; done
for f in $E/test/start.s $R/leaves68.s $R/gen68k.s $R/shadow68.s; do m68k-elf-gcc -m68000 -c -o $O/${f:t:r}.o $f || exit 1; done
m68k-elf-gcc -m68000 -nostdlib -Wl,--no-warn-rwx-segments,--defsym,leaves=0x600000,--defsym,wknow=0x700000 -T $E/test/bench.ld -o $O/p.elf $O/*.o -lgcc && m68k-elf-objcopy -O binary $O/p.elf $O/p.bin && m68k-elf-nm -n $O/p.elf > $O/p.sym
echo "$N: $(m68k-elf-size $O/p.elf | tail -1 | awk '{print "code and data",$1+$2,"bss",$3}'), ends at $(awk '/ _end$/{print $1}' $O/p.sym)"
./r68 ${=3} $O/p.bin C/build/$d.gen.lex@20000 C/build/$d.gen.lvs@600000 $4@680000 > $O/out; python3 -I $E/test/stats.py $N freq_$d.txt < $O/out
