/* The panel beside the board, in every mode by its line of screen/layout.c. It is a list of rows; each remembers what it showed, and only those that change are drawn.
   Rows that can be clicked say so with reg(). Nothing is ever cut: a text too long is set closer, then in the thin letters (CGA 320x200), then without its parentheses (by_weight.h: with a line under what they held). */
#include "app.h"
#ifdef HOST
#include <stdio.h>
#endif
#include "sim.h"
#include "input.h"
#include "heat.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#define L vid.l
#define BOTTOM PANBOT
#define BELOW 4
#ifdef N64UI                    /* the pad's buttons as they look, in the hints and the list of keys */
#include "../wii/pad.h"
static const u16 signs[2][S_LAST - S_FIRST + 1][13] = {      /* 11 or 13 wide, 13 high, with the letter or the arrow left out */
#include "../wii/signs.h"
};
static const u8 signc[S_LAST - S_FIRST + 1] = {0x82, 0x83, 0x84, 0x84, 0x86, 0x86, 0x86, 0x86, 0x85, 0x84, 0x84, 0x84, 0x84, 0x84, 0x84};         /* the GameCube pad's own: video_wii.c. The others' buttons are all of one color */
/* the texts name the buttons as a GameCube pad has them; here they become those of what is held: start, A, B, X, Y, C up, down, left, right, Z, L, R */
static const char onpads[3][13] = {S_PLUS S_A S_B S_1 S_2 S_CU S_CD S_CL S_CR S_MINUS S_CL S_CR, S_PLUS S_2 S_1 S_B S_A S_CU S_CD S_CL S_CR S_MINUS S_CL S_CR, S_PLUS S_A S_B S_X S_Y S_CU S_CD S_CL S_CR S_MINUS S_L S_R};
#define REMOTE (in_kind <= H_SIDE)
static u8 signof(char c) { u8 k = c - 0x10; return (k < 12 && in_kind < H_GC ? onpads[in_kind][k] : c) - S_FIRST; }
#endif
u16 cut; Region regs[48]; u8 nregs, screen_wide;
void reg(s16 x, s16 y, s16 w, s16 h, u8 kind, u8 val, u8 mods) { Region *r; if (nregs >= 48) return; r = &regs[nregs++]; r->x = x; r->y = y; r->w = w; r->h = h; r->kind = kind; r->val = val; r->mods = mods; }
/* ---- text ---- */
static u16 bitsof(const Font VDATA *f, char ch) { const u8 VDATA *b; u8 i, k = (u8)(ch - f->first); u16 m = 0; if (k >= f->n) return 0; b = f->bits + (u16)k * f->size; for (i = 0; i < f->h; i++) { m |= (u16)*b << 8; if (f->stride > 1) m |= b[1]; b += f->stride; } return m; }
#define CARET 127               /* in the move box: a bar under the line, drawn here, since '_' is row 14 */
static u16 across;              /* how far the last put() went, in whole cells */
/* level 0: as set, and a letter as wide as its cell (CGA 320x200: M, W) one pixel wider; 1: each letter as wide as it is; 2: the same in thin letters, if the mode has them */
static u16 put(u16 x, u16 y, const char *s, u8 lv, u8 c, u8 c2, u8 draw) { const Font VDATA *f = lv == 2 ? &f_thin320 : L->text; u16 x0 = x, m, end = x; u8 sh, w; if (lv == 2) y++; for (; *s; s++) { if (*s == ' ') { if (c2 != 255) c = c2; x += lv ? (lv == 2 ? 2 : L->adv / 2 + (L->adv > 6)) : L->adv; continue; }
#ifdef N64UI
    if ((u8)(*s - 0x10) <= S_LAST - 0x10) { u8 k = signof(*s), i, b[26], w2 = vid.mode ? 13 : 11; if (draw) { const u16 *g = signs[vid.mode != 0][k]; for (i = 0; i < 13; i++) { b[i * 2] = g[i] >> 8; b[i * 2 + 1] = (u8)g[i]; } g_glyph(x, y + (L->fh + 1 - 13) / 2, b, 16, 13, in_kind < H_GC ? 0x84 : signc[k]); } end = x + w2; x += S_WIDE; continue; }
#endif
    if (*s == CARET) { u8 t = 1 + (L->fh > 14); w = lv == 2 ? 3 : L->adv - 1; if (draw) g_fill(x, y - (lv == 2) + L->fh - (L->fh > 8) - t, w, t, c); end = x + w; x = end + 1; continue; }
    if (IS_PAIR(*s)) { if (draw) g_char(x, y, L->pair, *s, c); x += L->pair->w; end = x - 1; continue; }        /* 10 to 15 are never set closer */
    m = bitsof(f, *s); sh = 0; w = 0; if (m) while (!(m & 0x8000U)) { m <<= 1; sh++; } while (m) { m <<= 1; w++; } if (!lv) { if (draw) g_char(x, y, f, *s, c); end = x + sh + w; x += L->adv + (sh + w >= L->adv) - 2 * (*s == '.' && !screen_wide); } else { if (draw) g_char(x - sh, y, f, *s, c); end = x + w; x = end + 1 + (L->fh > 14); } } across = x - x0; return end - x0; }
#include "by_weight.h"
#ifndef BIGMODES
#define EXSMALL
#endif
#include "exch.h"
/* room pixels at x: how wide it came out. level: how it was set, 2 and more if in thin letters or without its parentheses */
static u16 fit(u16 x, u16 y, const char *s, u16 room, u8 c, u8 c2, u8 right, u8 draw, u8 *level) { static char bare[40]; u8 lv, i, pass, last = screen_wide ? 1 : 2; u16 w = 0; for (pass = 0; pass < 2; pass++) { for (lv = 0; lv <= last; lv++) if ((w = put(0, 0, s, lv, 0, 255, 0)) <= room) { if (level) *level = lv + 2 * pass; if (right && !lv) { w = across - 1; if (w > room) w = room; } if (draw) { put(right ? x + room - w : x, y, s, lv, c, c2, 1); } return w; }       /* figures in columns: by their cells, not by how wide the last one is */ if (!pass) { if (styled && (w = weighed(x, y, s, room, c, draw, 2, last + 1)) != 0) { if (level) *level = 3; return w; } for (i = 0; *s; s++) if (*s != '(' && *s != ')') bare[i++] = *s; bare[i] = 0; s = bare; } }
  if (draw) { cut++;
#ifdef HOST
  printf("cut: '%s' %u wide, room %u\n", s, w, room);
#endif
   put(x, y, s, last, c, c2, 1); } if (level) *level = 9; return w; }
/* capitals five high for the list of plays in CGA 320x200: four wide where the thin ones are three, so that N, H, M, U and W are told apart */
static const u8 VDATA small5[26][5] = {
{0x60,0x90,0xF0,0x90,0x90},{0xE0,0x90,0xE0,0x90,0xE0},{0x70,0x80,0x80,0x80,0x70},{0xE0,0x90,0x90,0x90,0xE0},{0xF0,0x80,0xE0,0x80,0xF0},{0xF0,0x80,0xE0,0x80,0x80},{0x70,0x80,0xB0,0x90,0x70},
{0x90,0x90,0xF0,0x90,0x90},{0xE0,0x40,0x40,0x40,0xE0},{0x30,0x10,0x10,0x90,0x60},{0x90,0xA0,0xC0,0xA0,0x90},{0x80,0x80,0x80,0x80,0xF0},{0x88,0xD8,0xA8,0x88,0x88},{0x90,0xD0,0xB0,0x90,0x90},
{0x60,0x90,0x90,0x90,0x60},{0xE0,0x90,0xE0,0x80,0x80},{0x60,0x90,0x90,0xA0,0x50},{0xE0,0x90,0xE0,0xA0,0x90},{0x70,0x80,0x60,0x10,0xE0},{0xE0,0x40,0x40,0x40,0x40},{0x90,0x90,0x90,0x90,0x60},
{0xA0,0xA0,0xA0,0xA0,0x40},{0x88,0x88,0xA8,0xD8,0x88},{0x90,0x90,0x60,0x90,0x90},{0xA0,0xA0,0x40,0x40,0x40},{0xF0,0x10,0x60,0x80,0xF0},
};
const Font VDATA f_small5 = {5, 5, 1, 65, 26, 5, 1, &small5[0][0]};
/* the same line in small letters: thin says whether the capitals are the thin ones too. Figures are all three wide, so columns stand */
static u16 small(u16 x, u16 y, const char *s, u8 thin, u8 c, u8 draw) { u16 x0 = x, m; u8 sh, w; char ch; const Font VDATA *f; for (; (ch = *s) != 0; s++) { if (ch == ' ') { x += 3; continue; } if (IS_PAIR(ch)) { x += small(x, y, "1", 1, c, draw) + 1; ch = '0' + (ch - '['); } f = ch >= 'A' && ch <= 'Z' && !thin ? &f_small5 : &f_thin320; if (ch == '0') ch = 'O';        /* the thin 0 has a bar across it and reads as an 8 */ m = bitsof(f, ch);
  sh = 0; w = 0; if (m) while (!(m & 0x8000U)) { m <<= 1; sh++; } while (m) { m <<= 1; w++; } if (draw) g_char(x - sh, y, f, ch, c); x += w + 1; } return x > x0 ? x - x0 - 1 : 0; }
/* ---- rows ---- */
#define NROWS 44
static struct { u16 y, sum, sum2; u8 h; } rc[NROWS]; static u8 nr; static u16 ry, tail;
void panel_all(void) { u8 i; for (i = 0; i < NROWS; i++) rc[i].h = 0; tail = 0xFFFF; }
static u16 hsum, hsum2; static void h8(u8 v) { hsum = (u16)((hsum << 5 | hsum >> 11) ^ v) + 0x9E37U; hsum2 = (u16)(hsum2 * 3 + hsum); } static void hs(const char *s) { while (*s) h8((u8)*s++); h8(0); }
/* does this row have to be drawn? Clears it if so */
static u8 fresh(u8 h, u8 bg, u8 stripe) { u8 i = nr++; h8(bg); h8(stripe);
#ifdef N64UI
  h8(in_kind);
#endif
 if (i < NROWS && rc[i].y == ry && rc[i].h == h && rc[i].sum == hsum && rc[i].sum2 == hsum2) { hsum2 = 0; return 0; } if (i < NROWS) { rc[i].y = ry; rc[i].h = h; rc[i].sum = hsum; rc[i].sum2 = hsum2; } hsum2 = 0;
  g_fill(L->panx, ry, L->panw, h, bg); if (stripe != 255) g_fill(L->panx, ry, L->adv / 5 + 1, h, stripe); return 1; }
#define TX (L->panx + L->pad)
#define TW (L->panw - L->pad - (L->pad + 1) / 2 - (L->w > 320 ? 2 : 0))        /* figures at the right keep a margin; 320 has no room for more */
static u8 off(u8 h) { return (h - L->fh + 1) / 2; }
/* A play's line is made of a rank, \1, a coordinate, a tab, and the word (s_play). Rank and coordinate stand in columns of their own, always as set: only the word is ever squeezed.
   head() draws the two and returns where the word starts, after the widest coordinate there is */
static u16 head(u16 y, const char **s, u8 c, u8 draw) { char b[8]; u8 n = 0; u16 x = 0; const char *q; STYLE(0) for (q = *s; *q && n < 7; q++) if (*q > '\t') b[n++] = *q; else { b[n] = 0; STYLE(STYLED && *q == '\t' && *b != 'e') if (*b == 'e') { if (draw) exch(TX + x, y, 0, c); } else put(TX + x, y, b, 0, c, 255, draw); x += *q == '\t' ? L->adv + L->pair->w + L->adv * 3 / 4 + (*b == 'e' && L->adv == 5) : (n + 1) * L->adv - 2 * !screen_wide; n = 0; *s = q + 1; } return x; }
/* the least gap between a word and its figures: most of a letter, so that they never read as one */
#define GAP (L->adv * 3 / 4 + 1)
static u8 eqcol = 255;          /* the color of the second column, if not the first one's */
static u8 eqc = 4;              /* how many figures wide the equities of the list are; moves() sets it */
/* the text on the right: one, or two in columns with a tab between them, as winning chances and equity; a whole letter's cell lies between those. Returns the room it takes, the gap before it too */
static u16 tail2(u16 y, const char *b, u8 c, u8 draw) { char a[12]; u8 i; u16 f, r, w = 0; const char *q; for (q = b; *q && *q != '\t'; q++) ; if (!*b) return 0; if (!*q) return fit(TX, y, b, TW, c, 255, 1, draw, 0) + GAP;
  for (i = 0; b[i] != '\t'; i++) a[i] = b[i]; a[i] = 0; r = eqc * L->adv - (screen_wide ? 0 : 2); f = r + (screen_wide ? L->adv : 4); fit(TX + TW - r, y, q + 1, r, eqcol == 255 ? c : eqcol, 255, 1, draw, 0); r = TW - f; w = fit(TX, y, a, r, c, 255, 1, draw, 0); return f + w + GAP; }
/* a row with a text left and one right */
static void row(u8 h, const char *a, u8 ca, const char *b, u8 cb, u8 bg, u8 stripe) { u16 w = 0; hsum = h; hs(a); h8(ca); hs(b); h8(cb); h8(eqc | STYLED << 7); h8(eqcol); if (fresh(h, bg, stripe)) { u16 y = ry + off(h); u16 x = head(y, &a, ca, 1); w = tail2(y, b, cb, 1); if (*a && !(styled && weighed(TX + x, y, a, TW - w - x, ca, 1, 0, 1))) { u8 lv = 0; if (w) fit(0, 0, a, TW - w - x, 0, 255, 0, 0, &lv); if (lv == 9) w -= GAP / 2; fit(TX + x, y, a, TW - w - x, ca, 255, 0, 1, 0); } }        /* half the gap rather than a cut */ ry += h; }
/* a play in small letters, with its figures: one line; two only if the word does not fit in the thinnest letters */
#define SMALLH (7 + STYLED)     /* styled: room for the line, which must not touch the letters */
#ifdef NOWEIGHTS
#define smallp(x, y, s, play, thin, c, draw) small(x, y, s, thin, c, draw)
#else
/* styled, a play: no brackets; these letters are too small for weights, so those played through have a line under them. Blanks are red capitals */
static u16 smallp(u16 x, u16 y, const char *s, u8 play, u8 thin, u8 c, u8 draw) { u16 x0 = x, w; u8 thr = 0, blank; char t[2]; if (!STYLED || !play) return small(x, y, s, thin, c, draw); t[1] = 0;
  for (; *s; s++) { if (*s == '(' || *s == ')') { thr = *s == '('; continue; } blank = *s >= 'a'; t[0] = blank ? *s - 32 : *s; w = small(x, y, t, thin, blank ? BLANKED(c) : c, draw); if (draw && thr) g_fill(x, y + 6, w + (s[1] && s[1] != ')'), 1, c); x += w + 1; } return x > x0 ? x - x0 - 1 : 0; }
#endif
static u8 srow(const char *a, u8 ca, const char *b, u8 cb, u8 bg, u8 stripe, u8 two, u8 draw) { static char p[24], q[12]; u8 i, j, thin; u16 x = 0, e, w, room; const char *t = a; for (i = 0; *t && *t != '\t' && i < 23; t++) p[i++] = *t; p[i] = 0; if (*t) { t++; x = 16; } else { t = a; p[0] = 0; }
  if (*p == 'e') x++; for (i = 0; b[i] && b[i] != '\t'; i++) q[i] = b[i]; q[i] = 0; e = b[i] ? eqc * 4 : 0; w = small(0, 0, q, 0, 0, 0); room = TW - x - e - w - (e ? 4 : 0) - (*b ? 4 : 0); thin = smallp(0, 0, t, x != 0, 0, 0, 0) > room; j = thin && smallp(0, 0, t, x != 0, 1, 0, 0) > room; if (!draw) return 1 + j;
  if (two < 2) j = 0; hsum = 700 + j; hs(a); h8(ca); hs(b); h8(cb); h8(eqc | STYLED << 7); h8(eqcol); if (fresh(SMALLH + j * SMALLH, bg, stripe)) { u16 y = ry + 1, y2 = y + j * SMALLH; if (j && (thin = smallp(0, 0, t, x != 0, 0, 0, 0) > TW - x) != 0 && smallp(0, 0, t, x != 0, 1, 0, 0) > TW - x) { static char bare[24]; u8 k = 0; for (; *t; t++) if (*t != '(' && *t != ')' && k < 23) bare[k++] = *t; bare[k] = 0; t = bare; thin = smallp(0, 0, t, x != 0, 0, 0, 0) > TW - x; if (smallp(0, 0, t, x != 0, thin, 0, 0) > TW - x) cut++; } if (*p == 'e') exch(TX, y, 1, ca); else small(TX, y, p, 0, ca, 1); smallp(TX + x, y, t, x != 0, thin, ca, 1); if (e) { u16 v = small(0, 0, b + i + 1, 0, 0, 0); small(TX + TW - v, y2, b + i + 1, 0, eqcol == 255 ? cb : eqcol, 1); small(TX + TW - e - 4 - w, y2, q, 0, cb, 1); } else if (*b) small(TX + TW - w, y2, q, 0, cb, 1); } ry += SMALLH + j * SMALLH; return 1 + j; }
static void line1(const char *s, u8 c) { row(L->rowh, s, c, "", 0, T_PANEL, 255); }
static void gap(u8 h) { if (h) row(h, "", 0, "", 0, T_PANEL, 255); }
static void rule(void) { u8 h = L->rowh / 2 + 1; hsum = 77; if (fresh(h, T_PANEL, 255)) g_fill(L->panx + 2, ry + h / 2, L->panw - 4, L->sh >= 40 ? 2 : 1, T_LINE); ry += h; }
/* the rule over a list: with a small arrow at the right if the list goes on above what is shown, and one if below */
static void rulemore(u8 up, u8 down) {
#ifdef N64UI
  static const u8 a[4] = {0x10, 0x38, 0x7C, 0xFE}, b[4] = {0xFE, 0x7C, 0x38, 0x10}; u8 h = L->rowh / 2 + 1; u16 x = L->panx + L->panw - 12; hsum = 78 + up + 2 * down; if (!up && !down) { rule(); return; } if (fresh(h, T_PANEL, 255)) { g_fill(L->panx + 2, ry + h / 2, L->panw - 28, 1, T_LINE); if (up) g_bits(x - 10, ry + 1, a, 4, T_AMBER); if (down) g_bits(x, ry + 2, b, 4, T_AMBER); } ry += h;
#else
  (void)up; (void)down; rule();
#endif
  }
/* While a simulation runs this rule is a bar: how much of its time (simroom) or its samples (simto) is gone; without a limit, how far it has come to the next mark, SIMFIRST samples and twice as many each time. In the
   summary the time of all the turns together */
#ifndef SIMFIRST
#define SIMFIRST 25
#endif
static u8 barnr = 255; static u16 bary;
extern u8 summing;
static u16 barpart(u16 w) { u32 a = 0, b = 0; u16 n, r = simroom(); u8 i; if (side == P_MOVES) { u16 g; if (!simming) return 0xFFFF; if (r) { a = simat; b = r; } else if (simto) { a = sim.n; b = simto; } else { for (g = SIMFIRST; g <= sim.n && g < SIMMAX; g = g > SIMMAX / 2 ? SIMMAX : g * 2) ; a = sim.n; b = g; } }
  else { if (side != P_SUM || phase != 2 || (!r && !simnext(0, 1)) || passed || hadplies != plies) return 0xFFFF; for (i = 0; i < G.n; i++) if (whose(i) == you && G.t[i].rank && G.j[i].how != J_SOLVED) { if (r) { n = had[i >> 1]; if (n < r && summing == i) n += simat; } else { r = simwant(i); n = had[i >> 1] == 0xFFFF ? r : summing == i && sim.turn == i && sim.n > G.j[i].n ? sim.n : G.j[i].n; } a += n < r ? n : r; b += r; r = simroom(); } if (a >= b) return 0xFFFF; }
  return a >= b ? w : (u16)(a * w / b); }
static void simrule(void) { u8 h = L->rowh / 2 + 1, t = L->sh >= 40 ? 2 : 1, y = h / 2; u16 p = barpart(L->panw - 4); barnr = nr; bary = ry; if (p == 0xFFFF) { rule(); return; } hsum = p + 2000; if (fresh(h, T_PANEL, 255)) { g_fill(L->panx + 2 + p, ry + y, L->panw - 4 - p, t, T_LINE); if (p) g_fill(L->panx + 2, ry + y - 1, p, t + 2, T_BLUE); } ry += h; }
void sim_bar(void) { u8 k = nr; if (simroom() && (simming || summing != 255)) simat = simgone(); u16 y = ry; if (barnr == 255 || (side != P_MOVES && side != P_SUM)) return; nr = barnr; ry = bary; simrule(); nr = k; ry = y; }
static u16 ph(void) { u16 a = PANBOT - 4 * L->rowh - 1; return L->panh < a ? L->panh : a; }
static u16 left(void) { u16 p = ph(); return ry < p ? p - ry : 0; }
static char keep[40]; static void keepline(void) { u8 i; for (i = 0; i < 40; i++) keep[i] = line[i]; }
/* ---- the parts ---- */
static u8 clocked(void) { return G.timed && side != P_TITLE && side != P_MOVES && side != P_SUM && !G.over; }
/* the scores are those of a turn that is looked at. With the heat map also on its page, and on any other over a review */
#ifdef HEATMAP
#define LOOKING (side == P_MOVES || viewn != 255 || heat_look)
#else
#define LOOKING (side == P_MOVES || viewn != 255)
#endif
static void scores(void) { u8 p, who, on, h = (u8)L->scoreh; s16 v, sc; extern s16 shown[2];
  for (p = 0; p < 2; p++) { u8 m = 0, bg; who = p ? 1 - ONE : ONE; on = (watching && viewn != 255 ? whose(viewn) : G.turn) == who && !G.over && side != P_MOVES; bg = on ? T_SEL : T_PANEL; sc = LOOKING ? shown[who] : G.score[who]; v = G.left[who];
    hsum = 500; h8(who); h8((u8)sc); h8((u8)(sc >> 8)); if (clocked()) { h8((u8)v); h8((u8)(v >> 8)); } else h8(99); if (fresh(h - 2, bg, p ? T_P2 : T_P1)) { u16 y = ry + off(h - 2); put(TX, y, who_is(who), 0, T_TEXT, 255, 1); s_start(); s_num(sc, 0); fit(TX, y, line, TW, T_TEXT, 255, 1, 1, 0);
      if (clocked()) { s_start(); if (v < 0) { s_ch('-'); v = -v; } while (v >= 60) { v -= 60; m++; } s_num(m, m < 10 ? 2 : 0); s_ch(':'); s_ch('0' + (u8)v / 10); s_ch('0' + (u8)v % 10); { u8 c = G.left[who] < 60 ? T_BAD : on ? T_TEXT : T_MUTED; if (watching && !screen_wide) fit(TX + 44, y, line, 26, c, 255, 1, 1, 0); else put(TX + (screen_wide ? 9 : 8) * L->adv, y, line, 0, c, 255, 1); } } }        /* CGA 320x200: a clear gap between MAGPIE 1 and its clock */
    ry += h - 2; hsum = 3; fresh(2, T_BG, 255); ry += 2; } gap(L->rowh / 4); }
static void letters(const u8 *c, u8 col) { u8 i, j, n; s_start(); for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; for (n = 0; n < c[i]; n++) { if ((u16)(ln + 1) * L->adv > TW) { line1(line, col); s_start(); } s_ch(i ? '@' + i : '?'); } } if (ln) line1(line, col); }
static u8 uns[27];
static void history(void) { u8 i, n; u16 y = ry; s_start(); s_num(G.nbag, 0); s_str(" IN BAG"); line1(line, T_MUTED); if (!G.over && (u16)unseen(uns) * L->adv <= TW) letters(uns, T_AMBER); if (!G.over) reg(L->panx, y, L->panw, ry - y, REG_ITEM, 254, 0); rule(); n = (u8)(left() / L->rowh); i = G.n > n ? G.n - n : 0; if (viewn != 255 && viewn < i) i = viewn; top_row = i;
  for (; i < G.n && n; i++, n--) { const Play *p = &G.t[i].p; u8 mine = whose(i) == ONE, c = viewn == i || mine || watching ? T_TEXT : T_MUTED; hidden = !mine && !G.over && !watching; s_start(); s_play(p); hidden = 0; keepline(); s_start(); s_num(p->score, 0); reg(L->panx, ry, L->panw, L->rowh, REG_ITEM, i, 0); row(L->rowh, keep, c, line, c, viewn == i ? T_SEL : T_PANEL, mine ? T_P1 : T_P2); } }
#ifdef HEATMAP
/* a tenth of a percent is of use only where there are few */
static void s_hot(void) { s_start(); if (heat_hot && heat_hot < 100) { s_num(heat_hot / 10, 0); s_ch('.'); s_ch('0' + heat_hot % 10); } else s_num((heat_hot + 5) / 10, 0); s_ch('%'); }
/* what the board shows, the scale from cool to hot, and how often the hottest square was covered; of how many samples, while they are too few to trust */
static void heatrow(void) { u16 a, b, y = ry; if (heat_state == 2) { line1("NO HEAT MAP", T_MUTED); return; } if (!heat_state) return; s_start(); s_str(opt.heatseven ? "BINGOS, PLY " : "HEAT, PLY "); s_num(heat_ply + 1, 0); keepline(); s_hot(); if (heat_n < 100 && L->w > 320) { s_str(" OF "); s_num(heat_n, 0); } hsum = 600; hs(keep); hs(line);
  if (fresh(L->rowh, T_PANEL, 255)) { b = fit(TX, y + off(L->rowh), line, TW, T_TEXT, 255, 1, 1, 0) + L->adv / 2 + 1; a = fit(TX, y + off(L->rowh), keep, TW - b, T_MUTED, 255, 0, 1, 0) + L->adv; if (a + b + 2 * L->adv < TW) { u8 d = vid.bpp == 8 ? 3 : 4; heat_scale(TX + a, y + L->rowh / d, TW - a - b, L->rowh - 2 * (L->rowh / d)); }; }
  reg(L->panx, ry, L->panw, L->rowh, REG_KEY, 'h', MOD_CTRL); ry += L->rowh; }
#ifdef N64UI
#define ESCSIM S_B ", THEN " S_A
#define ESCENTER S_B ", THEN " S_A
#else
#define ESCSIM "ESC, THEN CTRL+M"
#define ESCENTER "ESC, THEN ENTER"
#endif
/* under the heat map's menu */
static void why(const char *a, const char *b) { rule(); line1("NO HEAT MAP:", T_TEXT); line1(a, T_MUTED); if (b) line1(b, T_MUTED); }
static void heatpage(void) { u8 h = L->rowh; if (opt.noheat) return; if (heat_state == 2) { if (heat_room(at)) why("NO TILES YET", simming ? 0 : ESCSIM); else why("TOO LITTLE MEMORY", 0); return; }
  if (!heat_state) { if (sim.n && sim.arms && sim.turn == at) why("PLAY HAS NO ITERS", 0); else if (simming) why("SIMMING", 0); else if (G.t[at].rank) why("TURN NOT SIMULATED.", ESCSIM); else why("TURN NOT RATED.", ESCENTER); return; } rule(); line1("THE HOTTEST SQUARE", T_MUTED); s_hot(); keepline(); s_start(); s_str(opt.heatseven ? "HAS A BINGO IN" : "GETS A TILE IN"); { char t[16]; u8 i; for (i = 0; (t[i] = line[i]) != 0; i++) ; for (i = 0; (line[i] = keep[i]) != 0; i++) ; row(h, t, T_MUTED, line, T_TEXT, T_PANEL, 255); } s_start(); s_str("OF "); s_num(heat_n, 0); s_str(heat_n == 1 ? " ITER" : " ITERS"); line1(line, T_MUTED);
  hsum = 601; if (fresh(h, T_PANEL, 255)) heat_scale(TX, ry + h / 4, TW, h / 2); ry += h; }
#endif
static void menu(void) { u8 i, n = mn + (side == P_TITLE ? 2 : 0), h = L->menuh; line1(mtitle, T_AMBER); rule(); while (h > L->rowh && (u16)n * h > left()) h--; for (i = 0; i < mn; i++) { reg(L->panx, ry, L->panw, h, REG_ITEM, i, 0); row(h, mitem[i], i == msel ? T_TEXT : T_MUTED, "", 0, i == msel ? T_SEL : T_PANEL, i == msel ? T_BLUE : 255); }
#ifdef HEATMAP
  if (mtitle == heat_title) heatpage();
#endif
  }
static void tracking(void) { s_start(); s_num(unseen(uns), 0); s_str(" UNSEEN"); line1(line, T_AMBER); rule(); letters(uns, T_TEXT); }
static const u8 gcol[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD}; static const char *const gname[5] = {"BEST", "GOOD", "INACCURACY", "MISTAKE", "BLUNDER"};
/* does a play's line (keep) need a second one for its figures (line)? By weight: rather a second line than brackets, but not both */
static u8 lines(void) { u8 lv; const char *a = keep; u16 w = tail2(0, line, 0, 0), x = head(0, &a, 0, 0); if (styled) { if (weighed(0, 0, a, TW - w - x, 0, 0, 0, 1)) return 1; if (weighed(0, 0, a, TW - x, 0, 0, 0, 1)) return 2; } w += x; fit(0, 0, a, TW - w, 0, 255, 0, 0, &lv); return lv > 1 + !screen_wide ? 2 : 1; }        /* CGA 320x200: thin letters rather than a second line */
static void pairrow(u8 two, u8 c, u8 c2, u8 bg, u8 st) { if (two > 1) { row(L->rowh, keep, c, "", 0, bg, st); row(L->rowh, "", 0, line, c2, bg, st); } else row(L->rowh, keep, c, line, c2, bg, st); }
static void s_10(s16 w) { s_num(w / 10, 0); s_ch('.'); s_ch('0' + (u8)(w % 10)); }
/* what turn i gave up: winning chances, or points if they are what it is graded by */
static void s_loss(u8 i) { const Judge *j = &G.j[i]; if ((j->how & J_DECIDED) || (j->how == J_SOLVED && !j->w)) s_eq(-j->p, 0); else { if (j->w) s_ch('-'); s_10(j->w); s_ch('%'); } }
static void pair(const char *a, u8 c) { row(L->rowh, a, c, line, c, T_PANEL, 255); }
/* line i of the worst turns, put into keep and line; returns how many rows it takes */
static u8 worst(u8 i) { u8 k = sum.worst[i - 1], q, wd = 0; for (q = 0; q < sum.nworst; q++) if (sum.worst[q] > 8) wd = 2; s_start(); s_num(k + 1, wd); s_ch('\1'); s_play(&G.t[k].p); keepline(); s_start(); s_loss(k); return lines(); }
static void summary(void) { u8 i; if (!phase) { history(); return; } line1(phase == 1 ? "REVIEWING" : watching ? who_is(you) : "YOUR GAME", T_AMBER); simrule();
  if (phase == 1) { u16 w = L->panw - 8, d = todo ? (u16)((u32)w * done / todo) : 0; hsum = d + 1000; if (fresh(10, T_PANEL, 255)) { g_fill(L->panx + 4, ry + 2, w, 5, T_LINE); if (d) g_fill(L->panx + 4, ry + 2, d, 5, T_BLUE); } ry += 10; }
  for (i = 0; i < 5; i++) { s_start(); s_num(sum.count[i], 0); pair(gname[i], gcol[i]); } gap(2); s_start(); s_10(sum.w); s_ch('%'); pair("WIN% LOST", T_TEXT); s_start(); s_eq(sum.lost, 0); pair("POINTS LOST", T_TEXT);
  rule();
  if (phase == 1) return;
  if (left() > (u16)(sum.nworst + 2) * L->rowh) line1("BIGGEST MISTAKES", T_MUTED);
  { u8 n = (u8)(left() / L->rowh), h; for (i = msel; ; i--) { h = i ? worst(i) : 1; if (h > n) { i++; break; } n -= h; if (!i) break; } n = (u8)(left() / L->rowh); for (; i <= sum.nworst; i++) { u8 bg = i == msel ? T_SEL : T_PANEL, st = i == msel ? T_BLUE : 255; h = i ? worst(i) : 1; if (h > n) break; n -= h; reg(L->panx, ry, L->panw, h * L->rowh, REG_ITEM, i, 0); if (!i) { row(L->rowh, "WHOLE GAME", T_TEXT, "", 0, bg, st); continue; }
      { u8 g = gcol[grade(sum.worst[i - 1])]; pairrow(h, STYLED ? T_TEXT : g, g, bg, st); } } } }
/* a play of the review, in one line, or in two if its name needs the room */
static void entry(const Play *p, u8 i, u8 table, u8 c, u8 draw, u8 *h) { u8 j = 0, k, two, bg = i == best ? T_SEL : T_PANEL, st = i == best ? T_BLUE : 255, cr = T_MUTED; s_start(); s_play(p); keepline(); s_start();
  if (table) { j = sim_best(); for (k = 0; k + 1 < sim.arms && !same_play(p, &arm[k]); k++) ; if (sim.cnt[k]) { u16 v = (u16)(((unsigned long)sim.win[k] << 2) / sim.cnt[k]); s_10(v); s_ch('\t'); s_eq((s16)(sim.eq[k] / (s32)sim.cnt[k]), 0); } if (k == j) cr = T_AMBER; } else { s_num(p->score, 0); s_ch('\t'); s_eq(p->eq, 0); }
  two = screen_wide ? lines() : srow(keep, 0, line, 0, 0, 0, 0, 0); *h = two * (screen_wide ? L->rowh : SMALLH); if (!draw) return; reg(L->panx, ry, L->panw, *h, REG_ITEM, i, 0); if (screen_wide) pairrow(two, c, cr, bg, st); else srow(keep, c, line, cr, bg, st, two, 1); }
/* the equities' column is as wide as the widest of them; while a simulation goes on it only grows, so that the figures do not jump, but is measured afresh whenever the samples have doubled: the first few are wild */
static s16 gapw, gape;          /* gaps() */
static u8 eqn(s16 e) { s_start(); s_eq(e, 0); return ln; }
static void eqwide(u8 table) { static u16 n; static u8 a, w; u8 k, m; if (!table || a != at || sim.n < n || sim.n / 2 >= n) { w = 4; a = at; n = table ? sim.n : 0; }
  if (table) { for (k = 0; k < sim.arms; k++) if (sim.cnt[k] && (m = eqn((s16)(sim.eq[k] / (s32)sim.cnt[k]))) > w) w = m; } else { const Best *b = best_of(at); w = eqn(G.t[at].p.eq); if (w < 4) w = 4; if (G.t[at].rank) for (k = 0; k < b->n; k++) if ((m = eqn(b->p[k].eq)) > w) w = m; } if (G.t[at].rank && grade(at)) { m = eqn(gape) + (gape > 0); if (m > w) w = m; } eqc = w; }
/* the list's order. best, the arms and what is kept go by a play's number, which never changes: only where it is shown does */
u8 ord[NBEST];
void order(void) { const Best *b = best_of(at); u16 key[NBEST], w; s32 eq[NBEST], e; u8 i, j, k; u8 table = sim.n && sim.arms && sim.turn == at && G.t[at].rank;
  for (i = 0; i < b->n; i++) { w = 0; e = 0; if (table) { for (k = 0; k + 1 < sim.arms && !same_play(&b->p[i], &arm[k]); k++) ; if (sim.cnt[k]) { w = (u16)(sim.win[k] * 40 / sim.cnt[k]) + 1; e = sim.eq[k] / (s32)sim.cnt[k]; } }
    for (j = i; j && (w > key[j - 1] || (w == key[j - 1] && w && e > eq[j - 1])); j--) { key[j] = key[j - 1]; eq[j] = eq[j - 1]; ord[j] = ord[j - 1]; } key[j] = w; eq[j] = e; ord[j] = i + 1; } }
/* how far the play made is from the first of the list, under the columns: what the figures above and below it differ by. Without a simulation, or with the endgame solved, what the review found.
   The grade's word goes by the review's own figure, which trusts a short simulation less. A gain is no fault, and not in the fault's color */
static void gaps(u8 table) { const Judge *j = &G.j[at]; const Best *b = best_of(at); u8 k, m = sim.judged; gapw = -j->w; gape = -j->p; if (!table || j->how == J_SOLVED || !b->n || m >= sim.arms || !sim.cnt[m]) return;
  for (k = 0; k + 1 < sim.arms && !same_play(&b->p[ord[0] - 1], &arm[k]); k++) ; if (!sim.cnt[k]) return; gapw = (s16)(sim.win[m] * 4 / sim.cnt[m]) - (s16)(sim.win[k] * 4 / sim.cnt[k]); gape = (s16)(sim.eq[m] / (s32)sim.cnt[m]) - (s16)(sim.eq[k] / (s32)sim.cnt[k]); }
static void s_gap(u8 table) { s_start(); if (gapw) s_ch(gapw < 0 ? '-' : '+'); s_10(gapw < 0 ? -gapw : gapw); if (!table) s_ch('%'); s_ch('\t'); if (gape > 0) s_ch('+'); s_eq(gape, 0); }
static void verdict(u8 g, u8 table) { u8 c = gcol[g], c1 = gapw < 0 ? c : T_TEXT; s_start(); if (g) { s_gap(table); eqcol = gape < 0 ? c : T_TEXT; } if (screen_wide) row(L->rowh, gname[g], c, line, c1, T_PANEL, 255); else srow(gname[g], c, line, c1, T_PANEL, 255, 1, 1); eqcol = 255; }
static void moves(void) { const Turn *t = &G.t[at]; Best *b = best_of(at); u8 i, h, from = 1, table = sim.n && sim.arms && sim.turn == at && G.t[at].rank, mine = whose(at) == ONE, who = vid.bpp == 1 ? T_TEXT : mine ? T_P1 : T_P2; if (G.t[at].rank) { order(); gaps(table); } eqwide(table); s_start(); s_str("TURN "); s_num(at + 1, 0); s_str(screen_wide ? " OF " : "/"); s_num(G.n, 0); row(L->rowh, line, T_AMBER, who_is(whose(at)), who, T_PANEL, 255);
  if (table) { s_start(); s_count(sim.n); s_str(sim.n == 1 ? " ITER, " : " ITERS, "); s_num(sim.plies, 0); s_str(sim.plies == 1 ? " PLY" : " PLIES"); line1(line, T_MUTED); }
#ifdef HEATMAP
  if (table) heatrow();
#endif
  simrule(); if (screen_wide) row(L->rowh, "PLAY", T_MUTED, table ? "WIN%\tEQ" : "PTS\tEQ", T_MUTED, T_PANEL, 255); else srow("PLAY", T_MUTED, table ? "WIN%\tEQ" : "PTS\tEQ", T_MUTED, T_PANEL, 255, 1, 1);
  entry(&t->p, 0, table, T_TEXT, 1, &h); if (!t->rank) return; verdict(grade(at), table); rule();
  /* as many as fit, the one picked among them */
  for (i = b->n; i > 1 && ord[i - 1] != best; i--) ; if (i > 1) { u16 room = left(); from = i; for (; i; i--) { entry(&b->p[ord[i - 1] - 1], ord[i - 1], table, 0, 0, &h); if (h > room) break; room -= h; from = i; } }
  for (i = from; i <= b->n; i++) { u8 o = ord[i - 1]; const Play *q = &b->p[o - 1]; entry(q, o, table, 0, 0, &h); if (h > left()) break; entry(q, o, table, same_play(q, &t->p) ? T_GOOD : T_TEXT, 1, &h); } }
#ifdef N64UI
/* w: whose row it is: 1 a remote's, 2 the pads', 4 a remote that points */
#define K_(w, a, b) {{a, b}, w}
static const struct { const char *t[2]; u8 w; } keys[] = {K_(4, "POINT, " S_A, "DRAG A TILE"), K_(4, S_A " ON A TILE", "HOLD IT, LAY IT"), K_(4, S_A " ON A SQUARE", "ARROW, TURN IT"), K_(7, "ARROWS", "MOVE THE ARROW"), K_(3, S_X, "TURN IT"), K_(3, S_A, "HOLD, LAY A TILE"), K_(7, S_B, "TAKE BACK"), K_(7, S_B " LONG", "TAKE ALL BACK"), K_(7, S_Y, "PLAY THE MOVE"), K_(7, S_Z, "UNSEEN TILES"), K_(2, S_CD ", " S_CU, "MIX, SORT RACK"), K_(2, S_CL, "LOOK BACK"), K_(2, S_L " LEFT", "SHIFT HELD TILE"), K_(7, S_START, "MENU"), K_(7, "HOME", "LEAVE"),
  K_(2, "", ""), K_(2, "HOLD " S_R, "THE SEVEN TILES:"), K_(2, "", S_CL S_CU S_CD S_CR S_B S_A S_X),
  K_(7, "", ""), K_(7, "IT THINKS", ""), K_(7, S_X, "MIX THE RACK"), K_(7, S_Z, "UNSEEN TILES"), K_(7, S_START, "PLAY NOW"),
  K_(7, "", ""), K_(7, "IN A REVIEW", ""), K_(7, S_L " " S_R, "TURN"), K_(7, "UP, DOWN", "PLAY"), K_(7, S_A, "SIMULATE, MORE"), K_(7, S_Y, "HEAT MAP"), K_(7, S_X, "SOLVE ENDGAME"), K_(7, S_B, "BACK"), K_(7, S_START, "OPTIONS"),
  K_(7, "", ""), K_(7, "WATCHING", ""), K_(7, S_Y, "PAUSE, GO ON"), K_(7, S_X, "NEXT PLAY"), K_(7, S_L, "TURN BEFORE"),
  K_(7, "", ""), K_(7, "USB KEYBOARD", ""), K_(7, "A-Z", "LAY A TILE"), K_(7, "SHIFT+A-Z", "LAY A BLANK"), K_(7, "TAB", "TURN THE ARROW"), K_(7, "ENTER, ESC", "PLAY, TAKE BACK"), K_(7, "F10", "MENU")};
#else
static const char *const keys[][2] = {{"ENTER", "PLAY"}, {"A-Z", "LAY A TILE"}, {"SHIFT+A-Z", "LAY A BLANK"}, {"?", "ASK ITS LETTER"}, {"SPACE", "SKIP A SQUARE"}, {"BACKSPACE", "TAKE BACK"}, {"ESC", "CLEAR ALL"}, {"ARROWS", "TYPING ARROW"}, {"TAB", "TURN IT"}, {"8D WORD", "TYPE A MOVE"}, {"ex ABC", "EXCHANGE"}, {"CTRL+J", "MIX THE RACK"}, {"CTRL+K", "SORT IT"}, {"CTRL+LEFT", "MOVE A TILE"}, {"CTRL+B", "TURN BEFORE"}, {"CTRL+F", "TURN AFTER"}, {"CTRL+HOME", "FIRST TURN"}, {"CTRL+END", "LAST TURN"}, {"CTRL+M", "SIMULATE"}, {"CTRL+E", "ENDGAME"},
#ifdef HEATMAP
  {"CTRL+H", "HEAT MAP"},
#endif
  {"CTRL+P", "PAUSE"}, {"CTRL+N", "NEW GAME"}, {"CTRL+S", "SAVE"}, {"CTRL+Q", "QUIT"}, {"SPACE", "PAUSE WATCHING"}, {"F1", "THIS LIST"}, {"F10", "MENU"}};
#endif
#define NKEYS (sizeof keys / sizeof keys[0])
u8 keypage;
#ifdef LAZY                     /* bit 7, the last page, is from the drawing before: with an odd n the page was another when it was drawn again */
#define PAGE_ (keypage & 127)
#else
#define PAGE_ keypage
#endif
#ifdef N64UI
static void keylist(void) { u8 n, i, k, m = REMOTE ? in_points ? 4 : 1 : 2; line1("KEYS", T_AMBER); rule(); n = (u8)(left() / L->rowh); for (i = k = 0; i < NKEYS && k < PAGE_ * n; i++) if (keys[i].w & m) k++; while (i < NKEYS && !(keys[i].w & m)) i++; if (i >= NKEYS) { keypage = 0; i = 0; } for (; i < NKEYS && n; i++) if (keys[i].w & m) { const char *a = keys[i].t[0]; row(L->rowh, *a == 0x10 && in_kind == H_GC ? "START" : a, T_TEXT, keys[i].t[1], T_MUTED, T_PANEL, 255); n--; } while (i < NKEYS && !(keys[i].w & m)) i++; if (i == NKEYS) keypage |= 128; else keypage &= 127; }
#else
static void keylist(void) { u8 n, i; line1("KEYS", T_AMBER); rule(); n = (u8)(left() / L->rowh); i = PAGE_ * n; if (i >= NKEYS) { keypage = 0; i = 0; } for (; i < NKEYS && n; i++, n--) row(L->rowh, keys[i][0], T_TEXT, keys[i][1], T_MUTED, T_PANEL, 255); if (i == NKEYS) keypage |= 128; else keypage &= 127; }
#endif
#ifdef N64UI
u8 letterpick; static void alphabet(void) { u8 r, c, h = vid.mode ? 26 : 28, w = L->panw / 6; line1("BLANK IS", T_AMBER); rule(); for (r = 0; r < 5; r++) { hsum = 900 + r + (letterpick / 6 == r ? 50 + letterpick : 0); if (fresh(h, T_PANEL, 255)) for (c = 0; c < 6 && r * 6 + c < 26; c++) { if (r * 6 + c == letterpick) { g_fill(L->panx + c * w, ry, w, h, T_SEL); g_fill(L->panx + c * w, ry, w, 2, T_BLUE); g_fill(L->panx + c * w, ry + h - 2, w, 2, T_BLUE); } g_char(L->panx + c * w + (w - L->adv) / 2, ry + off(h), L->text, 'A' + r * 6 + c, r * 6 + c == letterpick ? T_TEXT : T_MUTED); } for (c = 0; c < 6 && r * 6 + c < 26; c++) reg(L->panx + c * w, ry, w, h, REG_ITEM, r * 6 + c, 0); ry += h; } }
#else
static void alphabet(void) { u8 r, c, h = L->rowh + L->rowh / 2, w = L->panw / 6; line1("BLANK IS", T_AMBER); rule(); for (r = 0; r < 5; r++) { hsum = 900 + r; if (fresh(h, T_PANEL, 255)) for (c = 0; c < 6 && r * 6 + c < 26; c++) g_char(L->panx + c * w + (w - L->adv) / 2, ry + off(h), L->text, 'A' + r * 6 + c, T_TEXT); for (c = 0; c < 6 && r * 6 + c < 26; c++) reg(L->panx + c * w, ry, w, h, REG_KEY, 'a' + r * 6 + c, 0); ry += h; } }
#endif
/* ---- under the panel: the move box, the message, what the keys do ---- */
extern u8 myturn, choosing;
typedef struct { const char *t; u8 key, mods, key2, mods2; } Hint;       /* key2: of a second sign */
#ifdef N64UI
static char hb[4][16]; static void hint_(Hint *h, u8 i, const char *k, const char *t) { u8 n = 0; h[i].key = in_mean(k[0], &h[i].mods); if ((u8)(k[1] - S_FIRST) <= S_LAST - S_FIRST) h[i].key2 = in_mean(k[1], &h[i].mods2); if (*k == 0x10 && in_kind == H_GC) k = "START"; while (*k) hb[i][n++] = *k++; if ((u8)(hb[i][n - 1] - 0x10) > S_LAST - 0x10) hb[i][n++] = ' '; while (*t && n < 15) hb[i][n++] = *t++; hb[i][n] = 0; h[i].t = hb[i]; }
static void hints(Hint *h) { static const Hint none = {0, 0, 0, 0, 0}; u8 i; for (i = 0; i < 4; i++) h[i] = none;
#define P(i, k, t) hint_(h, i, k, t);
  if (thinking && side == P_UNSEEN) P(0, S_B, "BACK")
  else if (side == P_LETTERS) { P(0, S_A, "PICK") P(1, S_B, "CANCEL") }
  else if (side == P_TITLE || side == P_MENU) { P(0, S_A, "OK") if (side == P_MENU || mtitle[2] != 'G') P(1, S_B, "BACK") }
  else if (side == P_KEYS) { P(0, S_B, "BACK") if (!(keypage & 128) || keypage > 128) P(1, S_A, "MORE") }
  else if (side == P_UNSEEN || side == P_PAUSE) P(0, S_A, side == P_PAUSE ? "GO ON" : "BACK")
  else if (side == P_MOVES) { P(0, S_A, simming ? "STOP" : G.t[at].rank && sim.turn == at && sim.arms && sim.n ? "MORE" : G.t[at].rank ? "SIM" : "RATE") if (G.t[at].bag) P(1, S_Y, "HEAT MAP") else P(1, S_X, "SOLVE") P(2, S_L S_R, "TURN") P(3, S_B, "BACK") }
  else if (side == P_SUM) { if (phase == 0) { P(0, S_A, "RATE") P(1, S_START, "MENU") } else if (phase == 1) P(0, S_B, "STOP") else { P(0, S_A, "SEE") P(1, S_START, "MENU") if (passed) P(2, S_Y, "MORE SIMS") if (watching) P(3, S_Z, you ? "MAGPIE 1" : "MAGPIE 2") } }
  else if (thinking) { if (watching) P(0, S_Y, hold ? "GO ON" : "PAUSE") else { if (REMOTE) P(0, S_X, "MIX") else P(0, S_CD, "MIX") P(1, S_Z, "UNSEEN") } P(3, S_START, "MENU") }
  else if (choosing) { P(0, S_A, "MARK") P(1, S_Y, "DONE") P(2, S_B, "CANCEL") if (!REMOTE) P(3, S_R, "TILES") }
  else if (viewn != 255) { P(0, S_L, "BEFORE") P(1, S_R, "AFTER") P(2, S_B, "BACK") }
  else if (watching) { P(0, S_Y, PACE == 2 ? "STEP" : hold ? "GO ON" : "PAUSE") if (PACE != 2) P(1, S_X, "STEP") if (G.n) P(2, S_L, "BEFORE") P(3, S_START, "MENU") }
  else if (myturn && held != 255) { P(0, S_A, "LAY IT") P(1, S_B, "LET GO") if (np) P(2, S_Y, "PLAY") else if (!REMOTE) P(2, S_L, "+ SHIFT") P(3, S_START, "MENU") }
  else if (myturn) { if (np) { P(0, S_Y, "PLAY") P(1, S_B, "TAKE BACK") } else { P(0, S_A, in_points ? "DRAG" : "PICK ONE") if (in_points) h[0].key = 0; P(1, S_X, "TURN IT") } if (REMOTE) P(2, S_Z, "UNSEEN") else P(2, S_R, "TILES") P(3, S_START, "MENU") } }
#else
static void hints(Hint *h) { static const Hint none = {0, 0, 0}; u8 i; for (i = 0; i < 4; i++) h[i] = none;
#define H(i, s, k, m) { h[i].t = s; h[i].key = k; h[i].mods = m; }
  if (side == P_LETTERS) { H(0, "A-Z PICK", 0, 0) H(1, "ESC CANCEL", KEY_ESC, 0) }
  else if (side == P_TITLE || side == P_MENU) { H(0, "ENTER OK", KEY_ENTER, 0) if (side == P_MENU || mtitle[2] != 'G') H(1, "ESC BACK", KEY_ESC, 0) if (side == P_TITLE && mtitle[2] == 'G') H(1, "F1 KEYS", KEY_F1, 0) }
  else if (side == P_KEYS) { H(0, "ESC BACK", KEY_ESC, 0) if (!(keypage & 128) || keypage > 128) H(1, "ENTER MORE", KEY_ENTER, 0) }
  else if (side == P_UNSEEN || side == P_PAUSE) H(0, side == P_PAUSE ? "ENTER GO ON" : "ESC BACK", side == P_PAUSE ? KEY_ENTER : KEY_ESC, 0)
  else if (side == P_MOVES) { H(0, simming ? "CTRL+M STOP" : G.t[at].rank && sim.turn == at && sim.arms && sim.n ? "CTRL+M MORE" : G.t[at].rank ? "CTRL+M SIM" : "ENTER RATE", G.t[at].rank || simming ? 'm' : KEY_ENTER, G.t[at].rank || simming ? MOD_CTRL : 0) H(1, "ESC BACK", KEY_ESC, 0) if (at) H(2, "LEFT PREV", KEY_LEFT, 0) if (at + 1 < G.n) H(3, "RIGHT NEXT", KEY_RIGHT, 0) }
  else if (side == P_SUM) { if (phase == 0) { H(0, "ENTER RATE", KEY_ENTER, 0) H(1, "CTRL+N NEW", 'n', MOD_CTRL) } else if (phase == 1) H(0, "ESC STOP", KEY_ESC, 0) else { H(0, "ENTER SEE", KEY_ENTER, 0) H(1, "CTRL+N NEW", 'n', MOD_CTRL) H(watching ? 2 : 3, "F10 MENU", KEY_F10, 0) if (passed) H(watching ? 1 : 2, "CTRL+M MORE", 'm', MOD_CTRL) if (watching) H(3, you ? "TAB MAGPIE 1" : "TAB MAGPIE 2", KEY_TAB, 0) /* the longest: at the right there is more room */ else if (!passed) H(2, "F1 KEYS", KEY_F1, 0) } }
  else if (choosing) { H(0, "ENTER DONE", KEY_ENTER, 0) H(1, "ESC CANCEL", KEY_ESC, 0) }
  else if (viewn != 255) { H(0, "CTRL+B PREV", 'b', MOD_CTRL) H(1, "CTRL+F NEXT", 'f', MOD_CTRL) H(2, "ESC BACK", KEY_ESC, 0) }
  else if (watching) { H(0, PACE == 2 ? "SPACE STEP" : hold ? "SPACE GO ON" : "SPACE PAUSE", ' ', 0) if (PACE != 2) H(1, "ENTER STEP", KEY_ENTER, 0) if (G.n) H(2, "CTRL+B PREV", 'b', MOD_CTRL) H(3, "F10 MENU", KEY_F10, 0) }
  else if (myturn) { if (np || bn) { H(0, "ENTER PLAY", KEY_ENTER, 0) H(1, "ESC CLEAR", KEY_ESC, 0) if (tarrow) H(2, "SPACE SKIP", ' ', 0) else H(2, "F1 KEYS", KEY_F1, 0) } else if (tarrow) { H(0, "TAB TURN", KEY_TAB, 0) H(1, "ESC CLEAR", KEY_ESC, 0) H(2, "SPACE SKIP", ' ', 0) } else { H(0, "TAB ARROW", KEY_TAB, 0) H(2, "F1 KEYS", KEY_F1, 0) } H(3, "F10 MENU", KEY_F10, 0) } }
#endif
static void hintrow(const Hint *a) { u8 k; u16 w = L->panw / 2; hsum = 41; for (k = 0; k < 2; k++) if (a[k].t) hs(a[k].t); else h8(7); if (fresh(L->rowh, T_BG, 255)) for (k = 0; k < 2; k++) if (a[k].t) fit(L->panx + (k ? w + 1 : L->pad), ry + off(L->rowh), a[k].t, w - (k ? 1 : L->pad) - (!k && !screen_wide && a[1].t ? 5 : 2), a[k].t[0] < 32 ? T_MUTED : T_AMBER, T_MUTED, 0, 1, 0); for (k = 0; k < 2; k++) if (a[k].t && a[k].key) { u16 b = a[k].key2 ? S_WIDE + (k ? 0 : L->pad) : 0; if (b) reg(L->panx + k * w, ry, b, L->rowh, REG_KEY, a[k].key, a[k].mods); reg(L->panx + k * w + b, ry, w - b, L->rowh, REG_KEY, b ? a[k].key2 : a[k].key, b ? a[k].mods2 : a[k].mods); } ry += L->rowh; }
static const u8 mcol[4] = {T_TEXT, T_GOOD, T_BAD, T_MUTED}; static u8 msgnr; static u16 msgy;
static void msgrow(void) { row(L->rowh, msg ? msg : "", mcol[msgc & 3], "", 0, T_BG, 255); }
/* while the words are read: how much of them is there, as a bar in the line above the message, which is empty then */
u16 read_at, read_of; static void barrow(void) { static u16 drawn; u8 h = L->rowh / 2; u16 n = (u16)((u32)TW * read_at / read_of), y = ry + (L->rowh - h + 1) / 2; if (n > TW) n = TW; hsum = 88; if (fresh(L->rowh, T_BG, 255)) { g_fill(TX, y, TW, h, T_LINE); drawn = 0; } if (n > drawn) { g_fill(TX + drawn, y, n - drawn, h, T_BLUE); drawn = n; } ry += L->rowh; }
#ifdef N64UI                    /* what MAGPIE thinks its best play is worth: percent of the games, or points at the end */
#include "brain.h"
static void s_pc(void) { s16 v = thought.value; s_start(); if (thought.what == T_END) { if (v >= 0) s_ch('+'); s_num(v, 0); } else if (thought.what == T_SIM || thought.what == T_PEG) { s_num(v / 10, 0); s_ch('.'); s_ch('0' + v % 10); s_ch('%'); } }
#endif
static void below(void) { static Hint h[4]; u8 i, c = T_TEXT; char q[8]; u8 extra = (u8)(BOTTOM - ry - BELOW * L->rowh); if (extra > L->rowh) extra = L->rowh; if (extra) row(extra, "", 0, "", 0, T_BG, 255); q[0] = 0; s_start();
  if (myturn && viewn == 255 && (side == P_HIST || side == P_LETTERS)) { if (np && pvr != E_LINE && pvr != E_GAP && pvr != E_TOUCH) { s_num(pv.score, 0); for (i = 0; i <= ln && i < 7; i++) q[i] = line[i]; s_start(); if (!bn) s_play(&pv); } if (bn) { for (i = 0; i < bn; i++) s_ch(box[i]); if (!tarrow) s_ch(CARET); } else if (!np) { if (!choosing) 
#ifdef N64UI
    s_str(side == P_LETTERS ? "" : held != 255 ? in_points ? "CLICK ITS SQUARE" : "LEFT, RIGHT: WHICH TILE" : REMOTE ? "" : "HOLD " S_R " FOR TILES");
#else
    s_str(tarrow ? "TYPE LETTERS" : "TYPE A MOVE");
#endif
    c = T_MUTED; } }
#ifdef N64UI
  if (thinking && opt.think && !read_of) { u8 k; char b[26]; if (thought.best.score || thought.best.n) { s_pc(); for (k = 0; k < 7 && line[k]; k++) q[k] = line[k]; q[k] = 0; s_start(); s_play(&thought.best); } c = T_MUTED; (void)b; }
#endif
#ifdef HEATMAP                  /* the move box is not wanted in a review: there is room for one more */
#ifndef N64UI
  if (side == P_MOVES && G.t[at].rank) { static const Hint g[2] = {{"CTRL+H HEAT", 'h', MOD_CTRL}, {0, 0, 0}}; hintrow(g); } else
#endif
#endif
  if (read_of) barrow(); else row(L->rowh, line, c, q, T_AMBER, T_BG, 255); msgnr = nr; msgy = ry; msgrow(); 
  hints(h); hintrow(h); hintrow(h + 2); }
void panel(void) { u16 end; nr = 0; ry = 0; nregs = 0; screen_wide = L->cols > 20; if (side != P_TITLE && side != P_KEYS) scores(); else gap(L->rowh / 4);
#ifdef LAZY                     /* the history is made again only when it has changed */
  { static u16 y0, y1, key; static u8 n1, r1; extern u8 hist_ok; u16 k = (u16)G.n << 9 ^ (u16)viewn << 1 ^ G.over ^ (u16)G.nbag << 5; if (side != P_HIST) hist_ok = 0; else if (hist_ok && y0 == ry && key == k) { nr = n1; ry = y1; nregs = r1; } else { y0 = ry; key = k; history(); n1 = nr; y1 = ry; r1 = nregs; hist_ok = 1; } }
  if (side == P_HIST) ; else
#else
  if (side == P_HIST) history(); else
#endif
  if (side == P_MENU) menu(); else if (side == P_UNSEEN) tracking(); else if (side == P_SUM) summary(); else if (side == P_MOVES) moves(); else if (side == P_KEYS) keylist(); else if (side == P_LETTERS) alphabet(); else if (side == P_PAUSE) { line1("PAUSED", T_AMBER); rule(); line1("THE CLOCKS STAND STILL", T_MUTED); }
  else { menu(); if (notice && notice[0]) { rule(); line1(notice, T_ORANGE); } }
  /* what is left of the panel. Rows that are no longer there must not be taken for drawn if they come back */
  end = ph(); if (ry > end) cut++; if (tail == 0xFFFF || ry < tail) { if (ry < end) g_fill(L->panx, ry, L->panw, end - ry, T_PANEL); } for (; nr < 36; nr++) rc[nr].h = 0; tail = ry; ry = end; nr = 36; below(); }
/* the two lines of the scores alone, when only a clock has moved on; and the message alone. To be called after a panel() */
void clock_show(void) { u8 k = nr; u16 y = ry; if (side == P_TITLE || side == P_KEYS) return; nr = 0; ry = 0; scores(); nr = k; ry = y; }
void panel_msg(void) { u8 k = nr; u16 y = ry; if (!msgnr) return; nr = msgnr; ry = msgy; if (read_of) { nr--; ry -= L->rowh; barrow(); } msgrow(); nr = k; ry = y; }
