#!/bin/sh
# How often does the 1989 variant (before the change) keep EIRST by a pass with an empty bag, and could it have played?
# usage: eirst.sh [GAMES]    seeds from 1, dealt as the program itself deals (option ui). Needs toolchains/crab-host/build-all.sh
R=$(cd "$(dirname "$0")/../.." && pwd); B=$R/emulators/build/crab/host; N=$((${1:-100000}/4)); W=$(mktemp -d)
for i in 0 1 2 3; do ( nice $B/thomas-before/movetest $N $((i*N+1)) ui 2>/dev/null |
    awk '/^g/{split($1,a," "); if($1!=g){if(k)printf "%s",b; b="";k=0;g=$1}} / EIRST pass-empty-bag/{k=1} /^g.* t/{b=b $0 "\n"} END{if(k)printf "%s",b}' > $W/$i
    nice $B/brute $R/engines/crab/dictionaries/web2-2to15.txt pass < $W/$i > $W/o$i ) & done; wait
echo "games $((4*N)), with a pass holding EIRST and an empty bag: $(cat $W/[0-3] | grep ' EIRST pass-empty-bag' | cut -d' ' -f1 | sort -u | wc -l | tr -d ' ')"
echo "of these, games where a word could have been played at such a pass: $(cat $W/o[0-3] | grep ' EIRST pass-empty-bag.*| best [1-9]' | cut -d' ' -f1 | sort -u | wc -l | tr -d ' ')"
cat $W/o[0-3] | grep ' EIRST pass-empty-bag.*| best [1-9]'; [ -n "$KEEP" ] && cat $W/[0-3] > "$KEEP"; rm -rf $W
