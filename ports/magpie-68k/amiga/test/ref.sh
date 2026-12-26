#!/bin/sh
# test/ref.sh LEX GAMES SEED [MODE] [all|fz]: the referee (play.c, whose head has the environment variables) on dist's disk, or on the one in ADF. Pictures: PIC=prefix
cd "$(dirname "$0")/.."; M=$PWD; B=${B:-/private/tmp/claude-501/m68k/am}; T=$M/../../tools-dl/m68k-tools; C=${COMMON:-$M/common}/build; export LEFT=${LEFT:-$B/}; cd "${OLDPWD:-.}"
export ROM=${ROM:-$T/rom/aros-20260820-rom.bin} EXT=${EXT:-$T/rom/aros-20260820-ext.bin}
exec nice $B/ref$1$5 ${ADF:-$M/dist/MAGPIE-$1.adf} ${SYM:-$B/magpie.sym} $1 $M/../engine2/build $C $2 $3 ${4:-0}
