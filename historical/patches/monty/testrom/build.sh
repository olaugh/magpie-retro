#!/bin/sh
# Assemble the test program to OUT/mtytest.bin (32 KB). Uses the sdasz80 that
# comes with GBDK in ~/sources/dec24-consoles/tools-dl; set SDAS_DIR for another.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${1:?usage: build.sh OUTDIR}
bin=${SDAS_DIR:-$HOME/sources/dec24-consoles/tools-dl/gbdk/gbdk/bin}
mkdir -p "$out"; cd "$out"
cp "$here/mtytest.s" .
python3 "$here/mkfont.py" .
"$bin/sdasz80" -l -o mtytest.rel mtytest.s
"$bin/sdldz80" -i mtytest.ihx mtytest.rel
python3 - <<'P'
import hashlib, zlib
rom = bytearray(b"\xff" * 0x8000)
for l in open("mtytest.ihx"):
    b = bytes.fromhex(l.strip()[1:])
    if b[3] == 0:
        a = b[1] << 8 | b[2]; rom[a:a + b[0]] = b[4:4 + b[0]]
assert len(rom) == 0x8000 and set(rom[0x7800:]) == {255}
open("mtytest.bin", "wb").write(rom)
print("mtytest.bin CRC(%08x) SHA1(%s)" % (zlib.crc32(rom), hashlib.sha1(rom).hexdigest()))
P
