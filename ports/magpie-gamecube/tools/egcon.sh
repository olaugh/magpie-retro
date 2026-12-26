#!/bin/zsh
# egcon.sh LEXICON POSITIONS MILLISECONDS OUT [TT_KB LISTS_KB]: the endgames on the console's emulator, in four parts at once
cd ${0:a:h}/..; t=$(mktemp -d); p=()
for i in 0 1 2 3; do awk "NR%4==$i" $2 > $t/p$i; python3 tools/mkdisc.py $t/$i.iso build/loader.bin build/egbench.dol $1.GR=words/$1.GR $1.LV=words/$1.LV $1.WK=words/$1.WK POS=$t/p$i "CFG=$1 $3 ${5:-4096} ${6:-4096}"; nice perl -e 'alarm 3000; exec @ARGV' build/dolphin/Binaries/gcemu $t/$i.iso -v null w END 100000000 > $t/o$i 2>&1 & p+=($!); done
wait $p; cat $t/o? > $4; rm -r $t
