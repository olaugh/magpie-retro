/* A copy of tools/draw/plays.c, and g_grade at its end */
/* A play in a list, one line for each: coordinates in one column, words in the next, figures at the right (draw.h, g_play). After magpie-dos/shared/panel.c (srow, small) and the designs
   of 24 December 2026 for plays by weight: tiles put down bold, letters played through regular in the same color, a blank a capital in a color of its own; brackets nowhere.
   Only the word is ever set closer. Figures all have one width, so columns stand */
#define GY u16
#define GROWS const u8
#include "draw.h"
#include "big.h"
#define L lay
u8 d_styled, play_eqw = 5;
u8 d_styles(void) { return L->placed != 0 && vid.bpp > 1; }
/* how a word is set, from the best way down */
#define W_TIGHT 1               /* each letter as wide as it is */
#define W_SMALL 2               /* five high, capitals four wide */
#define W_THIN 4                /* three wide: N, H and M look alike */
#define W_WEIGHT 8              /* by weight and color, no brackets */
#define W_MID 32                /* with W_WEIGHT and W_SMALL: not bold, for a word with no letter of the board */
#define W_BARE 16               /* brackets left out, only where nothing else fits */
static u16 set(u16 x, u16 y, const char *s, u8 how, u8 c, u8 draw) { const Font *f, *in = L->placed; u16 x0 = x, end = x; u8 w, o, k; char ch;
#if defined(FONTS_ST) || defined(FONTS_ALL)
  const Font *caps = how & W_THIN ? &f_thin320 : &f_small5; if (how & W_SMALL) in = how & W_THIN ? &f_thin320 : how & W_MID ? &f_small5 : &f_bold5; if ((how & (W_THIN | W_SMALL)) == W_THIN) y++;
#endif
  for (; (ch = *s) != 0; s++) { if (ch == '(' || ch == ')') { if (how & W_WEIGHT) {
#if defined(FONTS_ST) || defined(FONTS_ALL)
        if (how & W_SMALL) { in = ch == '(' ? &f_small5 : &f_bold5; continue; }
#endif
        in = ch == '(' ? L->through : L->placed; continue; } if (how & W_BARE) continue; }
    k = c; f = L->text; if (how & W_WEIGHT) { f = in; if (ch >= 'a') { ch -= 32; k = c == T_MUTED ? T_BLANKM : T_BLANK; } }
#if defined(FONTS_ST) || defined(FONTS_ALL)
    else if (how & (W_SMALL | W_THIN)) f = ch >= 'A' && ch <= 'Z' ? caps : &f_thin320;
#endif
    o = g_ink(f, ch, &w); if (!w) continue; if (how & (W_TIGHT | W_SMALL | W_THIN)) { if (draw) g_char(x - o, y, f, ch, k); end = x + w; x = end + 1; } else { if (draw) g_char(x, y, f, ch, k); end = x + o + w; x = o + w >= L->adv ? end + 1 : x + L->adv; } }
  return end - x0; }
/* the ways to try, in their order; the first n of them in one line with the figures, the rest only on a line of its own */
static u8 ways(u8 *v, u8 small, u8 weight, u8 whole, u8 *n) { u8 k = 0, s = small ? W_SMALL : 0; if (weight) { v[k++] = W_WEIGHT | s; if (!s) v[k++] = W_WEIGHT | W_TIGHT; if (s && whole) { v[k++] = W_WEIGHT | W_MID | s; v[k++] = W_WEIGHT | W_THIN | s; } /* no letter of the board in it: weight would tell nothing */ *n = k; } v[k++] = s; if (!s) v[k++] = W_TIGHT; if (L->adv == 5) v[k++] = W_THIN | s; if (!weight) *n = k; v[k++] = W_BARE | (s ? s : W_TIGHT); if (L->adv == 5) v[k++] = W_BARE | W_THIN | s; return k; }
/* figures: by their cells, so that columns stand whatever the last one is */
static u16 figs(u16 x, u16 y, const char *s, u8 small, u8 c, u8 draw) { if (small) return set(x, y, s, W_SMALL, c, draw); if (draw) g_text(x, y, s, c); return g_width(s) - 1; }
#define EXFONT(w, h, b) {w, h, 1, 'a', 4, 1, h, b}
#define EXSMALL
#include "exch.h"
static void coord(u16 x, u16 y, const char *s, u8 small, u8 c) { char b[2]; if (*s == 'e') { exch(x, y, small, c); return; } if (!small) { g_text(x, y, s, c); return; } b[1] = 0; for (; *s; s++) { b[0] = *s; if (IS_PAIR(*s)) { x += set(x, y, "1", W_SMALL | W_THIN, c, 1) + 1; b[0] = '0' + (*s - '['); } x += set(x, y, b, W_SMALL, c, 1) + 1; } }
u8 g_play(u16 y, const char *rank, u8 rw, const char *play, const char *fig, u8 c, u8 cf, u8 how, u8 lines) { u8 small = how & PL_SMALL && L->adv == 5, a = small ? 4 : L->adv, i, k, n, v[10], weight; u16 x = L->panx + L->pad, r = L->panx + L->panw - MARGIN, e = 0, w, w0, room, y2 = y; char co[8], left[10]; const char *q;
  for (i = 0; fig[i] && fig[i] != '\t' && i < 9; i++) left[i] = fig[i]; left[i] = 0; q = fig[i] == '\t' ? fig + i + 1 : 0; if (q) e = play_eqw * a + (small ? 0 : L->adv - (L->adv == 5)); w = w0 = figs(0, 0, left, small, 0, 0);
  if (rw) { if (lines) { u8 z = 0; while (rank[z]) z++; if (small) set(x + rw * a - set(0, 0, rank, W_SMALL, 0, 0) - 1, y, rank, W_SMALL, c, 1); else g_text(x + (rw - z) * a, y, rank, c); } x += rw * a + (small ? 3 : L->adv * 3 / 4); }
  for (i = 0; play[i] && play[i] != ' ' && i < 7; i++) co[i] = play[i]; co[i] = 0; if (!play[i]) { if (lines) coord(x, y, co, small, c); play += i; } else { if (lines) coord(x, y, co, small, c); play += i + 1; x += (small ? 16 : L->adv + L->pair->w + L->adv * 3 / 4) + (*co == 'e' && L->adv == 5); }
  weight = d_styled && d_styles() && co[0] != 'e'; for (i = 0; play[i] && play[i] != '('; i++) ; k = ways(v, small, weight, !play[i], &n); room = r - x; w += e + (small ? 4 : L->adv * 3 / 4); if (!*fig) w = 0;
  if (lines < 2) { u16 one = room > w ? room - w : 0; for (i = 0; i < n; i++) if (set(0, 0, play, v[i], 0, 0) <= one) break; if (!lines) return i < n || how & PL_ONE ? 1 : 2; room = one; } else y2 = y + g_playh(how);
  for (i = 0; i < k; i++) if (set(0, 0, play, v[i], 0, 0) <= room) break; if (i == k) { i--; cuts = 1; cutroom = room; for (n = 0; n < 32 && play[n]; n++) cutword[n] = play[n]; cutword[n] = 0; } set(x, y, play, v[i], c, 1);
  if (q) { figs(r - figs(0, 0, q, small, 0, 0), y2, q, small, cf, 1); r -= e; } if (*fig) figs(r - w0, y2, left, small, cf, 1); return lines; }
/* the review's verdict: a word at the left, no play, as narrow as it has to be, and its two figures under those of the plays, each in a color of its own */
void g_grade(u16 y, const char *s, const char *fig, u8 c, u8 c1, u8 c2, u8 how) { u8 small = how & PL_SMALL && L->adv == 5, i, a = small ? 4 : L->adv, v[4], n = 0; u16 x = L->panx + L->pad, r = L->panx + L->panw - MARGIN, w, e = 0; char left[10]; const char *q;
  for (i = 0; fig[i] && fig[i] != '\t' && i < 9; i++) left[i] = fig[i]; left[i] = 0; q = fig[i] == '\t' ? fig + i + 1 : 0; w = figs(0, 0, left, small, 0, 0); if (q) { e = play_eqw * a + (small ? 0 : L->adv - (L->adv == 5)); figs(r - figs(0, 0, q, small, 0, 0), y, q, small, c2, 1); } if (*fig) { r -= e; figs(r - w, y, left, small, c1, 1); r -= w + (small ? 3 : L->adv / 2); }
  if (small) { v[n++] = W_SMALL; v[n++] = W_SMALL | W_THIN; } else { v[n++] = 0; v[n++] = W_TIGHT; if (L->adv == 5) v[n++] = W_THIN; } for (i = 0; i < n; i++) if (set(0, 0, s, v[i], 0, 0) <= r - x) break; if (i == n) { i--; cuts = 1; cutroom = r - x; for (n = 0; n < 32 && s[n]; n++) cutword[n] = s[n]; cutword[n] = 0; } set(x, y, s, v[i], c, 1); }
