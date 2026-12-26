#!/bin/sh
# arcem.sh DIR: as target.sh, but ArcEm's ARM2 interpreter carries out the instructions (no times)
R=$(cd "$(dirname "$0")/../.." && pwd)
exec "$R/emulators/build/arcemrun" ${SLOT:+-k $SLOT} -d "$1" "${IMAGE:-$R/engines/toal/riscos/build/scrab,ff8}"
