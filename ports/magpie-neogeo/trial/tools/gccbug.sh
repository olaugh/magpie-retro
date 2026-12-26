#!/bin/zsh
# tools/gccbug.sh X.elf: GCC 16.2 can write "move.w (a0)+,(a0,d0)" meaning the a0 before the step (found in v_theme: every color one place too far); the 68000 steps first. None may be in the program
m68k-elf-objdump -d $1 | perl -ne 'if (/\smove[bwl]\s+%a(\d)@\+,%a\1@/ or /\smove[bwl]\s+%a(\d)@-,%a\1@/) { print "GCC bug: $_"; $b = 1 } END { exit $b }'
