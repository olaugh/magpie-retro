#!/bin/zsh
# run.sh: everything TWOWAY.md reports, into results.txt. Two processes, some 5 minutes. mkdawg4 (3 byte graphs) and loops.sh are apart
P=${0:a:h}; O=${O:-/private/tmp/claude-501/twodawg}; X="-DPRES=21600" N=twoway_big zsh $P/build.sh $O >/dev/null && zsh $P/build.sh $O || exit 1
cd $O; for l in 6 7 8 9; do ./mkgraph $P/../../tools-dl/nerf/CSW24_wordfeats.csv b$l.g b $l; done; ./twoway_big . train 100000 104000 300 /dev/null || exit 1
(for b in twoway twoway_big; do ./$b . run 200000 207000 150 fa_$b.out; done; for l in 6 8; do ./twoway . run 200000 202000 100 sh_$l.out b$l.g $l; done) &
(for b in twoway twoway_big; do ./$b . run 300000 307000 150 fb_$b.out; done; for l in 7 9; do ./twoway . run 200000 202000 100 sh_$l.out b$l.g $l; done) &
wait; { echo "LEVEL TABLES OF 5400 ENTRIES"; python3 -B $P/tables.py fa_twoway.out fb_twoway.out; echo "\nLEVEL TABLES OF 21600 ENTRIES"; python3 -B $P/tables.py fa_twoway_big.out fb_twoway_big.out; for l in 6 7 8 9; do echo "\nBACKWARD GRAPH OF WORDS TO $l LETTERS, 5400 ENTRIES"; python3 -B $P/tables.py sh_$l.out | grep -E 'Kclk|bounds'; done; } > $P/results.txt
