# Source this. Open Watcom's cross tools, nasm, mtools, 86Box. Everything written goes to $W5150.
P5=/Users/john/sources/dec24-consoles/magpie-dos/pc5150
W5150=${W5150:-/private/tmp/claude-501/dossnap/work/pc}
WATCOM=/Users/john/sources/dec24-consoles/tools-dl/watcom/ow; export WATCOM INCLUDE=$WATCOM/h PATH=$WATCOM/armo64:$PATH
KERNEL=/Users/john/sources/dec24-consoles/tools-dl/freedos8086/k/bin/kernel.sys
BOOTSEC=$P5/tools/fat12.bin   # FreeDOS kernel 2046 boot sector, FAT12, as sys.com would write it
export MTOOLS_SKIP_CHECK=1
