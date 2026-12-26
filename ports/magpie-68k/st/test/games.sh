#!/bin/sh
# test/games.sh LEX seed games [option=n]... [-- Hatari's options]: the referee on the program in B. EXACT=1: the program has read the whole leaves (4 MB). MON=rgb: the color monitor; ROM=etos192uk.img: 50 Hz
H=$(cd "$(dirname "$0")" && pwd); B=${B:-/private/tmp/claude-501/m68k/st}; T=$H/../../engine2/build; L=$1; S=$2; N=$3; shift 3; O=; while [ $# -gt 0 ] && [ "$1" != -- ]; do O="$O $1"; shift; done; [ $# -gt 0 ] && shift
[ $# -gt 0 ] || { D=$(mktemp -d ${TMPDIR:-/tmp}/disk.XXXXXX); cp $B/$L.ST $D/d.st; set -- --memsize ${MEM:-1} --monitor ${MON:-mono} --disk-a $D/d.st; }
X=; V=lv4; [ -n "$EXACT" ] && X=_x && V=lvs
echo serve > $B/test/serve.txt; $B/test/referee_$L$X $T/$L/$L.d68 $T/$L/$L.$V $T/$L/$L.wk $B/magpie.sym $S $N $O -- $H/run.sh $B/test/serve.txt "$@" 2>${ERR:-/dev/null}; R=$?; [ -n "$D" ] && rm -rf $D; exit $R
