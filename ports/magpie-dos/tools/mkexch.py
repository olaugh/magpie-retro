# mkexch.py > exch.h: the word exch as narrow as the column of the coordinates, for every size of text. The header is in shared/ of every port with the PC's panel, in magpie-68k/tools/draw and in magpie-68k/st/src
def g(top, h, rows):
    r = [''] * top + rows.split(); r += [''] * (h - len(r)); assert len(r) == h, (rows, len(r)); return [int(x.replace('.', '0').replace('#', '1').ljust(8, '0'), 2) for x in r]
S = [       # name, what for, height; e, x, c, h
('5', 'five high, for the smallest lists', 6, [g(1, 6, '.#. #.# ##. .##'), g(1, 6, '#.# .#. .#. #.#'), g(1, 6, '## #. #. ##'), g(0, 6, '#.. ##. #.# #.# #.#')]),
('8', '320 across', 8, [g(2, 8, '.#. #.# ### #.. .##'), g(2, 8, '#.# #.# .#. #.# #.#'), g(2, 8, '## #. #. #. ##'), g(0, 8, '#.. #.. ##. #.# #.# #.# #.#')]),
('8w', '640 x 200', 8, [g(2, 8, '.###. ##.## ##### ##... .####'), g(2, 8, '##.## ##.## .###. ##.## ##.##'), g(2, 8, '.### ##.. ##.. ##.. .###'), g(0, 8, '##... ##... ####. ##.## ##.## ##.## ##.##')]),
('10', 'the Amiga, 640 x 256', 11, [g(3, 11, '.###. ##.## ##### ##... ##... .####'), g(3, 11, '##.## ##.## .###. .###. ##.## ##.##'), g(3, 11, '.### ##.. ##.. ##.. ##.. .###'), g(1, 11, '##... ##... ####. ##.## ##.## ##.## ##.## ##.##')]),
('12', 'EGA, Hercules', 12, [g(4, 12, '.###. ##.## ##### ##... ##... .####'), g(4, 12, '##.## ##.## .###. .###. ##.## ##.##'), g(4, 12, '.### ##.. ##.. ##.. ##.. .###'), g(1, 12, '##... ##... ##... ####. ##.## ##.## ##.## ##.## ##.##')]),
('14', 'VGA', 14, [g(5, 14, '.##. #..# #..# #### #... #... .###'), g(5, 14, '#...# #...# .#.#. ..#.. .#.#. #...# #...#'), g(5, 14, '.### #... #... #... #... #... .###'), g(2, 14, '#... #... #... ###. #..# #..# #..# #..# #..# #..#')]),
('18', '800 x 600', 18, [g(6, 18, '.###. ##### ##.## ##### ##### ##... ##... ##### .####'), g(6, 18, '##.## ##.## .###. .###. .###. .###. .###. ##.## ##.##'), g(6, 18, '.### #### ##.. ##.. ##.. ##.. ##.. #### .###'), g(2, 18, '##... ##... ##... ##... ####. ##### ##.## ##.## ##.## ##.## ##.## ##.## ##.##')]),
('22', '1024 x 768', 22, [g(8, 22, '.####. ###### ##..## ##..## ###### ###### ##.... ##.... ##.... ###### .#####'), g(8, 22, '##..## ##..## ##..## .####. .####. ..##.. .####. .####. ##..## ##..## ##..##'), g(8, 22, '.#### ##### ##... ##... ##... ##... ##... ##... ##... ##### .####'), g(3, 22, '##.... ##.... ##.... ##.... ##.... #####. ###### ##..## ##..## ##..## ##..## ##..## ##..## ##..## ##..## ##..##')]),
]
print('''/* The word exch before the tiles of an exchange. The usual letters are too wide for the column of the coordinates, so here are narrower ones, e x c h, for every size of text.
   s_play writes "ex"; what draws a play's coordinate draws this instead. Made by magpie-dos/tools/mkexch.py */
#ifndef EXCH_H
#define EXCH_H
#ifndef EXFONT          /* w, h, bits */
#define EXFONT(w, h, b) {w, h, 1, 'a', 4, h, 1, b}
#endif
#ifndef VDATA
#define VDATA
#endif''')
for n, c, h, gl in S:
    if n == '18': print('#ifndef EXSMALL         /* no modes of more than 640 across */')
    print('static const u8 VDATA ex%s_b[%d] = {%s};        /* %s */' % (n, 4 * h, ', '.join('0x%02X' % v for r in gl for v in r), c)); print('static const Font VDATA f_ex%s = EXFONT(8, %d, ex%s_b);' % (n, h, n))
print('''#endif
/* at x, y, where the usual text would be; small: in the smallest letters. Never wider than the widest coordinate */
static void exch(u16 x, u16 y, u8 small, u8 c) { u8 i, a; const Font VDATA *f;
  if (small) { f = &f_ex5; a = 4; } else if (L->adv == 5) { f = &f_ex8; a = 4; }
#ifndef EXSMALL
  else if (L->adv > 10) { f = &f_ex22; a = 8; } else if (L->adv > 8) { f = &f_ex18; a = 7; }
#endif
  else if (L->fh > 12) { f = &f_ex14; a = 5; } else { f = L->fh < 10 ? &f_ex8w : L->fh < 12 ? &f_ex10 : &f_ex12; a = 6; }
  for (i = 0; i < 4; i++) { g_char(x, y, f, 'a' + i, c); x += a == 5 ? a + (i == 1) : a - (i == 2); } }     /* with VGA's thin strokes the x is one wider than the others, elsewhere the c one narrower */
#endif''')
