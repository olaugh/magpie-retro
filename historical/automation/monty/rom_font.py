#!/usr/bin/env python3
"""rom_font.py DUMPDIR FONTDIR: writes mmonty-font.json and monty-font.json from the
character table in the ROM (5 bytes a character, a byte a column, lowest bit on top).
The table is found by the shape of A; the order of the signs was read by eye."""
import json, os, sys
A = bytes([0x7c, 0x12, 0x11, 0x12, 0x7c])
ORDER = "-.*0123456789:'<!>? ABCDEFGHIJKLMNOPQRSTUVWXYZ"   # . an empty square, * see the manual
for name, rom in (("mmonty", "master_monty_main.bin"), ("monty", "monty_main.bin")):
    d = open(os.path.join(sys.argv[1], rom), "rb").read()
    base = d.index(A + bytes([0x7f, 0x49])) - 5 * ORDER.index("A")
    g = {}
    for i, ch in enumerate(ORDER):
        c = d[base + 5 * i:base + 5 * i + 5]
        if ch != " ":
            g["".join("%02x" % sum((c[x] >> y & 1) << x for x in range(5)) for y in range(8))] = ch
    with open(os.path.join(sys.argv[2], name + "-font.json"), "w") as f:
        json.dump({"pitch": 8, "top": 0, "glyphs": g}, f, indent=1, sort_keys=True)
    print(name, len(g), "characters, table at %04x" % base)
