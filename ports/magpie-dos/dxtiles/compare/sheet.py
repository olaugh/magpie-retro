#!/usr/bin/env python3
"""Every blank mark, both cases, both tile styles at 800x600 light, with names: dxtest's sheets in a page, by headless Chrome, pixel for pixel. sheet.py WORK OUT.png"""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE + '/../tools')
import png, raw2png
WORK, OUT = sys.argv[1:3]; CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
NAMES = ['Inset square', 'Thin circle', 'Color only', 'Tinted disc', 'Tinted tile'] + ['Square, %d' % i for i in (1, 2, 3, 4)] + ['Circle, %d' % i for i in (1, 2, 3, 4)]
o = '<!doctype html><meta charset=utf-8><style>body{margin:0;background:#fff;color:#1b1e24;font:600 11px Helvetica,Arial;width:800px;height:600px;position:relative}div,img{position:absolute;white-space:nowrap}img{image-rendering:pixelated}</style>'
TOP = 46; ROW = 41
for k, opt in enumerate((0, 8)):
    f = '%s/sheet%d' % (WORK, opt); subprocess.check_call([WORK + '/dxtest', '1', '1', str(opt), '0', '0', f + '.raw', 'sheet']); im = raw2png.load(f + '.raw', 800)
    for half in (0, 1):
        x = 1 + half * 218
        for r in range(13): png.save('%s_%d_%d.png' % (f, half, r), [q[x:x + 216] for q in im[r * 40 + 2:r * 40 + 41]])
W = 178                                      # five tiles across fit four times: without the held one
for k, opt in enumerate((0, 8)):
    for half in (0, 1):
        x = 84 + (2 * k + half) * W; o += '<div style="left:%dpx;top:8px;font-size:13px">%s</div><div style="left:%dpx;top:26px">%s</div>' % (x + 3, ('Flat', 'Raised')[k], x + 3, ('Lower case (e)', 'Upper case (E)')[half])
        for r in range(13): y = TOP + r * ROW + (10 if r > 4 else 0) + (4 if r > 8 else 0); o += '<div style="left:%dpx;top:%dpx;width:%dpx;height:39px;background:url(file://%s/sheet%d_%d_%d.png) 0 0 no-repeat"></div>' % (x, y, W, WORK, opt, half, r)
for r, n in enumerate(NAMES): y = TOP + r * ROW + (10 if r > 4 else 0) + (4 if r > 8 else 0); o += '<div style="left:6px;top:%dpx">%s</div>' % (y + 13, n)
open(WORK + '/sheet.html', 'w').write(o)
subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--no-first-run', '--user-data-dir=' + WORK + '/chrome', '--allow-file-access-from-files', '--hide-scrollbars', '--force-device-scale-factor=1', '--window-size=800,600', '--screenshot=' + OUT, 'file://' + WORK + '/sheet.html'], stderr=subprocess.DEVNULL, timeout=50, check=True)
