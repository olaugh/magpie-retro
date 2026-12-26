#!/bin/bash
# One run of the test build on the Mac, and its check: host/game.sh NAME MODE STYLE SEED [VAR=VALUE...]   (see robot.c). In $P5W/run/NAME
cd "$(dirname "$0")/.."; . ./env.sh; D=$P5W/run/$1; m=$2; mkdir -p $D; cd $D; rm -f MAGPIE.CFG MAGPIE.SAV ROBOT.* HEAT.LOG; ln -f $P5W/host/robot robot; export DATA=$P5W/data/ STYLE=$3 SEED=$4; n=$1; shift 4; [ $# -gt 0 ] && export "$@"
perl -e 'alarm shift; exec @ARGV' ${LIMIT:-300} ./robot /MODE:$m ${ARGS} > out.txt 2>&1; rc=$?; { head -c 2000 out.txt; grep -E "WRONG|games,|heat map" ROBOT.OUT | head -${LINES_:-8}; [ $STYLE -lt 4 ] && $P5W/host/check $P5W/data/ ROBOT.LOG | tail -${LINES_:-8}; [ -f HEAT.LOG ] && $P5W/host/heatcheck $P5W/data/ HEAT.LOG cut | tail -${LINES_:-8}; } | sed "s/^/$n: /"; [ $rc = 0 ] || echo "$n: rc $rc"
