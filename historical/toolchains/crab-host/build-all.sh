#!/bin/sh
# The four host reference builds that the tests compare with, and the independent move checker (modern code).
# Result: emulators/build/crab/host/{web2,words,thomas-before,thomas-after,brute}
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../.." && pwd); O=$R/emulators/build/crab/host; E=$R/engines/crab; W=$E/dictionaries
mkdir -p "$O"
sh "$H/build.sh" $E/src-1.3 $O/web2 $W/web2-2to15.txt
sh "$H/build.sh" $E/src-1.3 $O/words $W/words-2to15.txt
sh "$H/build.sh" $E/thomas-1989 $O/thomas-before $W/web2-2to15.txt -DBEFOREFIX
sh "$H/build.sh" $E/thomas-1989 $O/thomas-after $W/web2-2to15.txt
c++ -O2 -std=c++17 -o $O/brute $R/tests/crab/brute.cc
