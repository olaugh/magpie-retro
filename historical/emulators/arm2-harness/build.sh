#!/bin/sh
# Builds the two test harnesses: arm2run (own ARM2 interpreter) and, if the ArcEm clone is there, arcemrun
# (the same OS calls, with ArcEm's ARM2 interpreter). ArcEm: https://github.com/ArcEm-emu/ArcEm, GPL,
# commit 020f258f474265a4823442ba811e74efac40ec0a, cloned into emulators/src/ArcEm.
set -e
H=$(cd "$(dirname "$0")" && pwd); B=$H/../build; A=$H/../src/ArcEm
mkdir -p "$B"
clang -O2 -o "$B/arm2run" "$H/arm2run.c"
[ -d "$A" ] || exit 0
D=$(mktemp -d); cd "$D"
clang -O2 -w -c "$H/arcemrun.c"
clang -O2 -w -I"$A" -c "$H/arcemcpu.c" "$A/armemu.c" "$A/armsupp.c" "$A/eventq.c"
clang -O2 -w -I"$A" -DARMul_Abort=ArcEm_Abort -c "$A/arminit.c"
clang -o "$B/arcemrun" *.o
rm -r "$D"
