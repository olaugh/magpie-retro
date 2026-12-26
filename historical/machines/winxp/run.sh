#!/bin/sh
# run.sh BOOT [CDIMAGE]: the Windows XP machine without a window and WITHOUT ANY NETWORK CARD; monitor on ./mon
cd "$(dirname "$0")"; rm -f mon qmp
exec nice -n 1 qemu-system-i386 -name winxp -M pc-i440fx-10.0 -accel tcg,tb-size=512 -cpu qemu32 -m ${MEM:-1024} -smp 1 -rtc base=localtime -nic none -vga none -device cirrus-vga ${SOUND--device ES1370,audiodev=a -audiodev none,id=a} \
 -drive file=xp.qcow2,if=ide,index=0,media=disk,cache=writeback -drive file="${2:-xp.iso}",if=ide,index=2,media=cdrom,readonly=on,id=cd -device piix3-usb-uhci -device usb-tablet -boot $1 ${LOAD:+-loadvm $LOAD} -display none -monitor unix:mon,server,nowait -qmp unix:qmp,server,nowait
