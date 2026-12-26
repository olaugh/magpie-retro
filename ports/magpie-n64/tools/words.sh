#!/bin/bash
# The words: ../common/build's NWL23 and CSW24, as the other consoles have them, to words/ (copyrighted: not for publishing)
set -e; cd "$(dirname "$0")/.."; mkdir -p words
for l in NWL23 CSW24; do
  for e in LEX:gen.lex LVS:gen.lvs WK:wk; do
    t=words/$l.${e%%:*}; [ -f "$t" ] || cp "../common/build/$l.${e#*:}" "$t"
  done
done
