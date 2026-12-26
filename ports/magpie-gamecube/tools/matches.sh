#!/bin/zsh
# matches.sh OUT LEXICON PAIRS SEED MINUTES A B [parts, 4]: match.c on the console's emulator, in parts at once
cd ${0:a:h}/..; t=$(mktemp -d); p=(); n=${8:-4}; k=$(( $3 / n ))
for ((i = 0; i < n; i++)); do python3 tools/mkdisc.py $t/$i.iso build/loader.bin build/matchtest.dol $2.GR=words/$2.GR $2.LV=words/$2.LV $2.WK=words/$2.WK "CFG=$2 $k $(( $4 + i * k )) $5 $6 $7"; nice perl -e 'alarm 20000; exec @ARGV' build/dolphin/Binaries/gcemu $t/$i.iso -v null w END 2000000000 > $t/o$i 2>&1 & p+=($!); done
wait $p; cat $t/o? > $1; rm -r $t; python3 -I tools/tally.py $1
