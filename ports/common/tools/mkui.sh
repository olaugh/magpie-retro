#!/bin/zsh
# the desktop test version, both widths, with the sanitizers
cd "$(dirname "$0")/.."; for w in 320 256; do X=(); [[ $w == 256 ]] && X=(-DNARROW); clang -g -O1 -w -DCLOCKS $X -fsanitize=address,undefined -DHOST -DSCRW=$w -Ihost -o build/ui$w host/ui.c app.c game.c review.c engine.c font.c tilefont.c rackfont.c big.c panel.c hint.c $(ls nerf.c sim.c 2>/dev/null) & done; wait
