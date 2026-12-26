#!/bin/sh
# The reference build for tests on this Mac: scrab.c as it is, with plain char unsigned, as on ARM compilers.
H=$(cd "$(dirname "$0")" && pwd); O=$H/../../../original/toal
clang -std=gnu89 -O2 -funsigned-char -w -DTTY -I$O -o $H/scrab $O/scrab.c
clang -std=gnu89 -O2 -funsigned-char -w -DTTY -DTESTING -I$O -o $H/scrabq $O/scrab.c     # quarter lists
clang -std=gnu89 -O2 -fsigned-char -w -DTTY -I$O -o $H/scrab-signed $O/scrab.c
