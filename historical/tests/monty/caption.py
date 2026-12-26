#!/usr/bin/env python3
"""caption.py OUT.png SCALE TEXT IN.png...: MAME snapshots (49x33) scaled up by
a whole number, one under another, with a caption band in our own 5x7 letters
OUTSIDE the display, so that nobody takes our test for Monty."""
import json, os, struct, subprocess, sys, tempfile, zlib

def read(path):
    b = open(path, "rb").read(); p, z = 8, b""
    while p < len(b):
        n, t = struct.unpack(">I4s", b[p:p + 8]); d = b[p + 8:p + 8 + n]; p += 12 + n
        if t == b"IHDR": w, h, depth, kind = struct.unpack(">IIBB", d[:10])
        if t == b"IDAT": z += d
    assert (depth, kind) == (8, 2), "not 8-bit RGB"
    raw = zlib.decompress(z); rows, prev = [], bytes(w * 3)
    for y in range(h):
        f = raw[y * (w * 3 + 1)]; r = bytearray(raw[y * (w * 3 + 1) + 1:(y + 1) * (w * 3 + 1)])
        for i in range(w * 3):
            a = r[i - 3] if i > 2 else 0; u = prev[i]; c = prev[i - 3] if i > 2 else 0
            q = a + u - c
            pa = min((a, u, c), key=lambda v: abs(q - v))
            r[i] = (r[i] + (0, a, u, (a + u) // 2, pa)[f]) & 255
        rows.append([bytes(r[i:i + 3]) for i in range(0, w * 3, 3)]); prev = bytes(r)
    return rows

def main():
    out, scale, text, names = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4:]
    with tempfile.TemporaryDirectory() as d:
        here = os.path.dirname(os.path.abspath(__file__))
        subprocess.check_call([sys.executable, os.path.join(here, "../../patches/monty/testrom/mkfont.py"), d])
        shapes = {c: [int(k[i:i + 2], 16) for i in range(0, 14, 2)]
                  for k, c in json.load(open(os.path.join(d, "font.json")))["glyphs"].items()}
    red, white, big = b"\xb0\x10\x10", b"\xff\xff\xff", []
    for n in names:
        for r in read(n):
            big += [[p for p in r for _ in range(scale)]] * scale
        big += [[b"\x80\x80\x80"] * len(big[0])] * scale
    w = len(big[0]); s = w // (6 * len(text) + 2); assert s >= 1, "caption too long"
    band = [[red] * w for _ in range(11 * s)]
    x0 = (w - 6 * len(text) * s) // 2
    for i, c in enumerate(text):
        for y, bits in enumerate(shapes.get(c, [0] * 7)):
            for x in range(5):
                if bits >> x & 1:
                    for yy in range(s):
                        for xx in range(s): band[(2 + y) * s + yy][x0 + (6 * i + x) * s + xx] = white
    rows = band + big
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(out, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, len(rows), 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + b"".join(r) for r in rows), 9)) + chunk(b"IEND", b""))
main()
