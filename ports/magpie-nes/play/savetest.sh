#!/bin/zsh
# savetest.sh [CUTS [SEED]]: test/save.c from four positions of the sample game and from nothing
cd "$(dirname "$0")"; cc -O2 -w -o build/save test/save.c || exit 1; export N=${1:-250} S=${2:-1}
(for j in 1 2 3 0; do echo CSW24 $j; done; echo NWL23 x) | xargs -P 2 -L1 zsh -c 'r=build/pos$1.ram; [[ $1 == x ]] && r=; perl -e "alarm 280; exec @ARGV" build/save build/magpie_$0.nes build/magpie_$0.sym build/magpie_$0.fun $S$((#1)) $N $r > build/save_$1.txt 2>&1; echo "$0 $1: $(tail -4 build/save_$1.txt)"'
