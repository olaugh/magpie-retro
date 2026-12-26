#!/bin/sh
# run.sh BOOT(a|c) [FLOPPY]: MS-DOS 6.22 and Windows 3.11, no window, WITHOUT ANY NETWORK CARD; monitor on ./mon
cd "$(dirname "$0")"; rm -f mon qmp
exec nice -n 5 qemu-system-i386 -name win311 -M pc-i440fx-10.0,hpet=off -accel tcg -cpu pentium -m 32 -smp 1 -rtc base=localtime -nic none -vga none -device cirrus-vga -device sb16,audiodev=a -audiodev wav,id=a,path=/dev/null \
 -drive file=dos.qcow2,if=ide,index=0,media=disk -drive file="${2:-x/DOS622/DISK1.IMG}",if=floppy,index=0,format=raw,readonly=on,id=fd -boot $1 -display none -monitor unix:mon,server,nowait -qmp unix:qmp,server,nowait
