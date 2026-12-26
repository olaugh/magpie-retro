#!/bin/bash
# The words: ../common/build's NWL23 and CSW24 (gen.lex, gen.lvs, wk; the Pentium's are the same) to $PSPWORK/data, and the PSP's own word graph made of them
set -e; cd "$(dirname "$0")/.."; W=${PSPWORK:-/private/tmp/claude-501/psp}; mkdir -p "$W/data"; make -s "$W/build/mkgdg"
for l in NWL23 CSW24; do for e in LEX:gen.lex LVS:gen.lvs WK:wk; do [ -f "$W/data/$l.${e%%:*}" ] || cp "../common/build/$l.${e#*:}" "$W/data/$l.${e%%:*}"; done; "$W/build/mkgdg" "$W/data/$l.LEX" "$W/data/$l.GDG"; done
