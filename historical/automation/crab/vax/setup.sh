#!/bin/sh
# From nothing to a disk with 4.3BSD and Crab: fetch from GitHub, build SIMH, install the tape, build Crab.
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); S=$R/emulators/src/crab D=$R/disk-images/crab/vax43 B=$R/emulators/build/crab
mkdir -p $S $D $B
[ -d $S/open-simh ] || git clone https://github.com/open-simh/simh $S/open-simh
git -C $S/open-simh cat-file -e 87eb7d5e && git -C $S/open-simh checkout -q 87eb7d5e || echo "note: another SIMH version than the tested 87eb7d5e"
[ -d $S/ye-olde-bsd ] || git clone https://github.com/wvu/ye-olde-bsd $S/ye-olde-bsd
[ -x $B/vax780 ] || { make -C $S/open-simh -j4 vax780 TESTS=0; cp $S/open-simh/BIN/vax780 $B/; }
gunzip -c $S/ye-olde-bsd/43.tap.gz > $D/43.tap
echo "d192e5f90bf12ff390b10ae81e25799e56c8d3b3623ba3a497b5fe2841766bf9  $D/43.tap" | shasum -a 256 -c
gunzip -c $S/ye-olde-bsd/miniroot.gz > $D/miniroot; gunzip -c $S/ye-olde-bsd/boot42.gz > $D/boot42
if [ -e $D/rq.dsk ]; then echo "$D/rq.dsk exists, not touched"; else (cd $D && expect -f $H/install.exp $B/vax780 $H); fi
python3 $H/build_crab.py
