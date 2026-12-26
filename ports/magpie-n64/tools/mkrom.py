#!/usr/bin/env python3
"""mkrom.py OUT.z64 IPL3.z64 PROGRAM.elf TITLE [NAME=FILE ...]: the cartridge. The start program is libdragon's open one (Unlicense, signed for the CIC 6102), which finds the ELF behind itself and
loads it. The header says "ED" and SRAM of 256 Kbit, as the EverDrive, SummerCart64 and the emulators read it. At 1 MB the list of files (n64/hw.h: RomFile), then the files"""
import struct, sys
out, ipl, elf, title = sys.argv[1:5]; b = bytearray(open(ipl, 'rb').read()); b += b'\0' * (-len(b) % 256); b += open(elf, 'rb').read()
assert len(b) <= 0x100000, 'the program is over 1 MB'; b[0x20:0x34] = title.encode()[:20].ljust(20); b[0x3B] = ord('N'); b[0x3C:0x3E] = b'ED'; b[0x3E] = 0; b[0x3F] = 0x30 | 2   # no clock; for all regions
b += b'\0' * (0x100000 - len(b)); at = 0x101000; lst = b''; data = b''
for f in sys.argv[5:]:
    n, p = f.split('=', 1); d = open(p, 'rb').read(); lst += struct.pack('>16sII8x', n.encode(), at, len(d)); d += b'\0' * (-len(d) % 4096); data += d; at += len(d)
b += lst.ljust(0x1000, b'\0') + data; b += b'\xff' * (max(0x200000, (len(b) + 0xFFFFF) & ~0xFFFFF) - len(b)); assert len(b) <= 64 << 20
open(out, 'wb').write(b); print('%s: %.1f MB, program %d KB' % (out, len(b) / 1048576, len(open(elf, 'rb').read()) // 1024))
