#!/bin/zsh
# rb.sh DICT GAMES SEED: robot games on the built ROM
cd "$(dirname "$0")"; perl -e 'alarm shift; exec @ARGV' ${SECS:-600} build/robot_$1 ${ROM:-build/magpie_$1.nes} build/magpie_$1.sym $1 $2 $3 2>&1 | cut -c1-700
