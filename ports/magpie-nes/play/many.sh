#!/bin/zsh
# many.sh DICT FROM TO: one robot game a seed, two at a time; what is not usual, and the sums
cd "$(dirname "$0")"; mkdir -p build/log; seq $2 $3 | xargs -P ${P:-2} -I{} zsh -c "./rb.sh $1 1 {} > build/log/$1.{}${TAG}.txt; echo exit \${pipestatus[1]} >> build/log/$1.{}${TAG}.txt"
for s in $(seq $2 $3); do f=build/log/$1.$s$TAG.txt; echo "$1 $s: $(grep -hE "wrong\. |WRONG|^turn|LOST|stuck|stopped:|too long|after turn|grade of|cut by|least|grades|stack|minutes in|minutes," $f | tr '\n' ' ' | sed 's/level [0-9]*, //; s/MAGPIE.s turns took/|/')"; done
