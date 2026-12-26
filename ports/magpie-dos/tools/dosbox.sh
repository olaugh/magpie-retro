#!/bin/bash
# Runs commands in DOSBox-X without a window: tools/dosbox.sh DIR MACHINE SECONDS COMMAND...
# DIR becomes C:. MACHINE: cga, hercules, ega, svga_s3, vgaonly ... The guest's time limit is SECONDS.
d=$1; m=$2; t=$3; shift 3; a=(); for c in "$@"; do a+=(-c "$c"); done
cd "$d" && SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy exec dosbox-x -defaultconf -nopromptfolder -nogui -nomenu -fastlaunch -exit -time-limit "$t" -machine "$m" \
  -set "sdl output=surface" -set "dosbox quit warning=false" -set "cpu cycles=${CYCLES:-max}" -set "cpu core=${CORE:-normal}" -set "dosbox captures=$d" -set "dosbox memsize=16" \
  -c "mount c \"$d\"" -c "c:" "${a[@]}" -c "exit" >"$d/dosbox.log" 2>&1
