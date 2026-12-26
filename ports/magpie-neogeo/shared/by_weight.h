/* Part of panel.c: the word of a play without brackets (PLAYS STYLED), as MAGPIE's text interface does it. The text stays what s_play makes, VOY(A)gES; here it is only drawn otherwise:
   tiles put down in the heavier letters (vid.l->placed), letters played through in the lighter ones (vid.l->through), in the line's color; a blank a capital in a color of its own */
#ifdef NOWEIGHTS
#define STYLED 0
#define styled 0
#define weighed(x, y, s, room, c, draw, how, last) 0
#define STYLE(on)
#else
#define STYLED (opt.styled && L->placed)
#define STYLE(on) styled = (on);
static u8 styled;               /* head() has just read a play's coordinate, and the word after it is to be drawn so: not an exchange, not a pass */
/* a blank's color: red. Colors of its own only where there are 256; the others have one red, and the heat map takes numbers 14 and 15 of the 16 color modes */
#ifdef BIGMODES
#define BLANKED(c) (vid.bpp < 8 ? T_BAD : (c) == T_MUTED ? T_BLANKM : T_BLANK)
#else
#define BLANKED(c) T_BAD
#endif
/* s at x, y, or only measured: how wide it is. how 0: by weight; 1: each letter as wide as it is, where the cell is too much; 2, 3: no room for weight: the usual letters, the thin ones, and a line under those played through.
   Letters of one kind and color are drawn together (neo.c) */
static u16 weigh(u16 x, u16 y, const char *s, u8 how, u8 c, u8 draw) { static char t[16]; u16 end = x, x0 = x, rx = x, tx = x; u8 ch, w, blank, thr = 0, rb = 0, n = 0, fl; const u8 *f; for (;; s++) { ch = *s; blank = ch >= 'a' && ch <= 'z'; fl = !ch || ch == '(' || ch == ')';
    if (n && (fl || blank != rb || n == 16)) { if (draw) { u8 k = rb ? BLANKED(c) : c; if (how > 1) n_close(rx, y + (how == 3), t, n, k, how - 2, 2); else if (!thr) n_bold(rx, y, t, n, k, how); else if (how) n_close(rx, y, t, n, k, 0, 2); else n_cells(rx, y, t, n, k); } n = 0; }
    if (fl) { if (draw && how > 1 && thr) g_fill(tx, y + 7, end - tx, 1, c); if (!ch) return end - x0; thr = ch == '('; tx = x; continue; } if (blank) ch -= 32; if (!n) { rx = x; rb = blank; } t[n++] = ch;
    f = wids[how == 3 ? 1 : how == 2 || thr ? 0 : 3]; if (how) { end = x + f[ch]; x = end + 1; } else { w = thr ? 0 : 1; end = x + lends[w][ch]; x += advs[w][ch]; } } }
/* the same in room pixels, the first way from how to last that fits; returns how wide, or 0. After 0 and 1 the usual notation has its turn, whole; 2 and 3 are for a word too long for its brackets (fit()) */
static u16 weighed(u16 x, u16 y, const char *s, u16 room, u8 c, u8 draw, u8 how, u8 last) { u16 w; for (; how <= last; how++) if ((w = weigh(0, 0, s, how, 0, 0)) <= room) { if (draw) weigh(x, y, s, how, c, 1); return w; } return 0; }
#endif
