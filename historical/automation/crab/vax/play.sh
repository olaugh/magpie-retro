#!/bin/sh
# Boot the emulated VAX in this terminal (80x24 or larger) and play Crab yourself.
# login: root (no password), then:  exec /bin/sh ; stty dec ; TERM=vt100 ; export TERM ; /usr/crab/web2/crab
# leave: "+" and "n" in Crab, then: sync; sync; and Control-E, then q
H=$(cd "$(dirname "$0")" && pwd); R=$H/../../..
cd "$R/disk-images/crab/vax43" && exec "$R/emulators/build/crab/vax780" "$H/boot.ini" - 0
