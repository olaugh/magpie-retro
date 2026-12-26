#!/bin/zsh
# test/pics.sh: the pictures, from Mesen's core: as drawn (points square, twice as large), -tv, 4 : 3 through a composite signal, and -field, the worst: a single field of it, or a machine with 262 lines
cd "$(dirname "$0")/.."; T=${O:-/private/tmp/claude-501/tg16}; P=pictures
one() { n=$1; d=$2; shift 2; $T/px build/show.pce $1 ${@:2} -o $T/$n.ppm > /dev/null; build/tv $T/$n.ppm $T/$n.t.ppm $d c; python3 tools/png.py $T/$n.ppm $P/$n.png 2; python3 tools/png.py $T/$n.t.ppm $P/$n-tv.png; }
one 320-dark-1 3 1100 & one 320-light-1 3 1500 60:2 66:0 & wait
one 320-dark-2 3 700 60:1 66:0 & one 320-light-3 3 1200 60:1 66:0 160:1 166:0 260:2 266:0 & wait
one 256-dark-1 4 900 60:4 66:0 & one 256-light-2 4 900 60:4 66:0 160:1 166:0 260:2 266:0 & wait
one 320-dark-review 3 5200 60:8 66:0 & one 320-light-review 3 7500 60:8 66:0 160:4 166:0 260:4 266:0 360:2 366:0 & wait
build/tv $T/320-light-review.ppm $T/x.ppm 3 1; python3 tools/png.py $T/x.ppm $P/320-light-review-field.png
