#!/bin/zsh
# egrun.sh LEXICON BAG NODES OUT: egtest on work/pos_LEXICON_BAG.txt in four parts at once
cd ${0:a:h}/..; export DATA=words/; t=$(mktemp -d); p=()
for i in 0 1 2 3; do awk "NR%4==$i" work/pos_$1_$2.txt > $t/p$i; nice build/egtest $1 $t/p$i $3 > $t/o$i & p+=($!); done
wait $p; cat $t/o? | sort -n > $4; rm -r $t
