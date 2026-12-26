#!/bin/bash
# Run a .bat on FreeDOS in a headless QEMU with 192 MB and the p5mem plugin.
#   run_qemu.sh [-d file_for_D:]... <name> <run.bat> [file for C: ...] -- [cfg=...]...
# Writes $WORK/<name>.trace (by instruction), <name>.win (by window), <name>.map
# (page tables), <name>.txt (OUT.TXT).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; source "$here/env.sh"
RAM=${RAM:-192}
while [ "${1:-}" = "-d" ]; do mcopy -o -i "$WORK/d.img@@32256" "$2" "::/$(basename "$2" | tr a-z A-Z)"; shift 2; done
name=$1; bat=$2; shift 2
img="$WORK/$name.c.img"; cp "$WORK/c.img" "$img"; P="$img@@32256"
sed 's/\r*$/\r/' "$bat" > "$WORK/$name.run.bat"
mcopy -o -i "$P" "$WORK/$name.run.bat" ::/RUN.BAT
while [ $# -gt 0 ] && [ "$1" != "--" ]; do mcopy -o -i "$P" "$1" "::/$(basename "$1" | tr a-z A-Z)"; shift; done
[ $# -gt 0 ] && shift
args="$WORK/bin/p5mem.dylib,out=$WORK/$name.trace,win=$WORK/$name.win,map=$WORK/$name.map"
for c in "$@"; do args="$args,$c"; done
s=$(date +%s)
qemu-system-i386 -M pc -cpu pentium,+mmx -m "$RAM" -display none -no-reboot -monitor none -serial none \
  -drive file="$img",format=raw,if=ide,index=0 -drive file="$WORK/d.img",format=raw,if=ide,index=1,snapshot=on \
  -plugin "$args" 2>"$WORK/$name.err" || cat "$WORK/$name.err" >&2
echo "run_qemu: $(( $(date +%s) - s )) s" >&2
mtype -i "$P" ::/OUT.TXT | tr -d "\r" > "$WORK/$name.txt" || { rm -f "$img"; exit 1; }
rm -f "$img"
cat "$WORK/$name.txt"
