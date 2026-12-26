#!/bin/zsh
# game/test/run.sh [N] [FIRST]: N games a process from game FIRST on, four processes: both dictionaries, and the owner's version; build/robot.out. 12 games each take about half a minute
cd "$(dirname "$0")/../.."; N=${1:-12}; F=${2:-0}; mkdir -p build/run; rm -f build/run/*.txt(N); k=0
for a in "robot_NWL23 NWL23" "robot_CSW24 CSW24" "robotm_NWL23 NWL23 -mine" "robotm_CSW24 CSW24 -mine"; do set -- ${=a}; perl -e 'alarm 900; exec @ARGV' nice build/$1 $2 $((F+k*1000)) $((F+k*1000+N)) $3 -v > build/run/$1.txt 2>&1 & k=$((k+1)); done; wait; cat build/run/*.txt | grep -v '^game' | tee build/robot.out; [ $(grep -c ': 0 FAIL' build/robot.out) = 4 ]
