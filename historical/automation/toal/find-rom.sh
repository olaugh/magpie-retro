#!/bin/sh
# find-rom.sh free|2: prints the path of a system ROM image for ArcEm.
#   free   ROO311, built here by toolchains/riscos/scripts/build-roo311.sh. A system of 2026, not of 1989.
#   2      RISC OS 2.00, supplied by John in toolchains/private/riscos2 (never in git): one file of 524288
#          bytes with any name, or the four chips of 131072 bytes each, whose names sort in the order of the
#          chips (IC24, IC25, IC26, IC27 on an A300; byte 0, 1, 2, 3 of each word). Four chips are joined
#          into emulators/build/toal/riscos2-joined.rom.
# ROMDIR=DIR looks in another directory and ROMSIZE=N for another size; both are there for tests.
set -e
R=$(cd "$(dirname "$0")/../.." && pwd)
case "$1" in
free)
  F=$R/toolchains/riscos/build/roo311/build/A5000/rom
  [ -f "$F" ] || { echo "no free ROM yet; run toolchains/riscos/scripts/build-roo311.sh" >&2; exit 1; }
  echo "$F" ;;
2)
  exec python3 -I - "${ROMDIR:-$R/toolchains/private/riscos2}" "$R/emulators/build/toal/riscos2-joined.rom" <<'P'
import os, sys
SIZE = int(os.environ.get('ROMSIZE', 524288))
where, joined = sys.argv[1:]
files = sorted(os.path.join(where, f) for f in (os.listdir(where) if os.path.isdir(where) else []) if not f.startswith('.'))
files = [f for f in files if os.path.isfile(f)]
whole = [f for f in files if os.path.getsize(f) == SIZE]
chips = [f for f in files if os.path.getsize(f) == SIZE // 4]
if len(whole) == 1: print(whole[0])
elif not whole and len(chips) == 4:
    data = bytearray(SIZE)
    for i, f in enumerate(chips): data[i::4] = open(f, 'rb').read()
    os.makedirs(os.path.dirname(joined), exist_ok=True)
    part = f'{joined}.{os.getpid()}'                # two machines can start at once, as play.py does
    with open(part, 'wb') as f: f.write(data)
    os.replace(part, joined)
    print('joined, bytes 0 to 3:', *map(os.path.basename, chips), file=sys.stderr)
    print(joined)
else:
    sys.exit(f'find-rom: put one RISC OS 2.00 image of {SIZE} bytes, or its four chips of {SIZE // 4} bytes, in\n  {where}\n'
             f'found there: {[(os.path.basename(f), os.path.getsize(f)) for f in files] or "nothing"}')
P
  ;;
*) echo "usage: find-rom.sh free|2" >&2; exit 1 ;;
esac
