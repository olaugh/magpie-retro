#!/bin/bash
# mkcart.sh <MAGPIE checkout> <lexicon> : makes carts/magpie-<lexicon>.p64, e.g. mkcart.sh ~/MAGPIE CSW24
# The checkout should be MAGPIE 58905d4 (what engine.lua and pat.lua follow), with ./download_data.sh run in it.
# Needs Picotron (PICOTRON=, default the macOS app) and a C compiler. Work files go to build/<lexicon>.
set -euo pipefail
MAG=$(cd "$1" && pwd); LEX=$2
HERE=$(cd "$(dirname "$0")/.." && pwd)
PT=${PICOTRON:-/Applications/Picotron.app/Contents/MacOS/picotron}
B=$HERE/build/$LEX; H=$B/home; G=$H/drive/game
lower=$(echo "$LEX" | tr A-Z a-z); OUT=$HERE/carts/magpie-$lower.p64
rm -rf "$B"; mkdir -p "$G/data" "$HERE/carts"

# 1. MAGPIE's tables: leaves by rank, PAT run tables and utility (dump), word graph helpers (aux)
cc -O2 -DNDEBUG -w -DMAGPIE_BUILD_TARGET=\"native\" -DBOARD_DIM=15 -DRACK_SIZE=7 -I"$MAG/src" \
  -o "$HERE/build/dump" "$HERE/tools/dump.c" $(find "$MAG/src" -name '*.c') -lm -lpthread
cc -O2 -o "$HERE/build/aux" "$HERE/tools/aux.c"
(cd "$MAG" && "$HERE/build/dump" data "$LEX" "$B" > "$B/patdata.lua")
cp "$MAG/data/lexica/$LEX.kwg" "$B/kwg.bin"
(ulimit -s 65520; "$HERE/build/aux" "$B")

# 2. Picotron: convert the tables to userdata pods, then pack the cartridge
echo "mount / $H/drive" > "$H/picotron_config.txt"
cp "$B"/{kwg,m,su,lvr,rtc,rts,ut}.bin "$H/drive/"
python3 "$HERE/tools/headless.py" 120 "$PT" -home "$H" -x "$HERE/tools/pack.lua"
for f in main engine pat rules sim endgame ui game; do cp "$HERE/game/$f.lua" "$G/"; done
cp "$B/patdata.lua" "$G/patdata.lua"
cat > "$H/build.lua" <<'E'
mkdir("/magpie.p64") mkdir("/magpie.p64/data")
for f in all{"main","patdata","engine","pat","rules","sim","endgame","ui","game"} do cp("/game/"..f..".lua","/magpie.p64/"..f..".lua") end
for f in all(ls("/game/data")) do cp("/game/data/"..f,"/magpie.p64/data/"..f) end
for i=1,60 do flip() end
for f in all(ls("/magpie.p64")) do printh(f) end printh("DONE") exit()
E
python3 "$HERE/tools/headless.py" 120 "$PT" -home "$H" -x "$H/build.lua"
cp "$H/drive/magpie.p64" "$OUT"
ls -l "$OUT"
