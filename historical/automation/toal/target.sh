#!/bin/sh
# target.sh DIR: the ARMv2 program in the ARM2 test harness, with DIR as the current directory
# IMAGE=file runs another image (scrabq,ff8), SLOT=KB gives another memory slot, TIMING=file writes times
R=$(cd "$(dirname "$0")/../.." && pwd)
exec "$R/emulators/build/arm2run" ${SLOT:+-k $SLOT} ${TIMING:+-t "$TIMING.$$"} -d "$1" "${IMAGE:-$R/engines/toal/riscos/build/scrab,ff8}"
