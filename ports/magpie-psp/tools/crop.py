#!/usr/bin/env python3
"""crop.py ZOOM OUT.png IN.png...: PPSSPP's picture of a frame buffer is 512 wide; the screen's 480 of it, larger by whole pixels, several side by side"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../dxtiles/tools')
import png
z = int(sys.argv[1]); a = [[r[:480] for r in png.load(p)[:272]] for p in sys.argv[3:]]; g = (128, 128, 128)
png.save(sys.argv[2], png.big([sum(([g] * 4 * (i > 0) + im[y] for i, im in enumerate(a)), []) for y in range(272)], z))
