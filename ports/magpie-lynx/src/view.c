/* The picture, 160 by 102: the board whole in squares of 6 or a part of it in squares of 12, and beside it a column of 60. The processor draws; two pixels a byte */
#include "ui.h"
#define FONT7
#include "font.h"
#define PX 100
#define PW 60
u8 cuts; const char *hint[4]; u8 busy;
/* ---- colours: green, blue and red, four bits each ---- */
#ifdef HOST
#define POKE(a, v) (ram_[a] = (v))
#else
#define POKE(a, v) (*(volatile u8 *)(a) = (v))
#endif
void v_theme(void) { static const u16 dark[16] = {0x111, 0x343, 0x8D5, 0x5C1, 0x66D, 0x22C, 0xDAE, 0xE4F, 0xB4F, 0x112, 0x24D, 0xFFF, 0x9A9, 0xD66, 0x343, 0xCD9}, light[16] = {0xEEE, 0xCCC, 0xBF9, 0x7E4, 0xABF, 0x66E, 0xDAE, 0xE4F, 0xB4F, 0x112, 0x12C, 0x111, 0x777, 0x632, 0xCDC, 0xCE8}; u8 i; const u16 *p = opt.light ? light : dark; for (i = 0; i < 16; i++) { POKE(0xFDA0 + i, p[i] >> 8); POKE(0xFDB0 + i, (u8)p[i]); } bupper = !opt.lower; }
/* ---- rectangles and letters ---- */
static u8 *spot(u8 x, u8 y) { return &ABS(u8, SCREEN + (u16)y * 80 + (x >> 1)); }
static void fill(u8 x, u8 y, u8 w, u8 h, u8 c) { u8 *p = spot(x, y), n, i, a = x & 1, b, cc = c << 4 | c; n = w - a; b = n & 1; n >>= 1; for (; h; h--, p += 80) { u8 *q = p; if (a) { *q = (*q & 0xF0) | c; q++; } for (i = 0; i < n; i++) q[i] = cc; if (b) q[n] = (q[n] & 0x0F) | c << 4; } }
static void frame(u8 x, u8 y, u8 w, u8 h, u8 c) { fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c); fill(x, y, 1, h, c); fill(x + w - 1, y, 1, h, c); }
static void bits(u8 x, u8 y, const u8 *g, u8 rows, u8 c) { u8 *p = spot(x, y), c4 = c << 4; for (; rows; rows--, p += 80) { u8 b = *g++, *q = p; if (x & 1) { if (b & 128) *q = (*q & 0xF0) | c; q++; b <<= 1; } for (; b; b <<= 2, q++) { u8 v = *q; if (b & 128) v = (v & 15) | c4; if (b & 64) v = (v & 0xF0) | c; *q = v; } } }
/* a character of the 5 high letters; the high bit: a letter that was on the board already; small letters are blanks where w is set. Returns how far it goes */
static u8 wmode; static const u8 *look5(u8 c, u8 *col) { if (c & 128) { c &= 127; if (opt.styled && wmode) *col = C_DIM; } if (wmode && c >= 'a') { *col = C_BLANK; if (bupper) c -= 32; } return font5[c - 32]; }
static u8 ch(u8 x, u8 y, u8 c, u8 col) { const u8 *g = look5(c, &col); if (x + g[6] > 160) cuts++; bits(x, y, g, 6, col); return g[6] + 1; }
static u8 str(u8 x, u8 y, const char *s, u8 c) { while (*s) x += ch(x, y, *s++, c); return x; }
static u8 wide(const char *s) { u8 n = 0, k; while (*s) n += look5(*s++, &k)[6] + 1; return n - 1; }
static void right(u8 x, u8 y, const char *s, u8 c) { str(x - wide(s) + 1, y, s, c); }
/* ---- text put together ---- */
char line[32]; u8 ln; char word[36], coor[5];
void s_start(void) { ln = 0; line[0] = 0; }
void s_ch(char c) { if (ln < 31) line[ln++] = c; else cuts++; line[ln] = 0; }
void s_str(const char *s) { while (*s) s_ch(*s++); }
void s_num(s16 v) { static char d[6]; u8 k = 0; u16 a; if (v < 0) { s_ch('-'); v = -v; } a = v; do { d[k++] = '0' + a % 10; a /= 10; } while (a); while (k) s_ch(d[--k]); }
void s_tenth(s16 v, u8 sign) { if (v < 0) { s_ch('-'); v = -v; } else if (sign) s_ch('+'); s_num(v / 10); if (v < 1000) { s_ch('.'); s_ch('0' + v % 10); } }
void s_word(const Play *p) { u8 i, q, t, in = 0, n = 0, th; if (p->dir == PASS) { static const char ps[] = "PASS"; for (; n < 5; n++) word[n] = ps[n]; return; }
  if (p->dir == EXCHANGE) { for (i = 0; i < p->n; i++) word[n++] = p->t[i] ? '@' + p->t[i] : '?'; word[n] = 0; return; }
  for (i = 0, q = p->sq; i < p->len; i++, q += p->dir ? 16 : 1) { t = p->t[i]; th = 0; if (!t) { if (!in && !opt.styled) word[n++] = '(' | 128; in = 1; t = let[q]; th = 128; } else { if (in && !opt.styled) word[n++] = ')' | 128; in = 0; } word[n++] = ((t & BLANK ? '`' : '@') + (t & 31)) | th; } if (in && !opt.styled) word[n++] = ')' | 128; word[n] = 0; }
void s_coord(const Play *p) { u8 k = 0, r = (p->sq >> 4) + 1, c = 'A' + (p->sq & 15); if (p->dir > DOWN) { if (p->dir == EXCHANGE) { coor[0] = 'e'; coor[1] = 'x'; coor[2] = 'c'; coor[3] = 'h'; k = 4; } coor[k] = 0; return; } if (p->dir) coor[k++] = c; if (r > 9) { coor[k++] = '1'; r -= 10; } coor[k++] = '0' + r; if (!p->dir) coor[k++] = c; coor[k] = 0; }
/* a play from x to the right edge xr, its number (or 0) at the right: on the word's line if there is room, else on the next; a word too long goes on there too. Returns the lines */
#define CW 16
static u8 play_at(u8 x, u8 y, u8 xr, const Play *p, const char *num, u8 col, u8 draw) { u8 n = 1, w, xx; const char *s; s_word(p); s_coord(p); if (draw) str(x, y, coor, p->dir == EXCHANGE ? col : C_DIM == col ? col : C_DIM); xx = x + (p->dir == PASS ? 0 : p->dir == EXCHANGE ? 19 : CW); x = x + CW; wmode = p->dir < 2; for (s = word; *s; ) { u8 k = 0; const u8 *g = look5(*s, &k); w = g[6]; if ((u8)(s[1] & 127) == ')') w += 3; if (xx + w - 1 > xr) { n++; y += 7; xx = x; }
    if (draw) ch(xx, y, *s, col); xx += g[6] + 1; s++; } wmode = 0; if (num) { w = wide(num); if (xx + 2 + w > xr + 1) { n++; y += 7; } if (draw) right(xr, y, num, col); } return n; }
/* ---- the board ---- */
static u8 tile_at(u8 i, u8 *c) { u8 k, s, t = let[i]; *c = C_TILE; for (k = 0; k < np; k++) if (psq[k] == i) { *c = C_PEND; return ptile[k]; }
  if (hl && hl->dir < 2) { s = hl->sq; for (k = 0; k < hl->len; k++, s += hl->dir ? 16 : 1) if (s == i && hl->t[k]) { *c = C_LAST; return hl->t[k]; } } return t; }
static const u8 arrow[2][7] = {{0x20, 0x10, 0xF8, 0x10, 0x20}, {0x20, 0x20, 0xA8, 0x70, 0x20}};
static u8 pts(u8 t) { return t & BLANK ? 0 : points[t & 31]; }
/* a tile's number, its last pixel at x: a 10 is narrow, and never like D0 */
static void value(u8 x, u8 y, u8 v, u8 c) { if (v == 10) { fill(x - 4, y, 1, 5, c); v = 0; } bits(x - 2, y, font5['0' + v - 32], 5, c); }
static void big(u8 x, u8 y, u8 t, u8 c) { const u8 *g = font7[(t & 31) - 1 + (t & BLANK && opt.lower ? 26 : 0)]; bits(x + (g[8] < 4 ? 1 : 0), y, g, 8, c); }
static void zsq(u8 i) { u8 c, t, x = i & 15, y = i >> 4, b; if (x < zx || x > zx + 7 || y < zy || y > zy + 7) return; x = (x - zx) * 12; y = (y - zy) * 12; t = tile_at(i, &c);
  if (t) { fill(x, y, 12, 12, c); big(x + 1, y + 1, t, t & BLANK ? C_BLANK : C_INK); if (!opt.nopoints) value(x + 10, y + 6, pts(t), t & BLANK ? C_BLANK : C_INK); if (t & BLANK && !opt.lower) frame(x, y, 12, 12, C_BLANK); }
  else { b = bon[i]; fill(x, y, 12, 12, C_BG); fill(x, y, 11, 11, C_SQ + b); if (b && !opt.nolabels) { static const char l[4][3] = {"DL", "TL", "DW", "TW"}; str(x + 1, y + 3, l[b - 1], b & 1 ? C_INK : opt.light ? C_BG : C_TEXT); } }
  if (focus && i == cur) { if (t) frame(x, y, 12, 12, C_TEXT); else { fill(x, y, 11, 11, C_TEXT); fill(x + 1, y + 1, 9, 9, C_SQ + bon[i]); bits(x + 3, y + 3, arrow[down], 5, C_TEXT); } } }
static void ssq(u8 i) { u8 c, t = tile_at(i, &c), x = BX + (i & 15) * 6, y = BY + (i >> 4) * 6; if (t) vsq(i, t, c); else { fill(x, y, 6, 6, C_BG); fill(x, y, 5, 5, C_SQ + bon[i]); } if (focus && i == cur) { if (t) frame(x, y, 6, 6, C_TEXT); else bits(x, y, arrow[down], 5, C_TEXT); } }
void v_sq(u8 i) { if (zoom) zsq(i); else ssq(i); }
static void labels(void) { u8 i, n; for (i = 0; i < 15; i++) { u8 y = BY + i * 6; ch(BX + i * 6 + 1, 0, 'A' + i, C_DIM); n = i + 1; if (n > 9) { ch(0, y, '1', C_DIM); n -= 10; } ch(4, y, '0' + n, C_DIM); } }
static void where(void) { u8 r = cur >> 4, c = cur & 15; c = c < 4 ? 0 : c > 10 ? 7 : c - 3; r = r < 4 ? 0 : r > 10 ? 7 : r - 3; zx = c; zy = r; }
void v_board(void) { u8 i, r, c; fill(0, 0, PX - 1, 97, C_BG); if (zoom) { where(); for (r = 0; r < 8; r++) for (c = 0; c < 8; c++) zsq((r + zy) << 4 | (c + zx)); return; } labels(); for (i = 0; i < 240; i++) if ((i & 15) < 15) ssq(i); }
/* the cursor has gone from square was */
void v_cursor(u8 was) { u8 r = cur >> 4, c = cur & 15; if (zoom && (r < zy || r > zy + 7 || c < zx || c > zx + 7 || (r == zy && zy) || (r == zy + 7 && zy < 7) || (c == zx && zx) || (c == zx + 7 && zx < 7))) { v_board(); v_side(); return; } v_sq(was); v_sq(cur); }
/* ---- the column ---- */
u8 who(u8 n) { return G.turn ^ ((G.n - n) & 1); }
u8 whose(u8 n) { return who(n); }
static const char *name(u8 p, u8 full) { return G.watched ? (p ? "MAG 2" : "MAG 1") : p ? (full ? "MAGPIE" : "MAG") : "YOU"; }
static void clock_one(u8 p) { s16 l = G.left[p]; u8 y = p * 8 + 1, d[4], i, neg = 0, bg = p == G.turn && !G.over ? C_LIT : C_BG, fg = p == G.turn && !G.over ? C_TEXT : C_DIM; u8 *a = spot(122, y); if (!G.timed) return; if (l < 0) { l = -l; neg = 1; } d[0] = l / 600; l -= d[0] * 600; d[1] = (u8)(l / 60); l -= d[1] * 60; d[2] = (u8)l / 10; d[3] = (u8)l % 10; fill(118, y, 24, 5, bg); if (neg) ch(118, y, '-', C_BLANK);
#ifndef HOST
  { u8 on = ABS(volatile u8, ZP_CKON); ABS(volatile u8, ZP_CKON) = 0; for (i = 0; i < 4; i++) ABS(volatile u8, ZP_CKD + i) = d[i]; *(u8 **)ZP_CKAT = a; for (i = 0; i < 4; i++) ABS(volatile u8, ZP_CKC + i) = (i & 2 ? fg : bg) << 4 | (i & 1 ? fg : bg); clock_draw(); ABS(volatile u8, ZP_CKON) = on; }
#endif
  ch(130, y, ':', fg); }
void v_clocks(void) { clock_one(1 - G.turn); clock_one(G.turn); }
static void scores(void) { u8 p; for (p = 0; p < 2; p++) { u8 on = p == G.turn && !G.over, y = p * 8; fill(PX, y, PW, 7, on ? C_LIT : C_BG); fill(PX, y + 7, PW, 1, C_BG); str(PX + 1, y + 1, name(p, !G.timed), on || G.over ? C_TEXT : C_DIM); s_start(); s_num(G.score[p]); right(158, y + 1, line, C_TEXT); } v_clocks(); }
static u8 uns[27]; static u8 count_unseen(void) { u8 i, n = 0, t; const u8 *r = G.rack[G.watched ? G.turn : 0]; for (i = 0; i < 27; i++) uns[i] = dist[i] - r[i]; for (i = 0; i < 240; i++) if ((t = let[i]) != 0) uns[t & BLANK ? 0 : t]--; for (i = 0; i < 27; i++) n += uns[i]; return n; }
/* the letters of uns, in lines from x, y */
static void letters(u8 x, u8 y, u8 c) { u8 i, k, xx = x; for (i = 1; i < 28; i++) { u8 t = i == 27 ? 0 : i; char s = t ? '@' + t : '?'; for (k = uns[t]; k; k--) { u8 w = font5[s - 32][6]; if (xx + w > 160) { xx = x; y += 7; } xx += ch(xx, y, s, c); } } }
static void bagline(void) { u8 n = count_unseen(); fill(PX, 16, PW, 8, C_BG); if (n <= 9) { letters(str(PX + 1, 17, G.nbag ? "" : "", C_DIM), 17, C_DIM); s_start(); return; } s_start(); s_num(G.nbag); s_str(" IN BAG"); str(PX + 1, 17, line, C_DIM); }
void unpack_t(u8 i, Play *p) { unpack(&tl[i].sq, p); }
/* the last plays, as many as there is room for: 5 lines */
static Play hp; void v_history(void) { u8 i, k, n = 0, y = 25; fill(PX, 24, PW, 35, C_BG); for (i = G.n; i; i--) { unpack_t(i - 1, &hp); s_start(); s_num(hp.score); k = play_at(PX + 3, 0, 158, &hp, line, 0, 0); if (n + k > 5) break; n += k; }
  for (; i < G.n; i++) { unpack_t(i, &hp); s_start(); s_num(hp.score); k = play_at(PX + 3, y, 158, &hp, line, i + 1 == G.n ? C_TEXT : C_DIM, 1); fill(PX, y, 1, k * 7 - 1, who(i) ? C_TL : C_TW); y += k * 7; } }
/* the board small, when the big squares show only a part */
static void map(void) { u8 i, c, t; fill(PX, 24, PW, 35, C_BG); fill(PX, 16, PW, 43, C_BG); for (i = 0; i < 240; i++) if ((i & 15) < 15) { t = tile_at(i, &c); fill(107 + (i & 15) * 3, 15 + (i >> 4) * 3, t ? 3 : 2, t ? 3 : 2, t ? c : C_SQ + bon[i]); } frame(106 + zx * 3, 14 + zy * 3, 25, 25, C_TEXT); }
/* ---- the message: two lines of 6 from 60 on ---- */
void v_msg(const char *s, u8 c) { u8 x = PX + 1, y = 61, w; const char *e; if (page != PG_GAME) return; fill(PX, 60, PW, 14, C_BG); while (*s) { w = 0; for (e = s; *e && *e != ' '; e++) w += font5[*e - 32][6] + 1; if (x + w > 161 && x > PX + 1) { x = PX + 1; y += 7; } while (s != e) x += ch(x, y, *s++, c); if (*s) { s++; x += 3; } } }
void v_play_msg(const Play *p) { fill(PX, 60, PW, 14, C_BG); s_start(); s_num(p->score); play_at(PX + 1, 61, 158, p, line, C_GOOD, 1); }
/* ---- the rack: tiles 7 wide and 15 high, the one that is chosen stands higher ---- */
#define RY 76
void v_rack(void) { u8 i, x, y, t, c; if (page != PG_GAME) return; fill(PX, RY - 2, PW, 19, C_BG); for (i = 0, x = PX + 3; i < 7; i++, x += 8) { t = slot[i]; if (t == 255) continue; y = RY; if (used[i] && focus != F_SWAP) { fill(x, RY + 14, 7, 1, C_DIM); if (focus != F_RACK || sel != i) continue; } if ((focus == F_RACK || focus == F_SWAP) && sel == i) fill(x, RY + 16, 7, 1, C_TEXT); if (used[i] && focus != F_SWAP) continue; if (focus == F_RACK && sel == i) y -= 2; if (focus == F_SWAP && used[i]) y -= 2;
    c = focus == F_SWAP && used[i] ? C_PEND : C_TILE; fill(x, y, 7, 15, c); if (t) { big(x + 1, y + 1, t, C_INK); if (!opt.nopoints) value(x + (points[t] == 10 ? 5 : 4), y + 9, points[t], C_INK); } else { bits(x + 2, y + 2, font5['?' - 32], 5, C_BLANK); if (!opt.nopoints) value(x + 4, y + 9, 0, C_BLANK); } } }
/* ---- what the buttons do: A and B in plates at the lower right, the others under the board ---- */
static u8 plate(u8 x, u8 y, char c, const char *s) { const u8 *g = font5[c - 32]; fill(x, y, g[6] + 2, 7, C_DIM); bits(x + 1, y + 1, g, 5, C_BG); return str(x + g[6] + 4, y + 1, s, C_DIM) + 3; }
static void pause_mark(u8 x, u8 y) { fill(x, y, 1, 5, C_GOOD); fill(x + 2, y, 1, 5, C_GOOD); }
void v_hint(void) { u8 x = PX + 1; fill(PX, 94, PW, 8, C_BG); if (hint[0]) x = plate(x, 95, 'A', hint[0]); if (hint[1]) x = plate(x, 95, 'B', hint[1]); if (x > 163) cuts++; if (table || page == PG_SUM) return; fill(0, 96, PX, 6, C_BG); x = 0; if (hint[2]) { ch(0, 97, '1', C_GOOD); x = str(5, 97, hint[2], C_DIM) + 4; } if (hint[3]) { ch(x, 97, '2', C_GOOD); x = str(x + 5, 97, hint[3], C_DIM) + 4; } if (!busy) { pause_mark(x, 97); x = str(x + 5, 97, "MENU", C_DIM); } if (x > PX) cuts++; }
/* ---- the review ---- */
static const char *const gname[5] = {"BEST", "GOOD", "INACCURACY", "MISTAKE", "BLUNDER"}; static const u8 gcol[5] = {C_GOOD, C_TEXT, C_TILE, C_PEND, C_TW};
s16 tenths(s16 v) { return v < 0 ? -(s16)(((s32)-v * 10 + 4) >> 3) : (s16)(((s32)v * 10 + 4) >> 3); }
s16 eq10(u8 a) { return tenths(sim.cnt[a] ? (s16)(sim.eq[a] / (s32)sim.cnt[a]) : arm[a].eq); }
s16 win10(u8 a) { return (s16)((sim.win[a] * 4 + (sim.cnt[a] >> 1)) / sim.cnt[a]); }
static void bar(u8 x, u8 y, u8 w) { u16 n = goal ? sim.n * w / goal : 0; if (n > w) n = w; fill(x, y, w, 2, C_LIT); if (n) fill(x, y, (u8)n, 2, C_GOOD); }
static u8 gradecol(const Turn *t) { return t->rank ? gcol[grade(t)] : C_DIM; }
/* the rows of the table: from y on, the winning chances to xw, the points to 158; with the words if there is room */
static void rows(u8 y, u8 x, u8 xw, u8 words) { u8 i, a, c; static Play own; for (i = 0; i < sim.arms; i++, y += words ? 9 : 7) { a = ord[i]; fill(x, y, 160 - x, 7, a == best ? C_LIT : C_BG); c = a == sim.judged ? gradecol(&tl[at]) : C_TEXT; if (words) play_at(x + 1, y + 1, xw - 20, &arm[a], 0, c, 1); else { s_coord(&arm[a]); str(x + 1, y + 1, arm[a].dir == PASS ? "PASS" : coor, c); }
    if (sim.cnt[a]) { s_start(); s_tenth(win10(a), 0); right(xw, y + 1, line, c); } else if (!words) { s_start(); s_num(arm[a].score); right(xw, y + 1, line, C_DIM); } s_start(); s_tenth(eq10(a), 1); right(158, y + 1, line, c); } (void)own; }
static void heads(u8 y, u8 x, u8 xw) { fill(x, y, 160 - x, 6, C_BG); str(x + 1, y, "PLAY", C_DIM); if (sim.n) right(xw, y, "WIN%", C_DIM); else right(xw, y, "PTS", C_DIM); right(158, y, "EQ", C_DIM); }
/* what the turn cost */
static void costs(u8 x, u8 xw, u8 y) { Turn *t = &tl[at]; u8 c; if (!t->rank) { if (at < G.n) str(x, y, "NOT RATED", C_DIM); return; } c = gradecol(t); str(x, y, gname[grade(t)], c); if (grade(t) == G_BEST) return; s_start(); s_tenth(-t->w, 0); s_ch('%'); right(xw, y, line, c); s_start(); s_tenth(-tenths(t->p), 0); right(158, y, line, c); }
static void head_line(void) { s_start(); s_str("TURN "); s_num(at + 1); str(PX + 1, 1, line, C_TEXT); s_start(); s_num(shown[0]); s_ch('-'); s_num(shown[1]); right(158, 1, line, C_DIM); }
static void look(void) { static Play own; Turn *t = &tl[at]; const Play *p; if (at >= G.n) { fill(PX, 0, PW, 94, C_BG); str(PX + 1, 1, "THE END", C_TEXT); s_start(); s_num(G.score[0]); s_ch('-'); s_num(G.score[1]); str(PX + 1, 9, line, C_TEXT); return; }
  if (table) { fill(0, 0, 160, 95, C_BG); s_start(); s_str("TURN "); s_num(at + 1); s_str("  "); s_str(name(who(at), 1)); str(1, 1, line, C_TEXT); s_start(); s_num(shown[0]); s_ch('-'); s_num(shown[1]); right(158, 1, line, C_DIM); { u8 k, x = 1; for (k = 0; k < 7; k++) { u8 l = t->t[k]; if (l != 255) x += ch(x, 10, l & BLANK || !l ? '?' : '@' + l, C_TILE); } }
    s_start(); s_num(t->bag); s_str(" IN BAG"); right(158, 10, line, C_DIM); heads(20, 0, 128); rows(27, 0, 128, 1); unpack_t(at, &own); if (sim.arms) costs(1, 128, 82); else { s_start(); s_num(own.score); play_at(1, 28, 158, &own, line, C_TEXT, 1); }
    if (simming || sim.n) { s_start(); if (simming) s_str("SIMMING. "); s_num(sim.n); s_str(" ITERS"); str(1, 91 - 1, line, C_DIM); bar(90, 91, 69); } return; }
  fill(PX, 0, PW, 94, C_BG); head_line(); unpack_t(at, &own); p = best != 255 && best < sim.arms ? &arm[best] : &own; fill(PX, 9, 1, 14, who(at) ? C_TL : C_TW); s_start(); s_num(p->score); play_at(PX + 3, 10, 158, p, line, C_TEXT, 1);
  if (t->rank) { u8 c = gradecol(t); str(PX + 1, 25, gname[grade(t)], c); if (grade(t) != G_BEST) { s_start(); s_tenth(-t->w, 0); s_ch('%'); str(PX + 1, 32, line, c); s_start(); s_tenth(-tenths(t->p), 0); right(158, 32, line, c); } } else str(PX + 1, 25, "NOT RATED", C_DIM);
  if (sim.arms) { heads(41, PX, 135); rows(48, PX, 135, 0); if (simming || sim.n) bar(PX + 1, 92, 58); } }
/* the summary: a page of its own */
static void summary(void) { u8 i, y; static Play q; fill(0, 0, 160, 95, C_BG); str(1, 1, name(whom, 1), C_TEXT); s_start(); s_num(G.score[0]); s_ch('-'); s_num(G.score[1]); right(158, 1, line, C_TEXT); for (i = 0, y = 11; i < 5; i++, y += 8) { str(1, y, gname[i], gcol[i]); s_start(); s_num(sum.count[i]); right(66, y, line, C_TEXT); }
  if (done < todo && !simming) { s_start(); s_str("RATING "); s_num(done + 1); s_str(" OF "); s_num(todo); str(80, 11, line, C_GOOD); } else if (simming) { s_start(); s_str("SIMMING TURN "); s_num(at + 1); str(80, 11, line, C_GOOD); bar(80, 18, 78); s_start(); s_num(sim.n); s_str(" ITERS"); str(80, 22, line, C_DIM); }
  str(80, 29, "GIVEN UP", C_DIM); s_start(); s_tenth(sum.w, 0); s_ch('%'); str(80, 37, line, C_TEXT); s_start(); s_tenth(tenths(sum.lost), 0); s_str(" PTS"); right(158, 37, line, C_TEXT);
  fill(0, 51, 160, 8, msel ? C_BG : C_LIT); str(1, 52, "WHOLE GAME", C_TEXT); for (i = 0, y = 59; i < sum.nworst; i++, y += 7) { Turn *t = &tl[sum.worst[i]]; u8 c = gradecol(t); if (msel == i + 1) fill(0, y, 160, 7, C_LIT); s_start(); s_num(sum.worst[i] + 1); str(1, y + 1, line, C_DIM); unpack_t(sum.worst[i], &q); s_start(); s_tenth(-t->w, 0); s_ch('%'); right(132, y + 1, line, c); s_start(); s_tenth(-tenths(t->p), 0); right(158, y + 1, line, c); play_at(13, y + 1, 108, &q, 0, c, 1); } }
/* ---- everything ---- */
void v_side(void) { if (page == PG_SUM) { summary(); return; } if (page == PG_REVIEW) { look(); return; } scores(); if (zoom) map(); else { bagline(); v_history(); } }
void v_look(void) { look(); }
void v_clear(void) { fill(0, 0, 160, 102, C_BG); }
void v_all(void) { fill(PX - 1, 0, 61, 102, C_BG); if (page != PG_SUM && !(page == PG_REVIEW && table)) v_board(); v_side(); v_rack(); v_hint(); }
void v_unseen(void) { u8 n = count_unseen(); fill(PX, 16, PW, 86, C_BG); s_start(); s_num(n); s_str(" UNSEEN"); str(PX + 1, 17, line, C_TEXT); letters(PX + 1, 26, C_DIM); }
/* a list to choose from: in the column, or 94 wide where the lines are long */
void v_menu(const char *title, const char *const *it, u8 n, u8 a, u8 all) { u8 i, big_ = 0, x, y, h; for (i = 0; i < n; i++) if (wide(it[i]) > 56) big_ = 1; if (wide(title) > 56) big_ = 1; x = big_ ? 66 : PX; h = n > 9 ? 8 : 9; if (all) { fill(x, 0, 160 - x, 102, C_BG); fill(x, 0, 1, 102, C_LIT); str(x + 3, 3, title, C_GOOD); } for (i = 0, y = 12; i < n; i++, y += h) { fill(x + 1, y, 159 - x, h, i == a ? C_LIT : C_BG); if (wide(it[i]) > 156 - x) cuts++; str(x + 3, y + 2, it[i], i == a ? C_TEXT : C_DIM); } }
