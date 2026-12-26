#!/bin/bash
# many.sh A B LEXICON RULE PAIRS JOBS [TAG]: one match split over JOBS processes; sums the results (points as mean and standard error over pairs)
cd "$(dirname "$0")"; T=$(mktemp -d); for i in $(seq 1 $6); do nice python3 players.py $1 $2 $3 $4 $5 "${7:-s}$i" > $T/$i 2>&1 & done; wait
grep -h ' - .*points a game' $T/* | perl -ne '/: ([\d.]+) of (\d+), ([-+.\d]+) \+- ([\d.]+) points.*average (\d+) - (\d+)/ or next; $w+=$1;$n+=$2;$k++;$d+=$3;$v+=$4**2;$a+=$5;$b+=$6; END{printf "%s of %d games (%.2f%%), %+.2f +- %.2f points a game, average %.1f - %.1f\n",$w,$n,100*$w/$n,$d/$k,sqrt($v)/$k,$a/$k,$b/$k if $k}'
echo "processes that ended without a result: $(grep -L 'points a game' $T/* | wc -l)"; grep -h 'forfeits: [1-9]' -A3 $T/* | cut -c1-260 | head -${SHOW:-6}
grep -h 'passes\|exchanges\|bingos' $T/* | perl -ne 's/^\s+//; ($n,$r)=/^(.*?) ((?:passes|exchanges|bingos|misses|good|phonies|bonus|lost|challenges|[a-z]+) \d.*)/ or next; while($r=~/([a-z ]+?) (\d+)/g){$s{$n}{$1}+=$2} END{for $n(sort keys %s){print "   $n: ",join(", ",map{"$_ $s{$n}{$_}"}sort keys %{$s{$n}}),"\n"}}'
