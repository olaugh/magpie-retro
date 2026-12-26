#!/bin/sh
# test/mk.sh: the program, the disks and the referee, with the copy of common/ in COMMON
H=$(cd "$(dirname "$0")" && pwd); export COMMON=${COMMON:-/private/tmp/claude-501/m68k-next/common}; cd $H/..; make COMMON=$COMMON 2>&1 | grep -E "error|warning: [^/]|Error|bytes free|in memory"; $H/build.sh ${B:-/private/tmp/claude-501/m68k/st} 2>&1 | grep -E "error"
