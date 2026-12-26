#!/bin/bash
# Make the two disks: $WORK/c.img (FreeDOS, 32 MB, a copy of the chess project's image) and
# $WORK/d.img (492 MB FAT16, holds a word map of up to 500 MB). Also two CWSDPMI variants:
# CWSDPMI.EXE as released (4 MB pages where it can) and CWS4K.EXE (4 KB pages only).
set -euo pipefail
cd "$(dirname "$0")"; source ./env.sh
mkdir -p "$WORK"
cp "$CHESS/third_party/freedos-x/FD14LITE.img" "$WORK/c.img"
C="$WORK/c.img@@32256"
mcopy -o -i "$C" "$CHESS/vm/FDAUTO.BAT" ::/FDAUTO.BAT
mdel -i "$C" ::/SETUP.BAT 2>/dev/null || true
python3 -I - "$CHESS/third_party/dl-cwsdpmi/bin/CWSDPMI.EXE" "$WORK/CWS4K.EXE" <<'P'
import sys, struct
d = bytearray(open(sys.argv[1], 'rb').read())
i = d.index(b'CWSPBLK\0') + 8 + 48            # CWSDPMI_pblk.flags (control.h)
f = struct.unpack_from('<H', d, i)[0]
struct.pack_into('<H', d, i, f | 8)            # CWSFLAG_NO4M, as CWSPARAM sets it
open(sys.argv[2], 'wb').write(d)
print('flags', f, '->', f | 8)
P
mcopy -o -i "$C" "$CHESS/third_party/dl-cwsdpmi/bin/CWSDPMI.EXE" ::/CWSDPMI.EXE
mcopy -o -i "$C" "$WORK/CWS4K.EXE" ::/CWS4K.EXE
python3 -I - "$WORK/d.img" <<'P'
import sys, struct
secs = 1000 * 16 * 63                          # 492 MB, 16 heads, 63 sectors
start, n = 63, secs - 63
with open(sys.argv[1], 'wb') as f:
    f.truncate(secs * 512)
    mbr = bytearray(512)
    struct.pack_into('<BBBBBBBBII', mbr, 446, 0, 1, 1, 0, 6, 15, 63 | 0xC0, 0xFF, start, n)
    mbr[510:512] = b'\x55\xaa'
    f.write(mbr)
P
mformat -i "$WORK/d.img@@32256" -h 16 -s 63 -T $((1000*16*63-63)) -H 63 -c 32 -v DATA ::
mdir -i "$WORK/d.img@@32256" ::
