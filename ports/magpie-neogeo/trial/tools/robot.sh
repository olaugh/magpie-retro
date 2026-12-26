#!/bin/zsh
# tools/robot.sh DICT SEED GAMES [ng options]: whole games by common/'s robot. SEED: its remainder by 5 the level, odd timed (CLOCK 1, 2, 3: 5, 10, 25 minutes), remainder 2 by 3 the other options
cd "$(dirname $0)/.."; G=build/g${L:-2}_$1; W=snap/common/build; d=$1; s=$2; g=$3; shift 3
perl -e 'alarm shift; exec @ARGV' ${T:-110} tools/ng$d $G/magpie.neo $@ f $((60 + s % 9 * 7)) R $G/rsym $W/$d.gen.lex $W/$d.gen.lvs $g $s clocks 2>&1 | grep -v "view 0 sq\|view 1 sq" | sed "s/^/$d $s: /"
