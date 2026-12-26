#!/bin/zsh
# snrobot.sh GAMES SEED: whole games on the Super NES ROM through its pad, every turn checked
cd "$(dirname "$0")/.."; D=${DICT:-NWL23}; X=; [[ $D == NWL23 ]] || X=$D; ~/sources/llvm-mos-dl/llvm-mos/bin/llvm-nm ../magpie-snes/play/build/magpie$X.elf | awk '{print $3,$1}' > build/sn$X$2.sym
tools/sx$X ../magpie-snes/play/build/magpie$X.sfc f $((90+$2*7)) R build/sn$X$2.sym build/$D.gen.lex build/$D.gen.lvs $1 $2 2>&1 | grep -v "^Map"; exit $pipestatus[1]
