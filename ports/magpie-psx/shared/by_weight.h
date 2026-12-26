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
/* s at x, y, or only measured: how wide it is. how 0: by weight; 1: each letter as wide as it is, where the cell is too much; 2, 3: no room for weight: the usual letters, the thin ones (CGA 320x200), and a line under those played through */
static u16 weigh(u16 x, u16 y, const char *s, u8 how, u8 c, u8 draw) { const Font VDATA *g; u16 m, end = x, x0 = x; u8 sh, w, k, ch, thr = 0; for (; (ch = *s) != 0; s++) { if (ch == '(' || ch == ')') { thr = ch == '('; continue; } k = c; if (ch >= 'a') { ch -= 32; k = BLANKED(c); }
    g = how == 3 ? &f_thin320 : how == 2 ? L->text : thr ? L->through : L->placed; if (how < 2 && g == L->text && L->odd && ch == L->odd->first) g = L->odd; if (!(m = bitsof(g, ch))) continue; for (sh = 0; !(m & 0x8000U); sh++) m <<= 1; for (w = 0; m; w++) m <<= 1;
    if (draw) { g_char(how ? x - sh : x, y + (how == 3), g, ch, k); if (how > 1 && thr) g_fill(x, y + L->fh - 1, w + (s[1] != ')'), 1, c); } if (how) { end = x + w; x = end + 1 + (L->fh > 14); } else { end = x + sh + w; x += sh + w >= L->adv ? sh + w + 1 : L->adv; } } return end - x0; }
/* the same in room pixels, the first way from how to last that fits; returns how wide, or 0. After 0 and 1 the usual notation has its turn, whole; 2 and 3 are for a word too long for its brackets (fit()) */
static u16 weighed(u16 x, u16 y, const char *s, u16 room, u8 c, u8 draw, u8 how, u8 last) { u16 w; for (; how <= last; how++) if ((w = weigh(0, 0, s, how, 0, 0)) <= room) { if (draw) weigh(x, y, s, how, c, 1); return w; } return 0; }
#endif
