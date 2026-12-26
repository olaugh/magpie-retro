#!/bin/sh
# test/lists.sh OUT [stress]: the lists of plays on every screen, drawn on the host (lists.c), as PNG with the monitor's shape in OUT; needs COMMON
K=$(cd "$(dirname "$0")/.." && pwd); O=$1; mkdir -p $O; sed 's/pix_fill/pix_fill/' $K/draw/pix.c > $O/pix.c
cc -DHOST -DFONTS_ALL -w -O1 -fsanitize=address,undefined -I$K/mach -I$K/draw -I${COMMON:-$K/../../common} -I$K/test -o $O/lists $K/test/lists.c $K/test/demo.c $O/pix.c $K/draw/pixc.c $K/draw/theme.c $K/draw/fonts.c $K/draw/layout.c $K/draw/text.c $K/draw/plays.c $K/draw/board.c && $O/lists $O $2
