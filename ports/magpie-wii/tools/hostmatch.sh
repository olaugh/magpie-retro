#!/bin/zsh
# hostmatch.sh OUT LEXICON PAIRS SEED MINUTES A B [parts, 4]: match.c on the Mac, on a clock that runs as much faster as the console is slower: 20 times for the simulation, 28 for the solvers, with four
# programs at once on this Mac. Measured on the same work (iterations a second in the same games, the time of the same endgames); the console on this clock is 6% slower than Dolphin says, for the memory waits. See DESIGN.md, The opponent
cd ${0:a:h}/..; t=$(mktemp -d); p=(); n=${8:-4}; k=$(( $3 / n )); export DATA=words/ CLOCK_SCALE=${SCALE:-20 28}
for ((i = 0; i < n; i++)); do nice build/match $2 $k $(( $4 + i * k )) $5 $6 $7 > $t/o$i 2>&1 & p+=($!); done
wait $p; cat $t/o? > $1; rm -r $t; python3 -I tools/tally.py $1
