/* the NES screen above hw.s: board, tiles, rack, message, cursor, colors. The panel is in panel.c. See SCREEN.md */
#include "nes.h"
u8 colmap[X_COUNT], view; static u8 started, retint, clashy, half, optkey = 255;
static u8 sqnow[240];           /* what each square shows: kind << 6 | blank << 5 | letter; an empty one 0, or 1 where the cursor is */
static u8 rknow[7]; static u8 nspr, sprl[56]; static u8 sprdue; extern u8 np;
#define DARKGRAY 3
#define H(h) (0x12 | (h) << 2)
static const u8 cm[2][X_COUNT] = {{0, 1, 3, 3, 3, 1, 0, H(3), H(0), H(1), 0, 1, 3, H(0), H(1), H(2), H(3), 0, 3}, {3, 0, H(2), 0, 1, 0, H(2), H(2), H(0), H(0), 0, 1, 3, H(0), H(1), H(2), H(3), 0, 0}};
/* four palettes, one a hue: red, pink, blue, cyan. The sprites': last play, tiles being laid, blanks; the corners of premium squares; the cursor on the board, and while the rack has the pad */
static const u8 pals[2][33] = {{0x0F,0x37,0x16,0x00, 0x0F,0x37,0x25,0x00, 0x0F,0x37,0x12,0x00, 0x0F,0x37,0x2C,0x00, 0x0F,0x27,0x21,0x16, 0x0F,0x16,0x25,0x12, 0x0F,0x12,0x30,0x37, 0x0F,0x17,0x27,0x2C, 0x0F},
                               {0x0F,0x20,0x16,0x10, 0x0F,0x20,0x35,0x10, 0x0F,0x20,0x01,0x10, 0x0F,0x20,0x2C,0x10, 0x0F,0x27,0x21,0x16, 0x0F,0x16,0x35,0x01, 0x0F,0x11,0x0F,0x0F, 0x0F,0x17,0x27,0x2C, 0x10}};
void v_theme(void) { u8 i; for (i = 0; i < X_COUNT; i++) colmap[i] = cm[light][i]; for (i = 0; i < 33; i++) PALS[i] = pals[light][i]; if (started) v_all(); else palf = 1; }

/* ---- sprites: 0-3 the cursor, 4-6 the dots, then what lies on the board's tiles, first what must not be missing if more than eight meet on a line */
static void spr(u8 n, u8 x, u8 y, u8 t, u8 a) { volatile u8 *o = OAM + (u8)(n << 2); o[0] = y - 1; o[1] = t; o[2] = a; o[3] = x; dma = 1; }
/* the cursor is two sprites wide: with seven lit tiles in its row that is one too many, and the last tile would lose its light. Then, on an empty square, it is the arrow alone, one sprite;
   on a lit tile that tile's light goes; on another tile, or a blank, whose letter is in the light, the cursor's right side */
#define NZ (*(u8 *)0x7EB0)      /* zeros of blanks as sprites, and where: bytes between the interrupt's lists */
#define ZER ((u8 *)0x7EB1)
static u8 shown_cur(void);
static u8 crowded(void) { u8 i, m = 255, n = 0, a = nopoints ? 2 : 1, x = PX + a + 12 * (cur & 15), y = PY + a - 1 + 12 * (cur >> 4); const u8 *s = sprl; if (sprdue || view) return 0;
  for (i = 0; i < nspr; i++) { if (s[0] == y) { n++; if (s[3] == x) m = i; } OAM[28 + (u8)(i << 2)] = s[0]; s += 4; }
  for (i = 0; i < NZ; i++) if (ZER[i << 1] == (u8)(y + 5 - a)) n++;
  if (n < 7 || !shown_cur()) return 0; if (m != 255 && !(sqnow[cur] & 32)) { OAM[28 + (u8)(m << 2)] = 0xF8; return 0; } return 1; }
/* with all seven tiles laid there is nothing for it to say while the pad is on the rack */
static u8 shown_cur(void) { return !view && (focus == F_BOARD || (focus == F_RACK && np < 7)); }
static void cursor(void) { u8 on = shown_cur(), x, y, t, i, a, w = crowded(); dma = 1; if (!on) { for (i = 0; i < 4; i++) spr(i, 0, 249, 0, 0); return; }
  x = PX - 1 + 12 * (cur & 15); y = PY - 1 + 12 * (cur >> 4); t = look(cur) ? 8 : down ? 4 : 0; a = focus == F_RACK ? 3 : 2; if (w && t < 8) { spr(0, x + 3, y + 3, 209 + (t >> 2), a); for (i = 1; i < 4; i++) spr(i, 0, 249, 0, 0); return; }
  for (i = 0; i < 4; i++) spr(i, x + (i & 1 ? 8 : 0), w && (i & 1) ? 249 : y + (i & 2 ? 8 : 0), 192 + t + i, a); }
/* one more on a tile: 16 bytes in LOWB, at x, y */
static void put(u8 x, u8 y, u8 pal) { u8 t; u8 *s; if (nspr >= 14) return; t = 160 + half + nspr; g_tile(768 + t, LOWB, 0); s = sprl + (nspr << 2); s[0] = y - 1; s[1] = t; s[2] = pal; s[3] = x; nspr++; }
/* the light on the tiles of the last play and on those being laid, one sprite each, 8 x 8 with the letter left out; and the letters of blanks, which could not be red in the bitmap beside a colored square */
static void tint(u8 i, u8 key) { u8 c = i & 15, r = i >> 4, t = key & 31, k = key >> 6, j, a, m, p, *b = LOWB; const u8 *f; if (k == 1 && (view || !(key & 32))) return;
  if (view) { f = fontsm + (u8)((t << 2) + (t << 1)); for (j = 0; j < 8; j++) { a = j == 7 ? 0 : j ? 0xFE & ~(f[j - 1] >> 1) : 0xFE; b[j] = k == 2 ? a : 0; b[j + 8] = k == 3 ? a : 0; } put(SX + (c << 3), SY + (r << 3), 0); return; }
  f = fonttl + (u8)((t << 3) + t); p = key & 32 ? 0 : points[t]; for (j = 0; j < 8; j++) { m = f[j]; if (nopoints) m >>= 1; a = 0; if (!nopoints && j >= 4) { a = fontpt[(u8)(((p >= 10 ? p - 10 : p) * 5) + j - 4)] >> 6; if (p >= 10) a |= 4; } a = ~(a | m); if (!(key & 32)) m = 0; b[j] = (k == 2 ? a : 0) | m; b[j + 8] = (k == 3 ? a : 0) | m; }
  a = nopoints ? 2 : 1; put(PX + a + 12 * c, PY + a + 12 * r, 0); }
/* the zero of a blank and the tail of its Q, 8 x 8 from (2, 5) in the square: in the bitmap they are red only where no colored square is beside the tile */
static void zero(u8 i, u8 key) { u8 j, o = 0, x = PX + 2 + 12 * (i & 15), y = PY + 5 + 12 * (i >> 4), q = fonttl[(u8)((key & 31) * 9) + 8], *b = LOWB; if (NZ >= 2) return; for (j = 0; j < 8; j++) { u8 v = 0; if (nopoints) { if (j == 5) v = q >> 1; } else { if (j < 5) v = fontpt[j] >> 5; if (j == 4) v |= q << 1; } b[j] = b[j + 8] = v; o |= v; }
  if (!o) return; g_tile(768 + 188 + (half ? 2 : 0) + NZ, b, 0); ZER[NZ << 1] = y - 1; ZER[(NZ << 1) + 1] = x; NZ++; }
/* six cells of the board are shared by the corners of two colored squares, which a cell cannot show: the upper one's corner is a sprite. a: the upper right square, b: the lower left */
static const u8 ca[6] = {0x19, 0x59, 0x5D, 0x77, 0x95, 0xD1}, cb[6] = {0x28, 0x68, 0x6C, 0x86, 0xA4, 0xE0}, hueof[5] = {0, 3, 2, 1, 0};
static void clash(void) { u8 n, a, b, j, t; volatile u8 *o; u16 k; for (n = 0; n < 6; n++) { o = OAM + 252 - (n << 2); a = ca[n]; b = cb[n]; o[0] = 0xF8; if (view) continue; j = b & 15; k = ((u16)((PY + 12 * (b >> 4)) >> 3) << 5) + ((PX + 8 + 12 * j) >> 3); t = hueof[bon[b]];
    if (sqnow[b] > 1) { if (sqnow[a] > 1) continue; t = hueof[bon[a]]; } else if (sqnow[a] <= 1) { o[1] = (bon[a] == 2 ? 205 : 207) + (nolabels || sqnow[a]); o[2] = 1; o[3] = (u8)(k & 31) << 3; o[0] = (u8)((u8)(k >> 5) << 3) - 1; } g_hue(k, t); } dma = 1; }
/* before anything goes up: what follows from the squares. The new sprites wait in sprl until their pictures and the tiles under them are on the screen */
static void settle(void) { u8 r, i; if (clashy) { clashy = 0; clash(); } if (retint) { retint = 0; nspr = NZ = 0; half ^= 14; for (i = 0; i < 3; i++) for (r = 0; r < 225; r += 16) { u8 q = r; do { u8 k = sqnow[q]; if (k >= 64 && (k & 32 ? 0 : k >= 192 ? 1 : 2) == i) { tint(q, k); if (!i && !view) zero(q, k); } q++; } while ((q & 15) != 15); if (r == 224) break; } sprdue = 1; }
  if (sprdue && !anyd) { for (i = 0; i < 56; i++) OAM[28 + i] = i < (u8)(nspr << 2) ? sprl[i] : 0xF8; for (i = 0; i < 2; i++) { volatile u8 *o = OAM + 84 + (i << 2); o[0] = i < NZ ? ZER[i << 1] : 0xF8; o[1] = 188 + (half ? 2 : 0) + i; o[2] = 0; o[3] = ZER[(i << 1) + 1]; } sprdue = 0; cursor(); } }

/* ---- squares */
static u8 hued(u8 i) { return (i & 15) < 15 && i < 240 && !let[0][i] && bon[i]; }
static void pts(u8 x, u8 y, u8 p, u8 c) { if (p >= 10) { g_bits(x - 3, y, fontpt + 5, 5, c); p -= 10; } g_bits(x, y, fontpt + p * 5, 5, c); }
static void square(u8 i, u8 key) { u8 c = i & 15, r = i >> 4, t = key & 31, x, y, b = bon[i], j, v, m, *q = LOWB;
  if (view) { const u8 *f = fontsm + (u8)((t << 2) + (t << 1)); for (j = 0; j < 8; j++) { m = j < 7 ? 0xFE : 0; if (key > 1) { v = j && j < 7 ? f[j - 1] >> 1 : 0; q[j] = m & ~v; q[j + 8] = key & 32 ? v : 0; } else { q[j] = b ? 0 : m; q[j + 8] = m; } } g_tile(((u16)(SY / 8 + r) << 5) + SX / 8 + c, q, key > 1 ? 0 : hueof[b]); return; }
  x = PX + 12 * c; y = PY + 12 * r; if (key <= 1) { static const u8 col[5] = {X_EMPTY, X_CYAN, X_BLUE, X_PINK, X_RED}; g_fill(x, y, 11, 11, col[b]); if (b && !key && !nolabels) { v = b == 1 || b == 3 ? X_INK : X_FACE; x += b > 2 ? 1 : 2; g_bits(x, y + 2, fontlab + (b == 1 || b == 3 ? 7 : 0), 7, v); g_bits(x + 4, y + 2, fontlab + (b > 2 ? 14 : 21), 7, v); } return; }
  g_fill(x, y, 11, 11, X_FACE); if (key >= 128) { v = nopoints ? 0 : 10; g_fill(x + v, y, 1, 11, X_EMPTY); g_fill(x, y + v, 11, 1, X_EMPTY); }   /* the light is 8 x 8: around it a frame one point wide on every side */
  { const u8 *f = fonttl + (u8)((t << 3) + t); u8 n = nopoints ? 2 : 0; v = X_INK; if (key & 32) { v = hued(i + 1) || hued(i + 16) || hued(i + 17) || hued(i - 1) || hued(i + 15) ? X_INK : X_RED; g_bits(x + 1 + n, y + 9 + (n >> 1), f + 8, 1, v); } else g_bits(x + 1 + n, y + 1 + (n >> 1), f, 9, X_INK); } if (!nopoints) pts(x + 7, y + 5, key & 32 ? 0 : points[t], v); }
u8 fresh(void);
void v_sq(u8 i) { u8 t, k, o; if (fresh()) return; t = look(i); k = t ? kind << 6 | (t & 31) | (t & BLANK ? 32 : 0) : i == cur && shown_cur(); if (i == cur) cursor(); o = sqnow[i]; if (k == o) return; sqnow[i] = k; if ((k | o) >= 64) retint = 1; if (k < 64 || o < 64 || ((k ^ o) & 63) || (!view && (k >= 128) != (o >= 128))) { square(i, k); clashy = 1; } }
void v_board(void) { u8 r, i; if (fresh()) return; i = nolabels | nopoints << 1; if (i != optkey) { u8 d = i ^ optkey, k; optkey = i; for (r = 0; r < 240; r++) { k = sqnow[r]; if (k > 1 ? d & 2 : bon[r] && (d & 1)) sqnow[r] = 0xFF; } } for (r = 0; r < 15; r++) { i = r << 4; do { v_sq(i); i++; } while ((i & 15) != 15); if (!hold) scr_step(); } cursor(); }

/* ---- the rack */
void v_rack(void) { u8 i, x, t, k, at, m, c; if (fresh()) return; for (i = 0, x = 16; i < 7; i++, x += 17) { t = slot[i]; at = i == sel && (focus == F_SWAP || (focus == F_RACK && t != 255 && !slotused[i])); m = focus == F_SWAP && slotused[i]; if (t == 255 || (slotused[i] && focus != F_SWAP)) t = 31; k = (t || focus != F_SWAP ? t : 30) | m << 5 | at << 6 | nopoints << 7; /* 30: a blank while tiles are marked, its zero in black, for the neighbor's color may share its cell */ if (k == rknow[i]) continue;
    if ((k ^ rknow[i]) & 0xBF) { if (t == 31) { g_fill(x, RACKY, 16, 16, X_LINE); g_fill(x + 1, RACKY + 1, 14, 14, X_PAGE); } else { g_fill(x, RACKY, 16, 16, m ? X_CYAN : X_FACE); g_bits(x + 2 + (nopoints << 1), RACKY + 2, fontrk + ((u16)t * 13), 13, X_INK); if (!nopoints) pts(x + 12, RACKY + 10, points[t], !t && focus != F_SWAP ? X_RED : X_INK); } }
    g_fill(x, RACKY + 17, 16, 2, at ? X_TEXT : X_PAGE); rknow[i] = k; } cursor(); }

/* ---- the message, over the rack and the hints. Its last line of points shares cells with the rack, where a marked tile has its own color: quiet is a color in the light theme, so there it is black */
static u8 msgx; static u16 msgsum;      /* a sum of what it says: the same again is not drawn again */
void v_msg(const char *s, u8 color) { static const u8 col[4] = {X_TEXT, X_GOOD, X_BAD, X_QUIET}; u16 h = color + 1 + (focus == F_SWAP ? 8 : 0); const char *p; for (p = s; *p; p++) h = (u16)((h << 5) - h) + (u8)*p; if (!h) h = 1; if (h == msgsum) return; msgsum = h; g_fill(16, MSGY, 236, 8, X_PAGE); msgx = txt(16, MSGY, s, light && (color == 3 || focus == F_SWAP) ? X_TEXT : col[color]); if (busyv) { u8 i; for (i = 4; i < 7; i++) OAM[(i << 2) + 3] = msgx - 14 + (i << 2); dma = 1; } if (phase == 1 || busyv) flush(); /* the work that follows leaves the screen no time */ }

/* ---- which of the two screens it is */
/* what is half on the screen goes up before a long piece of work in the shadow */
void flush(void) { if (hold) return; while (anyd) { scr_step(); wait_frame(); } if (busyv) return;
  rowfrom = 25; for (anydf = 1; anydf; ) { scr_step(); wait_frame(); } rowfrom = 0; anydf = 1; }      /* of what looked the same, the message at least: a sum errs now and then, and nothing would put it right for a while */
/* the empty squares of a new board: they and their lines repeat every 24 points, so nine cells say it all. The top row and the right column, which reach out of these cells, are left to v_board */
static void ground(void) { u8 a, b, j, m, n, g = colmap[X_GRID], e = colmap[X_EMPTY]; u16 k, q; for (b = 0; b < 3; b++) for (a = 0; a < 3; a++) {
    for (j = 0; j < 8; j++) { n = (u8)((b << 3) + j + 24 - (PY - 1)) % 12; m = n ? a == 1 ? 0x10 : a == 2 ? 1 : 0 : 0xFF; LOWB[j] = (g & 1 ? m : 0) | (e & 1 ? ~m : 0); LOWB[j + 8] = (g & 2 ? m : 0) | (e & 2 ? ~m : 0); }
    for (k = ((3 + b) << 5) + 2 + a; k < 25 * 32; k += 96) for (n = a, q = k; n < 22; n += 3, q += 3) g_tile(q, LOWB, 0); }
  for (n = 0; n < 240; n++) sqnow[n] = n < 16 || (n & 15) == 14 || bon[n] ? 0xFF : 0; }
u8 fresh(void) { u8 w = view; if (!started) return 1; if (side == P_MOVES || (side == P_SUM && phase)) w = 1; else if (side != P_MENU && side != P_UNSEEN) w = 0; if (w == view) return 0; flush(); view = w; v_all(); return 1; }
void v_all(void) { u8 i, x, y; char s[2]; started = hold = 1; menuwas = 0; msgsum = 0; msgx = 16; g_fill(0, 0, 0, 240, X_PAGE);
  if (side == P_MOVES || (side == P_SUM && phase)) view = 1; else if (side != P_MENU && side != P_UNSEEN) view = 0;
  if (view) g_fill(SX - 1, SY - 1, 121, 121, X_GRID); else g_fill(PX - 1, PY - 1, 181, 181, X_GRID);
  s[1] = 0; for (i = 0; i < 15; i++) { s[0] = 'A' + i; x = view ? SX + (i << 3) + ((7 - wid(s)) >> 1) : PX + 12 * i + ((11 - wid(s)) >> 1); txt(x, view ? SY - 9 : PY - 9, s, X_COORD); s[0] = i < 9 ? '1' + i : '[' + (i - 9); rtxt(12, view ? SY + (i << 3) : PY + 2 + 12 * i, s, X_COORD); }
  if (view) for (i = 0; i < 240; i++) sqnow[i] = 0xFF; else ground(); for (i = 0; i < 7; i++) rknow[i] = 0x7F; for (i = 7; i < 64; i++) OAM[(u8)(i << 2)] = 0xF8; retint = clashy = 1; optkey = nolabels | nopoints << 1; v_board(); v_rack(); v_side(); hintstale = 1; v_hint(); settle(); scr_blast(); settle(); }

/* ---- time and buttons */
#ifndef DEMO
extern volatile u8 latch;       /* hw.s: buttons pressed since v_pad last looked: a short press while something was drawn or saved is not lost */
#endif
static u8 keys(u8 p) { u8 k = 0; if (p & 128) k = K_A; if (p & 64) k |= K_B; if (p & 32) k |= K_C; if (p & 16) k |= K_S; if (p & 8) k |= K_U; if (p & 4) k |= K_D; if (p & 2) k |= K_L; if (p & 1) k |= K_R; return k; }
u8 v_pad(void) { if (!busyv) settle(); scr_step(); wait_frame(); keep_clock();
#ifdef DEMO
  { u8 k = keys(get_pad()); void demo_pad(u8 k); demo_pad(k); return k; }
#else
  { static u8 was; u8 k = get_pad(), l = latch, two = l & was;     /* pressed, let go and pressed again while something was drawn: first say that it was let go */
    if (two) { was = k & ~two; return keys(was); } latch = 0; was = k | l; return keys(was); }
#endif
}
u8 v_held(void) { return keys(taps); }
void v_work(void) {} u16 v_ticks(void) { return get_ticks(); }
void v_busy(u8 on) { u8 i; if (on) { taps = 0; while (anyd || anydf || retint || sprdue || clashy) v_pad(); doty = MSGY + 4; for (i = 4; i < 7; i++) spr(i, msgx - 14 + (i << 2), 249, 204, 2); } busyv = on;
#ifndef DEMO
  if (!on) latch = 0;           /* but one while the machine thought is */
#endif
  if (on && (side == P_HIST || side == P_MOVES)) v_hint(); if (!on) scr_forget(); if (!on) for (i = 4; i < 7; i++) spr(i, 0, 249, 204, 2); }
