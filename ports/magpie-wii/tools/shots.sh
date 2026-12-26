#!/bin/bash
# shots.sh PROGRAM.dol OUTDIR [-43] script..: runs the script and makes every OUTDIR/N.ppm that it takes (s N) into a picture as the television shows it
cd "$(dirname "$0")/.."; P=$1; O=$2; shift 2; mkdir -p "$O"; F=; N=(); [ "$1" = -43 ] && F=43; a=(); while [ $# -gt 0 ]; do if [ "$1" = s ]; then a+=(s "$O/$2.ppm"); N+=("$2"); shift 2; else a+=("$1"); shift; fi; done
perl -e 'alarm shift; exec @ARGV' ${T:-110} build/dolphin/Binaries/wiiemu $P "${a[@]}"; for n in "${N[@]}"; do python3 tools/tv.py "$O/$n.ppm" "$O/$n.png" $F ${S:-1}; done
