#!/bin/bash
# Makes $WORK/vm for tools/run86.sh: a copy of dec18-mmxchess's Pentium MMX 233 with 192 MB of RAM and a 541 MB disk (FAT16, 1100 cylinders, 16 KB clusters).
# The small disk's files, boot record and boot sector are copied; the image is sparse. BOARD=tx97 (default) is the board copied, whose 430TX caches 64 MB.
. "$(dirname "$0")/env.sh"; VM=$WORK/vm; S=$CHESS/vm; mkdir -p $VM/nvr $VM/files; cp $S/nvr/* $VM/nvr/; I=$VM/dos.img; CYL=1100
rm -f $I; dd if=/dev/zero of=$I bs=516096 count=0 seek=$CYL 2>/dev/null
dd if=$S/dos.img of=$I bs=440 count=1 conv=notrunc 2>/dev/null; dd if=$S/dos.img of=$VM/boot.bin bs=512 skip=63 count=1 2>/dev/null
python3 -I - $I $CYL <<'P'
import sys,struct
f=open(sys.argv[1],'r+b'); n=int(sys.argv[2])*1008-63
f.seek(446); f.write(struct.pack('<BBBBBBBBII',0x80,1,1,0,0x0E,254,255,255,63,n)+bytes(48)+b'\x55\xaa')
P
mformat -i $I@@32256 -T $((CYL*1008-63)) -h 255 -s 63 -H 63 -c 32 -r 32 -v MAGPIE -B $VM/boot.bin :: || exit 1
mcopy -s -n -Q -i $S/dos.img@@32256 '::*' $VM/files/ && mcopy -n -Q -i $I@@32256 $(ls -d $VM/files/KERNEL.SYS $VM/files/kernel.sys 2>/dev/null | head -1) ::/KERNEL.SYS
mcopy -s -o -Q -i $I@@32256 $VM/files/* ::/ ; mcopy -o -i $I@@32256 $CWSDPMI ::/CWSDPMI.EXE
sed "s/^mem_size.*/mem_size = 196608/; s/^hdd_01_parameters.*/hdd_01_parameters = 63, 16, $CYL, 0, ide/; s/^hdd_01_fn.*/hdd_01_fn = dos.img/; s/^machine = .*/machine = ${BOARD:-tx97}/" $S/86box.cfg > $VM/86box.cfg
mdir -i $I@@32256 ::
