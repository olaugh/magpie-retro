#!/bin/zsh
# tools/gccbug.sh X.elf: two things that GCC 16.2 can write and the 68000 cannot do as meant, either of which stops the build: "move.w (a0)+,(a0,d0)" meaning the a0 before the step (magpie-neogeo),
# Looked at up to _code_end (src/cart.ld): behind it lie tables
# and a word or long read at an odd fixed address, for a byte that lies at its end (found in panel.c's msgrow)
m68k-elf-objdump -d --stop-address=0x$(m68k-elf-nm $1 | awk "/ _code_end\$/{print \$1}") $1 | perl -ne 'if (/\smove[bwl]\s+%a(\d)@\+,%a\1@/ or /\smove[bwl]\s+%a(\d)@-,%a\1@/) { print "GCC bug: $_"; $b = 1 } s/<[^>]*>//g; if (!/\s(lea|pea|jsr|jmp|bsr|bra|b..?s?|db\w+)\s/ and /\t\w+[wl] /) { ($a = $_) =~ s/#\S+//g; while ($a =~ /(?<![-\w@(#%])([0-9a-f]{3,8})(?=[ ,\n])/g) { if (hex($1) & 1 and $a =~ /\t\w+[wl] .*$1/) { print "GCC bug, odd address: $_"; $b = 1; last } } } END { exit $b }'
