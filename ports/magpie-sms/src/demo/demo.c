/* The game's screen on the Master System (256x192) and the Game Gear (160x144), two layouts of each, with positions of a real game (../samplepos).
   Drawn by bands: eight lines of points in work RAM, turned into tiles; a tile that is there already is used again (the Master System has room for 448, its screen has 768 places).
   1: next position. 2: other layout. RIGHT: light and dark. At C000 for the tests: tiles used, most ever, frames a whole screen took, frames for one square, buttons seen */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned long u32;
#include "samplepos.h"
__sfr __at(0xBE) VD; __sfr __at(0xBF) VC; __sfr __at(0xDC) JA; __sfr __at(0x00) JS;
extern volatile u16 frames; extern volatile u8 paused;
extern const u8 font58[], font46[], font55[], fonttile[], fontpts[], fontrack11[]; static const u8 points[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
volatile struct { u16 used, most, whole, one; u8 seen, scene, lay, light; u16 over; u8 cuts; } __at(0xC000) out;
#ifdef GG
#define W 160
#define H 144
#define NX 6
#define NY 3
#else
#define W 256
#define H 192
#define NX 0
#define NY 0
#endif
static u8 band[W * 8]; static u8 by, cx0, cx1;      /* the band's first line; cells drawn */
#ifdef GG
#define LAYS 2
#else
#define LAYS 3
#endif
static u8 scene, lay, light; static const SamplePos *S;
/* palette 0, the board and the rack; palette 1, the panel and the sprites */
enum { BG, PLAIN, DL, TL, DW, TW, TILE, INK, LAST, PEND, LAB, COORD, TEXT, AMBER, GOOD, PTS };
enum { X0, PANEL, LINE, PTEXT, MUTED, BLUE, SEL, PGOOD, BAD, P1, P2, PAMB, ORANGE, RTILE, RINK, RPTS };
#ifdef GG
#define C(r,g,b) ((r) >> 4 | ((g) >> 4) << 4 | (u16)((b) >> 4) << 8)
#else
#define C(r,g,b) ((r) >> 6 | ((g) >> 6) << 2 | ((b) >> 6) << 4)
#endif
static const u16 pal[2][32] = {
#ifdef GG
{C(16,20,27),C(48,54,72),C(31,108,124),C(44,86,192),C(136,64,124),C(176,48,60),C(244,232,204),C(0,0,0),C(248,200,80),C(168,204,255),C(255,255,255),C(163,169,183),C(255,255,255),C(255,192,48),C(112,224,128),C(120,80,32),
 C(16,20,27),C(32,36,48),C(80,88,104),C(255,255,255),C(163,169,183),C(112,168,255),C(48,64,104),C(112,224,128),C(255,96,96),C(112,168,255),C(255,160,64),C(255,192,48),C(255,144,48),C(244,232,204),C(0,0,0),C(120,80,32)},
#else
{C(0,0,0),C(85,85,85),C(0,170,170),C(0,85,255),C(170,85,170),C(170,0,0),C(255,255,170),C(0,0,0),C(255,170,85),C(170,255,255),C(255,255,255),C(170,170,170),C(255,255,255),C(255,170,0),C(85,255,85),C(85,85,0),
 C(0,0,0),C(0,0,85),C(85,85,170),C(255,255,255),C(170,170,170),C(85,170,255),C(0,85,170),C(85,255,85),C(255,85,85),C(85,170,255),C(255,170,0),C(255,255,85),C(255,170,0),C(255,255,170),C(0,0,0),C(85,85,0)},
#endif
#ifdef GG
{C(210,214,222),C(250,250,252),C(160,216,236),C(112,160,248),C(240,176,208),C(240,112,112),C(240,216,160),C(0,0,0),C(248,184,64),C(255,255,255),C(16,24,48),C(72,80,96),C(0,0,0),C(192,96,0),C(0,112,32),C(112,72,24),
 C(210,214,222),C(250,250,252),C(170,176,188),C(0,0,0),C(88,96,112),C(24,88,192),C(200,220,255),C(0,112,32),C(192,0,16),C(24,88,192),C(208,112,0),C(144,80,0),C(192,80,0),C(240,216,160),C(0,0,0),C(112,72,24)}};
#else
{C(170,170,170),C(255,255,255),C(170,255,255),C(85,170,255),C(255,170,255),C(255,85,85),C(255,255,170),C(0,0,0),C(255,170,0),C(170,255,170),C(0,0,85),C(0,0,0),C(0,0,0),C(170,0,0),C(0,85,0),C(85,85,0),
 C(170,170,170),C(255,255,255),C(170,170,170),C(0,0,0),C(85,85,85),C(0,85,170),C(170,255,255),C(0,85,0),C(170,0,0),C(0,85,255),C(255,170,0),C(170,85,0),C(170,85,0),C(255,255,170),C(0,0,0),C(85,85,0)}};
#endif
/* ---- into the band */
static void box(u8 x, u8 y, u8 w, u8 h, u8 c) { u8 i, n; u8 *p; if (!w || y >= (u8)(by + 8) || (u16)y + h <= by) return; for (i = 0; i < 8; i++) { n = by + i; if (n < y || n >= (u16)y + h) continue; p = band + (u16)i * W + x; for (n = w; n; n--) *p++ = c; } }
static void bits(u8 x, u8 y, const u8 *f, u8 h, u8 c) { u8 i, m; u8 *p; if (y >= (u8)(by + 8) || (u16)y + h <= by) return; for (i = 0; i < h; i++) { if (y + i < by || y + i >= by + 8) continue; m = f[i]; p = band + (u16)(u8)(y + i - by) * W + x; for (; m; m <<= 1, p++) if (m & 0x80) *p = c; } }
#ifdef GG
#define ADV 4
#define FH 6
#else
#define ADV 5
#define FH 8
#endif
static const u8 q58[8] = {96, 144, 144, 144, 144, 176, 96, 16};      /* the tail a point under the line */
static void text(u8 x, u8 y, const char *s, u8 c) { u8 k; if (y >= (u8)(by + 8) || (u16)y + FH <= by) return; for (; *s && x < W - ADV; s++) { k = *s - 32; if (k) bits(x, y, FH == 6 ? font46 + (u16)k * 6 : *s == 'Q' ? q58 : font58 + ((u16)k << 3), FH, c); x += ADV; } }
static void small(u8 x, u8 y, const char *s, u8 c) { u8 k; for (; *s && x < W - 4; s++, x += 4) { k = *s - 32; if (k) bits(x, y, font46 + (u16)k * 6, 6, c); } }
static u8 len(const char *s) { u8 n = 0; while (s[n]) n++; return n; }
static void pts(u8 x, u8 y, u8 v, u8 c) { if (v >= 10) { bits(x - 4, y, fontpts + 5, 5, c); v -= 10; } bits(x, y, fontpts + v * 5, 5, c); }
/* ---- the board: SQ points a square, the last the line between */
static u8 SQ, bx, byy, px, pw;
static const char *const prem[8] = {"4..1...4...1..4", ".3...2...2...3.", "..3...1.1...3..", "1..3...1...3..1", "....3.....3....", ".2...2...2...2.", "..1...1.1...1..", "4..1...3...1..4"};
static const u8 kinds[5] = {PLAIN, DL, TL, DW, TW}; static const char *const prn[5] = {"", "DL", "TL", "DW", "TW"};
static const u8 lab7[5][7] = {{0}, {0, 0xC8, 0xA8, 0xA8, 0xA8, 0xCE, 0}, {0, 0xE8, 0x48, 0x48, 0x48, 0x4E, 0}, {0, 0xCA, 0xAA, 0xAE, 0xAE, 0xCA, 0}, {0, 0xEA, 0x4A, 0x4E, 0x4E, 0x4A, 0}};
static const u8 arrow[2][7] = {{0x10, 0x18, 0xFC, 0xFE, 0xFC, 0x18, 0x10}, {0x38, 0x38, 0x38, 0xFE, 0x7C, 0x38, 0x10}};
static u8 widei(u8 t) { return t == 13 || t == 23; }
static void letter(u8 x, u8 y, u8 t, u8 blank) { u8 c = INK;       /* x, y the face's corner */
  if (SQ == 12) { bits(x + 1, y + (t == 17 ? 2 : 1), fonttile + (t << 3), 8, c); if (!blank) pts(x + 8, y + 5, points[t], PTS); else box(x + 1, y + 10, 6, 1, BAD); }
  else if (SQ == 11) { u8 ten = points[t] >= 10; bits(x + 1 - ten, y + 1, t == 17 ? q58 : font58 + ((u16)(t + 32) << 3), 8, c); if (!blank) pts(x + 6 + ten, y + 4, points[t], PTS); }
  else if (SQ == 10) { u8 ten = points[t] >= 10; bits(x + 1 - ten, y + 1, t == 17 ? q58 : font58 + ((u16)(t + 32) << 3), 8, c); if (!blank) { if (!ten) pts(x + 6, y + 4, points[t], PTS); } }
  else if (SQ == 9) bits(x + 2, y, t == 17 ? q58 : font58 + ((u16)(t + 32) << 3), 8, c);
  else bits(x + 1, y + 1, font55 + t * 5, 5, c);
  if (blank && SQ < 12) box(x + (SQ == 9 ? 6 : 1), y + SQ - 2, SQ == 9 ? 2 : 5, 1, c); }
static void square(u8 r, u8 c) { u8 x = bx + c * SQ, y = byy + r * SQ, k, t = 0, f = TILE, q; char ch; if (y >= (u8)(by + 8) || (u16)y + SQ <= by) return; ch = S->bd[r][c];
  if (ch != '.') t = ch >= 'a' ? (ch - 'a' + 1) | 0x80 : ch - '@';
  for (k = 0; k < S->nlast; k++) if (S->last[k][0] == r && S->last[k][1] == c) f = LAST;
  for (k = 0; k < S->npend; k++) if (S->pend[k][0] == r && S->pend[k][1] == c) { f = PEND; t = S->pend[k][2]; }
  if (t) { box(x, y, SQ - 1, SQ - 1, f); letter(x, y, t & 31, t & 0x80); }
  else { q = prem[r > 7 ? 14 - r : r][c]; q = q == '.' ? 0 : q - '0'; box(x, y, SQ - 1, SQ - 1, kinds[q]); if (q) { if (SQ > 9) { small(x + (SQ == 12 ? 2 : 1), y + (SQ == 12 ? 3 : 2), prn[q], LAB); } else bits(x + (SQ == 9), y + (SQ == 9), lab7[q], 7, LAB); } }
  if (r == S->crow && c == S->ccol) bits(x + ((SQ - 7) >> 1), y + ((SQ - 7) >> 1), arrow[S->cdown], 7, AMBER); }
static void coords(void) { char t[3]; u8 i; if (bx < 8) return; for (i = 0; i < 15; i++) { t[0] = 'A' + i; t[1] = 0; small(bx + i * SQ + ((SQ - 4) >> 1), byy - 6, t, COORD); if (i < 9) { t[0] = '1' + i; small(bx - 5, byy + i * SQ + ((SQ - 6) >> 1), t, COORD); } else { t[0] = '1'; t[1] = '0' + i - 9; t[2] = 0; small(bx - (bx > 8 ? 9 : 8), byy + i * SQ + ((SQ - 6) >> 1), t, COORD); } } }
/* a rack tile w x h */
static void rtile(u8 x, u8 y, u8 w, u8 h, u8 i, u8 p) { u8 t = S->rack[i], f = p ? RTILE : TILE, k = p ? RINK : INK; if (t == 255) { box(x, y, w, h, p ? SEL : PLAIN); return; } if (S->marks >> i & 1) f = p ? PAMB : LAST; box(x, y, w, h, f); if (!t) return; { const u8 *g = fontrack11 + (u16)t * 22; bits(x + 1, y + 1, g, 11, k); bits(x + 9, y + 1, g + 11, 11, k); } pts(x + w - 4, y + h - 6, points[t], k); }
/* ---- the panel */
static u8 cuts, PIT = FH + 1; /* a row's height */
static u8 y0; static void row(const char *s, u8 c) { text(px + 2, y0, s, c); y0 += PIT; }
static void rule(void) { box(px + 2, y0 + 1, pw - 4, 1, LINE); y0 += 4; }
static void right(u8 y, const char *s, u8 c) { text(px + pw - 1 - len(s) * ADV, y, s, c); }
static const u8 gc[5] = {PGOOD, PTEXT, PAMB, ORANGE, BAD};
static void scores(void) { u8 k; for (k = 0; k < 2; k++) { box(px, y0, pw, FH + 4, k ? PANEL : SEL); box(px, y0, 1, FH + 4, k ? P2 : P1); text(px + 2, y0 + 2, k ? "MAGPIE" : "YOU", PTEXT); right(y0 + 2, k ? S->theirs : S->mine, PTEXT); y0 += FH + 5; } }
static void bag(void) { char u[11]; const char *s = S->unseen, *b = S->bag; u8 i; y0 += 1; row(b, MUTED); }
/* a play and its score in a narrow panel: without its brackets where they do not fit */
static void play(const char *s, const char *v, u8 c, u8 cv) { static char t[16]; u8 room = (pw - 3) / ADV - len(v), i = 0, n;
#ifdef GG
  while (*s != ' ') s++; s++;     /* the word alone: 9 letters and its score do not fit with where it lies */
#endif
  n = len(s); if (n > room || (n == room && W == 160)) { for (; *s; s++) if (*s != '(' && *s != ')') t[i++] = *s; t[i] = 0; s = t; n = i; } if (n > room) { small(px + 2, y0 + 1, s, c); } else text(px + 2, y0, s, c); right(y0, v, cv); y0 += PIT; }
static void hist(u8 from) { u8 k, two; for (k = from; k < 7; k++) { two = S->second >> k & 1; if (k == S->sel) box(px, y0 - (PIT > FH), pw, PIT, SEL); box(px, y0 - (PIT > FH), 1, PIT, two ? P2 : P1); play(S->play[k], S->sc[k], two ? MUTED : PTEXT, two ? MUTED : PTEXT); } }
static void sims(u8 n) { u8 k; for (k = 0; k < n; k++) play(S->sim[k], S->val[k], gc[S->grade[k]], gc[S->grade[k]]); }
static void screen(void) { u8 i; /* all of it, into this band */
  { u8 *p = band; u16 n; for (n = W * 8; n; n--) *p++ = BG; }
  for (i = 0; i < 8; i++) { u8 *p = band + (u16)i * W + px, n = pw; u8 k = by + i < (lay && W == 160 ? 136 : H) ? PANEL : X0; for (; n; n--) *p++ = k; }
  coords(); { u8 r, c; for (r = 0; r < 15; r++) { u8 y = byy + r * SQ; if (y >= (u8)(by + 8) || (u16)y + SQ <= by) continue; for (c = 0; c < 15; c++) square(r, c); } }
  y0 = 0;
#ifdef GG
  if (!lay) { scores(); bag(); rule(); hist(0); rule(); if (y0 + 14 < 122) sims((120 - y0) / 7); text(2, 121, S->msg, GOOD); for (i = 0; i < 7; i++) rtile(1 + i * 17, 129, 16, 14, i, 0); }
  else { for (i = 0; i < 7; i++) rtile(142, 1 + i * 19, 16, 17, i, 1); text(1, 137, "YOU", TEXT); text(17, 137, S->mine, AMBER); text(37, 137, "MAGPIE", COORD); text(65, 137, S->theirs, AMBER); { const char *w = S->play[6]; while (*w != ' ') w++; text(85, 137, w + 1, TEXT); right(137, S->sc[6], TEXT); } }
#else
  if (lay) { u8 h, n; /* every line of the panel is a row of tiles; the list has what tiles the board leaves: cuts is how many of its 14 rows go, the worst plays found (three stay), then the oldest moves */
    box(px, 0, pw, 8, SEL); box(px, 0, 1, 8, P1); box(px, 8, 1, 8, P2); text(px + 2, 0, "YOU", PTEXT); right(0, S->mine, PTEXT); text(px + 2, 8, "MAGPIE", PTEXT); right(8, S->theirs, PTEXT); text(px + 2, 16, S->bag, MUTED);
    if (lay == 2) for (i = 0; i < 7; i++) rtile(24 + i * 16, 168, 15, 15, i, 0); else for (i = 0; i < 4; i++) rtile(px + i * 16, 32, 15, 14, i, 1); if (lay == 1) for (i = 4; i < 7; i++) rtile(px + 8 + (i - 4) * 16, 48, 15, 14, i, 1);
    n = cuts < 2 ? 5 - cuts : 3; h = cuts < 2 ? 0 : cuts - 2; if (h > 6) { h = 6; n = 0; } y0 = lay == 2 ? 40 : 72; PIT = 8; hist(h); if (n) { row(S->head, PAMB); sims(n); } text(px + 2, 184, S->msg, PGOOD); PIT = FH + 1; }
  else { scores(); bag(); rule(); hist(0); rule(); row(S->head, PAMB); sims(5); y0 = 165; row(S->msg, PGOOD); row("1 PLAY  2 BACK", MUTED); row("PAUSE  MENU", MUTED); }
  if (!lay) for (i = 0; i < 7; i++) rtile(bx + 22 + i * 18, 176, 17, 15, i, 0);
#endif
}
/* ---- tiles: each once. ref: places that show it */
#define NT 448
static u16 head[256], next[NT], key[NT]; static u8 ref[NT]; static u16 name[(W / 8) * (H / 8)], freet, used; static u8 ct[32], cu[32];
/* the interrupt reads the VDP's status, which forgets the first of the two bytes: not between them */
static void vaddr(u16 a) { __asm__("di"); VC = (u8)a; VC = a >> 8; __asm__("ei"); }
static void cells(void) { u8 cx, i, *p, *q; u16 h, n, at, old; for (cx = cx0; cx < cx1; cx++) { p = band + (cx << 3); q = ct; h = 0;
    for (i = 0; i < 8; i++) { u8 a = 0, b = 0, c = 0, d = 0, m = 0x80, v; do { v = *p++; if (v & 1) a |= m; if (v & 2) b |= m; if (v & 4) c |= m; if (v & 8) d |= m; m >>= 1; } while (m); p += W - 8; q[0] = a; q[1] = b; q[2] = c; q[3] = d; h = (h << 3 | h >> 13) ^ (a | (u16)b << 8) ^ (c << 4) ^ ((u16)d << 7); q += 4; }
    i = (u8)h ^ (h >> 8); for (n = head[i]; n != 0xFFFF; n = next[n]) if (key[n] == h) { u8 j; vaddr(n << 5); for (j = 0; j < 32; j++) cu[j] = VD; for (j = 0; j < 32 && cu[j] == ct[j]; j++) ; if (j == 32) break; }
    if (n == 0xFFFF) { n = freet; if (n == 0xFFFF) { n = 0; out.over++; } else { u8 j; freet = next[n]; used++; if (used > out.most) out.most = used; next[n] = head[i]; head[i] = n; key[n] = h; ref[n] = 0; vaddr((n << 5) | 0x4000); for (j = 0; j < 32; j++) VD = ct[j]; } }
    if (ref[n] != 255) ref[n]++; at = (u16)(by >> 3) * (W / 8) + cx; old = name[at];
    if (old != 0xFFFF && ref[old] != 255 && !--ref[old]) { u16 *l; h = key[old]; l = &head[(u8)h ^ (h >> 8)]; while (*l != old) l = &next[*l]; *l = next[old]; next[old] = freet; freet = old; used--; }
    name[at] = n; if (cx >= (px >> 3) && !(W == 160 && lay && by >= 136)) n |= 0x0800; vaddr(0x7800 | ((u16)((by >> 3) + NY) << 6) | ((cx + NX) << 1)); VD = (u8)n; VD = n >> 8; } }
static void setup(void) { S = &samplepos[scene];
#ifdef GG
  if (lay) { SQ = 9; bx = 2; byy = 0; px = 136; pw = 24; } else { SQ = 8; bx = 0; byy = 0; px = 120; pw = 40; }
#else
  if (lay == 2) { SQ = 10; bx = 8; byy = 8; px = 168; pw = 88; } else if (lay) { SQ = 12; bx = 8; byy = 8;   /* both a tile's edge: worth 90 tiles, see tools/tiles.c */  px = 192; pw = 64; } else { SQ = 11; bx = 10; byy = 8; px = 184; pw = 72; }
#endif
}
static void show1(void) { u16 i; const u16 *p; setup(); VC = 0x26; VC = 0x81; for (i = 0; i < NT; i++) next[i] = i + 1; next[NT - 1] = 0xFFFF; for (i = 0; i < 256; i++) head[i] = 0xFFFF; for (i = 0; i < sizeof name / 2; i++) name[i] = 0xFFFF; freet = 0; used = 0; out.over = 0;
  vaddr(0xC000); p = pal[light]; for (i = 0; i < 32; i++) { VD = (u8)*p; 
#ifdef GG
    VD = *p >> 8;
#endif
    p++; }
  i = frames; cx0 = 0; cx1 = W / 8; for (by = 0; by < H; by += 8) { screen(); cells(); } out.whole = frames - i; out.used = used + out.over; out.cuts = cuts; VC = 0xE0; VC = 0x81; }
static void show(void) { cuts = 0; do show1(); while (out.over && lay && cuts++ < 10); }
/* one square of the board again, with what shares its tiles */
static void onesq(u8 r, u8 c) { u8 x = bx + c * SQ, y = byy + r * SQ, a, b, r0 = r ? r - 1 : 0, c0 = c ? c - 1 : 0, r1 = r < 14 ? r + 1 : 14, c1 = c < 14 ? c + 1 : 14; cx0 = x >> 3; cx1 = ((x + SQ - 2) >> 3) + 1; for (by = y & 0xF8; by <= (u8)(y + SQ - 2); by += 8) { for (a = 0; a < 8; a++) { u8 *p = band + (u16)a * W + (cx0 << 3); for (b = (cx1 - cx0) << 3; b; b--) *p++ = BG; } if (by < 8) coords(); for (a = r0; a <= r1; a++) for (b = c0; b <= c1; b++) square(a, b); cells(); } }
static void regs(void) { static const u8 r[22] = {0x06, 0x80, 0xA0, 0x81, 0xFF, 0x82, 0xFF, 0x83, 0xFF, 0x84, 0xFF, 0x85, 0xFB, 0x86, 0x00, 0x87, 0, 0x88, 0, 0x89, 0xFF, 0x8A}; u8 i; for (i = 0; i < 22; i++) VC = r[i]; vaddr(0x7F00); VD = 0xD0; }
void main(void) { u8 k, was = 0, i; u16 t; regs(); show(); for (;;) { t = frames; for (i = 0; i < 16; i++) onesq(i & 7, 7); out.one = frames - t; if (used > out.most) out.most = used; out.scene = scene; out.lay = lay; out.light = light;
    for (;;) { k = ~JA & 63;
#ifdef GG
      if (!(JS & 0x80)) k |= 64;
#endif
      if (paused) { paused = 0; k |= 64; was &= 63; } out.seen |= k; t = k & ~was; was = k; if (t & 16) { scene = scene == SAMPLES - 1 ? 0 : scene + 1; break; } if (t & 32) { lay = lay == LAYS - 1 ? 0 : lay + 1; break; } if (t & 8) { light ^= 1; break; } k = frames; while ((u8)frames == k) ; } show(); } }
