#!/bin/zsh
# tools/time.sh NAME DICT ROOM "make flags" "ng options": builds test/timing.c and times it
cd "$(dirname $0)/.."; N=_$1; make -s timing N=$N DICT=$2 ROOM=$3 TX="$4" > build/mk$N.log 2>&1 || { tail -5 build/mk$N.log; exit 1; }; D=build/t_$2$N
tools/ng $D/timing.neo ${=5} -sym $D/p.sym -mark u alldone 1 ${FR:-400000} w wrong w searches clocks > $D/out; tail -3 $D/out | tr '\n' ' '; echo; python3 -I tools/timing.py $D/out
