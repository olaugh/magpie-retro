#!/bin/sh
# SunOS 4.1.4 on QEMU's SPARCstation 5, with media that John supplies.  Nothing is downloaded.
#   sunos.sh install MEDIA.iso    new 2 GB disk, boots the CD; then follow README.md, "Installing"
#   sunos.sh pack                 makes the second disk with ACBot, the word list, test games and GCC 2.7.2's source
#   sunos.sh run                  boots the installed system with the second disk; leave with ctrl-a x
# Files: toolchains/private/sunos; the pack, which holds Cherry's sources, stays in engines/acbot/work/sunos/pack (neither is in Git)
set -e
H=$(cd "$(dirname "$0")" && pwd); P=$(cd $H/../.. && pwd); V=$P/toolchains/private/sunos; K=$P/engines/acbot/work/sunos/pack; mkdir -p $V; DISK=$V/sunos414.qcow2
SD="/iommu@0,10000000/sbus@0,10001000/espdma@5,8400000/esp@5,8800000/sd@3,0"
Q="qemu-system-sparc -machine SS-5 -m 64 -nographic -nic none -drive if=none,id=sys,file=$DISK,format=qcow2 -device scsi-hd,scsi-id=3,drive=sys"
case $1 in
install) [ -e $DISK ] && { echo "$DISK exists; move it away first"; exit 1; }
    shasum -a 256 "$2"; echo "559c8455918029ffdaaf9890caf9f791c3a3604d2f2158793751b770593c0a3c  is the image others have used"
    qemu-img create -f qcow2 $DISK 2G
    exec $Q -drive if=none,id=cd,file="$2",format=raw,readonly=on,media=cdrom -device scsi-cd,scsi-id=6,drive=cd,physical_block_size=512 -prom-env 'auto-boot?=false' ;;
pack) W=$K/files; rm -rf $W; mkdir -p $W/acbot $W/games
    tar xf $P/original/acbot/acbot.tar -C $W/acbot; cp $P/engines/acbot/work/run/acdict $P/engines/acbot/work/run/blacklist $W/acbot/; cp $P/game-records/acbot/*.log2 $W/games/
    ln -sfn $P/emulators/src/sunos/mips-gcc-2.7.2-main $W/gcc-2.7.2
    (cd $W && COPYFILE_DISABLE=1 tar -c -h --format ustar -f $K/pack.tar acbot games gcc-2.7.2); python3 $H/sunlabel.py $K/pack.tar $K/pack.img 1; ls -l $K/pack.img ;;
run) X=; [ -e $K/pack.img ] && X="-drive if=none,id=two,file=$K/pack.img,format=raw -device scsi-hd,scsi-id=1,drive=two"
    exec $Q $X -prom-env "boot-command=boot $SD:a" ;;
*) sed -n 2,6p $0 ;;
esac
