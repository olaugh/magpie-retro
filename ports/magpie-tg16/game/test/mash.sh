#!/bin/zsh
# game/test/mash.sh [PRESSES]: buttons at random, nine power-ons each in the four builds: nothing may stop, no text may be cut, every picture must be the one its state asks for
cd "$(dirname "$0")/../.."; mkdir -p build/run; k=0
for a in "robot_NWL23 NWL23" "robot_CSW24 CSW24" "robotm_CSW24 CSW24 -mine" "robotm_NWL23 NWL23 -mine"; do set -- ${=a}; perl -e 'alarm 900; exec @ARGV' build/$1 $2 $((k*20)) $((k*20+9)) $3 -mash ${N:-${PRESSES:-3000}} > build/run/mash_$1 2>&1 & k=$((k+1)); done; wait; grep -h -E 'FAIL|press|stopped|stack' build/run/mash_*; [ $(cat build/run/mash_* | grep -c ': 0 FAIL') = 4 ]
