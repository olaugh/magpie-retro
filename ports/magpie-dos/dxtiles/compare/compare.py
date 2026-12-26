#!/usr/bin/env python3
"""Our squares and tiles beside MAGPIEdx's own, for the sample position, at the same size and place.
   Two pictures of MAGPIEdx's: "picture", board_svg of its board_image.rs, compiled unchanged into oracle/ and drawn by its own resvg code, moved so that its squares
   fall on ours; and "app", its stylesheet main.css round the same position in headless Chrome, on a board as wide as gives squares of our size.
   compare.py WORK, a directory for everything made; needs WORK/oracle (cargo build --release --offline --target-dir) as ORACLE, and WORK/dxtest."""
import os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE + '/../tools')
import png, raw2png
GUI = '/Users/john/sources/dec17-mdx/MAGPIE-points/gui/assets/'; CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
WORK = sys.argv[1]; ORACLE = os.environ.get('ORACLE', WORK + '/oracle/target/release/oracle')
src = open(HERE + '/../dxtest.c').read(); pos = open(HERE + '/../../../samplepos/samplepos.h').read(); bd = re.findall(r'"([.A-Za-z]{15})"', pos)[:15]; bd[5] = bd[5][:10] + 'W' + bd[5][11:]; prem = re.findall(r'"([.1-4]{15})"', src)[:8]
assert len(bd) == 15 and len(prem) == 8 and bd[5] == '.....GULF.WEL..' and bd[10][5:12] == 'OESTrIN'      # turn 16 of the real game, as dxtest draws it
PTS = [1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10]
MODES = [('640', 640, 480, 18, 13, 28, 39), ('800', 800, 600, 22, 17, 35, 48), ('1024', 1024, 768, 26, 21, 45, 59)]
CGP = '/'.join(re.sub(r'\.+', lambda m: str(len(m[0])), r) for r in bd) + ' / 0/0 0'

MARKS = ['inset', 'circle', 'none', 'disc', 'tint']                              # in the order of DX_INSET ...
def words(look): opt, mark = look; return (['raised'] if opt & 8 else []) + (['upper'] if opt & 16 else []) + (['plain'] if opt & 32 else []) + [MARKS[mark]]
def picture(m, th, bold, look=(0, 0)):
    n, w, h, bx, by, p, rt = m; k = p / (568 / 15 + 1); out = '%s/picture%s_%s_%s' % (WORK, '_800' if bold else '', n, th)
    subprocess.check_call([ORACLE, out + '.svg', '800', th, CGP, ','.join(words(look))] + ['10,%d' % c for c in range(5, 12)]); s = open(out + '.svg').read(); W = max(bx, by) + 15 * p + 8
    s = s.replace('width="800" height="800" viewBox="0 0 616 616"', 'width="%d" height="%d" viewBox="%r %r %r %r"' % (W, W, 26 - bx / k, 26 - by / k, W / k, W / k), 1); s = s.replace('<rect width="616" height="616"', '<rect x="-50" y="-50" width="900" height="900"', 1)
    if bold: s = s.replace('font-weight="800"', 'font-weight="800" font-family="Inter ExtraBold"').replace("font-family=\"Inter, '", "font-family=\"Inter, 'Inter SemiBold', '")
    open(out + '.svg', 'w').write(s); subprocess.check_call([ORACLE, 'png', out + '.svg', str(W), str(W), out + '.png']); return png.load(out + '.png')

def app(m, th, states, look=(0, 0)):
    n, w, h, bx, by, p, rt = m; W = 17 + 15 * p; out = '%s/app%s_%s_%s_%d_%d' % (WORK, '_states' if states else '', n, th, *look)
    arrow = '<svg class="arrow%s" viewBox="0 0 24 24"><path d="M4 12h15M13 6l6 6-6 6"/></svg>'
    o = '<!doctype html><html data-theme="%s"><head><meta charset=utf-8><base href="file://%s"><link rel=stylesheet href="main.css"><style>' % (th, GUI)
    for f, file, wt in (('Tiles', 'inter-tiles-800', 800), ('Values', 'inter-values-600', 600), ('Labels', 'inter-labels-600', 600)): o += "@font-face{font-family:'MAGPIE %s';src:url('fonts/%s.woff2');font-weight:%d}" % (f, file, wt)
    o += "@font-face{font-family:Inter;src:url('fonts/inter-labels-600.woff2');font-weight:600;unicode-range:U+41-5A}@font-face{font-family:Inter;src:url('fonts/inter-values-600.woff2');font-weight:600;unicode-range:U+30-39}"
    o += 'body{margin:0;background:var(--panel)}.board-frame{position:absolute;left:%dpx;top:%dpx;width:%dpx}.rack-row{--rack-tile:%dpx!important;position:absolute;left:%dpx;top:%dpx;width:auto;height:auto;padding:0;display:block}.rack-row .rack{justify-content:flex-start}</style></head><body><div class="app %s">' % (bx - 18, by - 18, W, rt, bx, by + 15 * p + 6, ('' if look[0] & 8 else 'tiles-flat ') + ('blanks-upper ' if look[0] & 16 else '') + 'blank-mark-' + MARKS[look[1]])
    o += '<div class="board-frame"><div class="board turn-0 owners-none%s" style="--dim:15"><div class="coord corner"></div>' % (' premium-plain' if look[0] & 32 else '') + ''.join('<div class="coord col-label">%c</div>' % (65 + i) for i in range(15))
    for r in range(15):
        o += '<div class="coord row-label">%d</div>' % (r + 1)
        for c in range(15):
            ch = bd[r][c]; b = prem[min(r, 14 - r)][c]; b = 0 if b == '.' else int(b)
            if ch != '.': o += '<div class="square tile%s%s"><span class=letter>%s</span>%s</div>' % (' last' if r == 10 and 4 < c < 12 else ' draft' if states and (r, c) == (5, 10) else '', ' blank' if ch.islower() else '', ch, '' if ch.islower() else '<span class=value>%d</span>' % PTS[ord(ch) - 65])
            else:
                ar = '' if not states else arrow % '' if (r, c) == (5, 13) else ''
                o += '<div class="square %s%s">%s</div>' % (['', 'dl', 'tl', 'dw', 'tw'][b], ' typing' if ar else '', ar or '<span class=letter>%s</span>' % ['', 'DL', 'TL', 'DW', 'TW'][b])
    o += '</div></div>'
    if states: o += '<div class="rack-row"><div class="rack">' + ''.join('<button class="rack-tile%s%s"><span class=letter>%s</span>%s</button>' % (' blank' if ch == '?' else '', ' held' if i == 1 else '', ch, '' if ch == '?' else '<span class=value>%d</span>' % PTS[ord(ch) - 65]) for i, ch in enumerate('DETU')) + '</div></div>'
    if states: o += ''.join('<span class="drag-tile%s" style="left:%dpx;top:%dpx;width:%dpx;height:%dpx;background:%s;color:#14110c;font-size:%gpx"><span class=letter>%s</span></span>' % (a) for a in (('', bx + 10 * p + 5, by + 11 * p + 9, rt - 1, rt, '#efe3c8', .61 * rt, 'K'), (' invalid-drop', bx + 12 * p + 9, by + 12 * p + 9, p - 1, p - 1, '#bdd7ee', .0389 * W, 'P')))
    open(out + '.html', 'w').write(o + '</div></body></html>')
    subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--no-first-run', '--user-data-dir=' + WORK + '/chrome', '--allow-file-access-from-files', '--hide-scrollbars', '--force-device-scale-factor=1', '--window-size=%d,%d' % (bx + 15 * p + 8, h), '--screenshot=' + out + '.png', 'file://' + out + '.html'], stderr=subprocess.DEVNULL, timeout=50, check=True)
    return png.load(out + '.png')

def ours(i, l, plain, look=(0, 0)):
    n, w = MODES[i][:2]; f = '%s/ours_%s_%d_%d_%d%s.raw' % (WORK, n, l, *look, '_plain' if plain else ''); subprocess.check_call([WORK + '/dxtest', str(i), str(l), str(look[0]), str(look[1]), '0', f] + ['plain'] * plain); return raw2png.load(f, w)

def diff(a, b, m, only=None):
    _, w, h, bx, by, p, _ = m; s = n = near = 0
    for y in range(by, by + 15 * p - 1):
        for x in range(bx, bx + 15 * p - 1):
            if only and not only(bd[(y - by) // p][(x - bx) // p]): continue
            d = [abs(i - j) for i, j in zip(a[y][x], b[y][x])]; s += sum(d); n += 1; near += max(d) <= 12
    return '%5.2f  %5.1f%%' % (s / n / 3, 100 * near / n)

def side(name, th, look):
    """beside each other at 800 x 600: MAGPIEdx left, ours right, whole, then enlarged"""
    m = MODES[1]; a, o = app(m, th, 1, look), ours(1, int(th == 'light'), 0, look); W = 548; pad = [(150, 150, 150)] * 8
    top = [x[:W] + pad + y[:W] for x, y in zip(a, o)]; x0, y0, w, h = 229, 192, 274, 214; z = 2
    big = [png.big([r[x0:x0 + w] for r in t[y0:y0 + h]], z) for t in (a, o)]; low = [x + pad + y for x, y in zip(*big)]
    png.save(HERE + '/../pictures/side_by_side_800x600_%s.png' % name, top + [[(150, 150, 150)] * (2 * W + 8)] * 8 + low)

if __name__ == '__main__':
    if 'sides' not in sys.argv:
        print('the 15 x 15 squares: mean difference a channel (of 255), and pixels where no channel differs by more than 12\n%-26s%-20s%-20s%-20s%-20s%s' % ('', 'ours / app', 'ours / picture', 'ours / picture 800', 'one-bit / app', 'picture 800 / app'))
        for i, m in enumerate(MODES):
            for l, th in enumerate(('dark', 'light')):
                for up in (0, 8):
                    k = (up, 0); o, s, a, p, q = ours(i, l, 1, k), ours(i, l, 1, (up | 1, 0)), app(m, th, 0, k), picture(m, th, 0, k), picture(m, th, 1, k); print('%-26s' % (m[0] + ' ' + th + (' raised' if up else ' flat')) + ''.join('%-20s' % diff(x, y, m) for x, y in ((o, a), (o, p), (o, q), (s, a), (q, a))))
        print('\n800 light, the square of the blank alone, ours / app, ours / picture 800:')
        for mark in range(5):
            for opt in (0, 16, 8, 24): k = (opt, mark); o, a, q = ours(1, 1, 1, k), app(MODES[1], 'light', 0, k), picture(MODES[1], 'light', 1, k); print('  %-28s%-20s%s' % (' '.join(words(k)), diff(o, a, MODES[1], str.islower), diff(o, q, MODES[1], str.islower)))
        k = (32, 0); print('premium squares plain, 800 light: ' + diff(ours(1, 1, 1, k), app(MODES[1], 'light', 0, k), MODES[1]))
    side('light', 'light', (0, 0)); side('light_raised', 'light', (8, 0)); side('dark_raised', 'dark', (8, 0))
