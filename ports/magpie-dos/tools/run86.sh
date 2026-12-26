#!/bin/bash
# Runs a batch file in 86Box's Pentium MMX 233 (a copy of dec18-mmxchess's machine in $WORK/vm): tools/run86.sh SECONDS RUN.BAT OUTDIR FILE...
# The files go to C:\, the machine powers off by itself, then every C:\*.OUT comes back to OUTDIR. The window stays hidden, in the background.
. "$(dirname "$0")/env.sh"; t=$1; bat=$2; out=$3; shift 3; VM=$WORK/vm; P=$VM/dos.img@@32256
mdel -i $P '::/*.OUT' 2>/dev/null; sed 's/\r*$/\r/' "$bat" > $VM/RUN.BAT; mcopy -o -i $P $VM/RUN.BAT ::/RUN.BAT || exit 1
for f in "$@"; do mcopy -o -i $P "$f" "::/$(basename "$f" | tr a-z A-Z)" || exit 1; done
open -g -j -n -a "$BOX86" --args -N -P "$VM" -L "$VM/86box.log" "$VM/86box.cfg"
# (the process seen first is not always the one that runs the machine: wait until none has been seen for 3 seconds)
s=$(date +%s); seen=$s; pids() { pgrep -f "86Box -N -P $VM "; }
while [ $(( $(date +%s) - seen )) -lt 3 ]; do sleep .5; [ -n "$(pids)" ] && seen=$(date +%s); [ $(( $(date +%s) - s )) -ge $t ] && { echo "run86: stopped after $t s"; kill $(pids); sleep 1; kill -9 $(pids) 2>/dev/null; break; }; done
echo "run86: $(( $(date +%s) - s )) s"; mcopy -n -o -i $P '::/*.OUT' "$out/" 
