#!/bin/zsh
# lists.sh [ROUNDS]: every play in the lists whole? With the measures of each console (host/lists.c)
cd "$(dirname "$0")/.."; r=0; mkdir -p build; for m in gameboy retro snes; do D=build/lists.$m; mkdir -p $D; cp ../magpie-$m/play/screen.h $D/; X=(); [[ $m == retro ]] || X=(-DNARROW); [[ $m == gameboy ]] || X+=('-DEXCHANGED="\1\2"' -DEXSIGNS -DBIG big.c tilefont.c rackfont.c)
  clang -g -O1 -w -DHOST -DCLOCKS -DDICT_NWL23 $X -fsanitize=address,undefined -I$D -Ihost -o build/lists_$m host/lists.c app.c game.c review.c engine.c nerf.c sim.c font.c hint.c && build/lists_$m ${1:-20000} || r=1; done; exit $r
