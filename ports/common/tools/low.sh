#!/bin/zsh
# low.sh SECONDS SEED..: robot games with MAGPIE's clock held at so many seconds, for the blank tried as few letters
cd "$(dirname "$0")/.."; export LOW=$1 TIMES=1; shift; L=(build/NWL23.gen.lex build/NWL23.gen.lvs)
for s in $@; do (tools/gx ../magpie-retro/play/build/magpie.bin f $((60+s*7)) R build/md.sym $L 1 $s 2>&1 | sed "s/^/genesis $s: /") & (tools/snrobot.sh 1 $s | sed "s/^/snes $s: /") & for m in dmg cgb; do (tools/gbrobot.sh $m 1 $s 2>&1 | sed "s/^/$m $s: /") & done; done; wait
