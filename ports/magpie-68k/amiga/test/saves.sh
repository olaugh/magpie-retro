#!/bin/sh
# test/saves.sh: saving when another disk, none or a protected one is in the drive, and what the title offers afterwards: commands for INTER=1 (play.c), and what must have been said. Uses dist/ and $B
cd "$(dirname "$0")/.."; M=$PWD; export B=${B:-/private/tmp/claude-501/m68k/am} SLOW=${SLOW:-1536} INTER=1 OUTD=${OUTD:-${B:-/private/tmp/claude-501/m68k/am}}; O=$B/saves; bad=0
ask() { n=$1; shift; if grep -q "$1" $O; then echo "right: $n"; else echo "WRONG: $n"; bad=1; fi; }
none() { if grep -q "$2" $O; then echo "WRONG: $1"; bad=1; else echo "right: $1"; fi; }
A=$M/dist/MAGPIE-CSW24.adf; printf '%s\n' "i YOU VS" "i MAGPIE 1: FULL" "i NEW GAME" "r 200" st eject "r 200" "disk $M/dist/MAGPIE2-CSW24.adf" "r 400" "k enter" "wn 2" "k space" "r 100" "ctl s" "r 200" st "save $B/two.adf" eject "r 200" "disk $A" "r 400" "k enter" "wmsg GAME SAVED" "r 400" "save $B/one.adf" q | ADF=$A sh test/ref.sh CSW24 1 1 > $O
ask "asks for MAGPIE2" "msg 'INSERT THE DISK MAGPIE2 "; ask "asks for MAGPIE again to save" "msg 'INSERT THE DISK MAGPIE AND"; none "and saves there" "wmsg: no"
python3 -I test/adfget.py $B/one.adf MAGPIE.game $B/one.game; [ "$(wc -c < $B/one.game)" -eq 2828 ] && echo "right: the game is on MAGPIE" || { echo "WRONG: no game on MAGPIE"; bad=1; }
grep -q MAGPIE.game $B/two.adf && { echo "WRONG: a game on MAGPIE2"; bad=1; } || echo "right: and none on MAGPIE2"
A=$M/dist/MAGPIE-NWL23.adf; printf '%s\n' "i NEW GAME" "ws 1" "wn 0" "r 50" "play 1" "ctl s" "wmsg GAME SAVED" "ctl n" "i YES" "i NEW GAME" "ws 1" "wn 0" "r 50" "play 2" eject "r 200" "ctl s" "r 200" "k esc" "r 50" st "disk $A" "prot 1" "r 500" "ctl s" "r 500" st "ctl n" "i REVIEW" "ws 4" "k enter" "wp 2" "ctl n" "i YES" "r 50" st "i GO ON" "ws 1" "r 100" st q | ADF=$A sh test/ref.sh NWL23 1 1 > $O
ask "no disk, given up" "msg 'NOT SAVED'"; ask "a protected disk" "msg 'CANNOT SAVE"; ask "the title has both games" "{GO ON WITH THE GAME} {THE LAST GAME} {NEW GAME}"; s=$(grep "^\[" $O | tail -1); case "$s" in *"| n 2 "*|*"| n 3 "*) echo "right: the saved one goes on";; *) echo "WRONG: another game goes on: $s"; bad=1;; esac; exit $bad
