#!/bin/sh
# builds work/wc_line from Wayne Christopher's files (work/Toal: the original with two lines mended that a mail program had broken; see README)
cd "$(dirname "$0")"; mkdir -p work/src; cp work/Toal/board.c work/Toal/scrabble.h work/src/
# PATCHES=no: his program as he sent it out, with both faults; for matches where a crash or an illegal play loses the game
# move.c: validlocation forgot the direction, so his first word could miss the centre; no opponent could accept that
sed 's/if (((y == SIZE \/ 2) \&\& (x <=/if ((horiz \&\& (y == SIZE \/ 2) \&\& (x <=/; s/((x == SIZE \/ 2) \&\& (y <=/(!horiz \&\& (x == SIZE \/ 2) \&\& (y <=/' work/Toal/move.c > work/src/move.c
# dict.c: a word of 15 letters wrote one byte behind lbuf (padding on his machine, a crash on ours)
sed 's/char lbuf\[SIZE\];/char lbuf[SIZE + 1];/' work/Toal/dict.c > work/src/dict.c
# two declarations that today's headers contradict
grep -v 'sys_errlist\[\]\|extern void bcopy()' work/Toal/util.h > work/src/util.h
[ "$PATCHES" = no ] && cp work/Toal/move.c work/Toal/dict.c work/src/
cc -std=gnu89 -O2 -g $CFLAGS -w -include string.h -include stdlib.h -Iwork/src -o work/${OUT:-wc_line} wc_line.c work/src/move.c work/src/dict.c work/src/board.c -lm
