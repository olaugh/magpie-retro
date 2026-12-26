#!/usr/bin/env python3
"""sunlabel.py IN OUT [FIRST]   Puts a Sun disk label in front of the contents of IN.
Partition a holds IN from cylinder FIRST on (0: the label goes into IN's own unused first sector,
as for a file system; 1: IN untouched, as for a tar archive read with `tar xf /dev/rsd1a')."""
import struct, sys
data = open(sys.argv[1], 'rb').read(); first = int(sys.argv[3]) if len(sys.argv) > 3 else 0
heads, secs = 16, 63; cyl = heads * secs; used = -(-len(data) // (512 * cyl)) + 1; cyls = first + used + 1
b = bytearray(512); text = b'museum cyl %d alt 1 hd %d sec %d' % (cyls - 1, heads, secs); b[:len(text)] = text
struct.pack_into('>HHH', b, 420, 5400, cyls, 0); struct.pack_into('>HHHHH', b, 430, 1, cyls - 1, 1, heads, secs)
struct.pack_into('>II', b, 444, first, used * cyl); struct.pack_into('>II', b, 460, 0, (cyls - 1) * cyl); struct.pack_into('>H', b, 508, 0xDABE)
x = 0
for i in range(0, 510, 2): x ^= struct.unpack_from('>H', b, i)[0]
struct.pack_into('>H', b, 510, x)
img = bytearray(cyls * cyl * 512); at = first * cyl * 512; img[at:at + len(data)] = data
if not first and any(img[:512]): sys.exit('the first sector is in use')
img[:512] = b; open(sys.argv[2], 'wb').write(img)
