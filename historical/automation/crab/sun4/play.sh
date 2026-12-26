#!/bin/sh
# Play the Sun-4 build of Crab in this terminal (80x24 or larger).
# usage: play.sh ss5|sunrun [web2|words|thomas-before|thomas-after] [crab's switches, e.g. -s 1989]
# ss5: the emulated SPARCstation 5 boots straight into Crab; "+" and "n" end it and halt the machine (Control-A x to stop QEMU).
# sunrun: the same SPARC program in the interpreter of toolchains/sunos.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); M=${1:-ss5}; N=${2:-web2}; [ $# -gt 1 ] && shift 2 || shift $#
if [ $M = sunrun ]; then export TERM=vt100 TERMCAP=$R/engines/acbot/sunos/termcap; exec $R/emulators/build/sunos/sunrun $R/emulators/build/crab/sun4/$N/crab "$@"; fi
I=$(mktemp -d)/crab-ss5.img; Y=$(stty -g 2>/dev/null); trap 'rm -rf "$(dirname "$I")"; [ -n "$Y" ] && stty "$Y"' EXIT
$H/image.sh $I "run /crab - /crab/$N/crab $*" >/dev/null 2>&1
[ -n "$Y" ] && stty -onlcr       # QEMU leaves it on; curses in raw mode sends a bare line feed to go down
qemu-system-sparc -machine SS-5 -m 128 -nographic -monitor none -nic none -no-reboot -kernel $R/emulators/build/sunos/netbsd-MUSEUM -drive if=none,id=r,format=raw,file=$I -device scsi-hd,scsi-id=3,drive=r
