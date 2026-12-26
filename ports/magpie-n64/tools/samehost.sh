#!/bin/bash
# On the Mac: the search on the Nintendo 64's word graph against the shared one on the file all consoles have; also with next to none of the rest in memory, as if read from a cartridge
cd "$(dirname "$0")/.."; make -s build/same build/same_old 2>&1 | grep -i error; export DATA=words/; r=0
for l in NWL23 CSW24; do for s in ${SEEDS:-5 6}; do OUT=work/o1 build/same_old $l ${GAMES:-3} $s 15; OUT=work/o2 build/same $l ${GAMES:-3} $s 15; NGCOLD=${COLD:-3} OUT=work/o3 build/same $l ${GAMES:-3} $s 15; if cmp work/o1 work/o2 && cmp work/o2 work/o3; then echo "$l seed $s: the same, $(wc -l < work/o1) lines"; else r=1; fi; done; done; exit $r
