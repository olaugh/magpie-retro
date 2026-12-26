/* the game's screen on a Lynx, three ways: a real game's position (samplepos), drawn into the picture at $C000. RAM: BFFE what to draw (scene * 4 + layout + 1), then 0; BFFC the EEPROM's test
   layout 0: across, the whole board of 6 pixel squares and a column beside it; 1: turned, 102 x 160; 2: across, part of the board in 11 pixel squares, and a small whole one */
#include <lynx.h>
#include <6502.h>
typedef unsigned char u8; typedef unsigned u16;
#include "samplepos.h"
#include "font5.h"
extern const u8 fonttile[216];
#define PIC ((u8 *)0xC000)
#define CMD (*(volatile u8 *)0xBFFE)
enum { BG, SQ, DL, TL, DW, TW, FACE, INK, LAST, PEND, TEXT, MUTED, AMBER, GOOD, BAD, PANEL };
/* 4 bits each: green, blue, red */
static const u16 pal[16] = {0x111, 0x343, 0x8D5, 0x5C2, 0x77D, 0x33C, 0xDAE, 0x112, 0xE6F, 0xB4F, 0xFFF, 0x9A9, 0xB3F, 0xD66, 0x55F, 0x232};
static const u8 pts[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
static const char *const prem[8] = {"4..1...4...1..4", ".3...2...2...3.", "..3...1.1...3..", "1..3...1...3..1", "....3.....3....", ".2...2...2...2.", "..1...1.1...1..", "4..1...3...1..4"};
static u8 turned; static const SamplePos *s;
#pragma static-locals (on)
/* everything is a sprite: Suzy fills a rectangle by stretching one pixel, and a letter is one bit a pixel */
typedef struct { u8 c0, c1, coll; void *next; const u8 *data; int x, y; u16 w, h; u8 pen; } Scb; static Scb scb = {4, 0x90, 0x20, 0, 0, 0, 0, 0x100, 0x100, 0};
static const u8 pixel[4] = {3, 0x84, 0, 0}; static u8 g5[2][59][20], gt[2][27][28];
#define W(a, v) { *(volatile u8 *)(a) = (u8)(v); *(volatile u8 *)((a) + 1) = (u16)(v) >> 8; }    /* the low byte first: writing it clears the high one, and the compiler likes the other order */
static void go(void) { W(0xFC10, &scb) *(u8 *)0xFC91 = 1; *(u8 *)0xFD90 = 0; do *(u8 *)0xFD91 = 0; while (*(volatile u8 *)0xFC92 & 1); }
static void fill(u8 x, u8 y, u8 w, u8 h, u8 c) { scb.data = pixel; scb.c0 = 1; scb.c1 = 0x10; if (turned) { scb.x = y; scb.y = 102 - x - w; scb.w = h << 8; scb.h = w << 8; } else { scb.x = x; scb.y = y; scb.w = w << 8; scb.h = h << 8; } scb.pen = c; go(); scb.c0 = 4; }
static void stamp(u8 x, u8 y, const u8 *d, u8 c) { scb.data = d; scb.c1 = 0x90; scb.w = scb.h = 0x100; if (turned) { scb.x = y; scb.y = 101 - x; scb.c0 = 0x14; } else { scb.x = x; scb.y = y; } scb.pen = c; go(); scb.c0 = 4; }
/* n rows of bits as sprite lines, upright and lying. The lying ones are drawn upwards, so that they start on the screen: Suzy leaves out what starts beyond its edge */
static void cut(u8 *up, u8 *ly, const u8 *b, u8 n) { static u8 i, k, m; static u8 *p, *q; p = up; q = ly; for (i = 0; i < n; i++) { *p++ = 2; *p++ = b[i]; } *p = 0;
  for (i = 0; i < 8; i++) { k = 0; for (m = 0; m < n && m < 8; m++) k |= (b[m] >> (7 - i) & 1) << (7 - m); *q++ = 2; *q++ = k; } *q = 0; }
static void cutall(void) { static u8 i; for (i = 0; i < 59; i++) cut(g5[0][i], g5[1][i], font5[i], 6); for (i = 0; i < 27; i++) { static u8 k, *p; static const u8 *b; b = fonttile + (i << 3); cut(gt[0][i], gt[1][i], b, 6); p = gt[0][i]; for (k = 0; k < 8; k++) { *p++ = 2; *p++ = b[k]; } *p = 0; p = gt[1][i]; for (k = 0; k < 8; k++) { static u8 m, z; z = 0; for (m = 0; m < 8; m++) z |= (b[m] >> (7 - k) & 1) << (7 - m); *p++ = 3; *p++ = z; *p++ = 0; } *p = 0; } }
static u8 glyph(u8 x, u8 y, char ch, u8 c) { if (ch >= 'a') ch -= 32; ch -= 32; if (ch) stamp(x, y, g5[turned][ch], c); return font5[ch][6]; }
static u8 width(const char *t) { static u8 n; n = 0; for (; *t; t++) n += font5[(*t >= 'a' ? *t - 32 : *t) - 32][6] + 1; return n - 1; }
static void text(u8 x, u8 y, const char *t, u8 c) { static u8 k; k = c; for (; *t; t++) x += glyph(x, y, *t, *t >= 'a' ? AMBER : k) + 1; }
static void right(u8 x, u8 y, const char *t, u8 c) { text(x - width(t), y, t, c); }
static void num(u8 x, u8 y, u8 n, u8 c) { if (n > 9) { glyph(x - 4, y, '1', c); n -= 10; } glyph(x, y, '0' + n, c); }
static void letter(u8 x, u8 y, u8 l, u8 c) { stamp(x, y, gt[turned][l], c); }
/* the square: its tile or 0, and in kind how it is */
static u8 kind, tile; static void look(u8 r, u8 c) { static u8 k; static char ch; ch = s->bd[r][c]; tile = ch == '.' ? 0 : ch >= 'a' ? ch - 96 | 128 : ch - 64; kind = tile ? FACE : SQ; if (!tile) { ch = prem[r > 7 ? 14 - r : r][c]; if (ch != '.') kind = SQ + ch - '0'; }
  for (k = 0; k < s->nlast; k++) if (s->last[k][0] == r && s->last[k][1] == c) kind = LAST; for (k = 0; k < s->npend; k++) if (s->pend[k][0] == r && s->pend[k][1] == c) { kind = PEND; tile = s->pend[k][2]; } }
/* the letters after all the squares: the tail of the Q hangs into the square below */
static void board(u8 x0, u8 y0) { static u8 r, c, x, y, w; for (r = 0, y = y0; r < 15; r++, y += 6) for (c = 0, x = x0; c < 15; c++, x += 6) { look(r, c); if (tile) fill(x, y, 6, 6, kind); else fill(x, y, 5, 5, kind);
      if (r == s->crow && c == s->ccol) { fill(x, y, 5, 1, TEXT); fill(x, y + 4, 5, 1, TEXT); fill(x, y, 1, 5, TEXT); fill(x + 4, y, 1, 5, TEXT); } }
  for (r = 0, y = y0; r < 15; r++, y += 6) for (c = 0, x = x0; c < 15; c++, x += 6) { look(r, c); if (tile) { w = font5[(tile & 31) + 32][6]; glyph(x + (6 - w >> 1) + (w == 3), y, (tile & 31) + 64, tile & 128 ? BAD : INK); } } }
static void small(u8 x0, u8 y0) { static u8 r, c; for (r = 0; r < 15; r++) for (c = 0; c < 15; c++) { look(r, c); fill(x0 + c * 3, y0 + r * 3, tile ? 3 : 2, tile ? 3 : 2, kind); } }
static void rack(u8 x, u8 y, u8 step, u8 h) { static u8 k, t; for (k = 0; k < 7; k++, x += step) { t = s->rack[k]; if (t == 255) { fill(x, y + h - 2, step - 1, 1, MUTED); continue; } fill(x, y, step - 1, h, FACE); if (h >= 13) { letter(x + 1, y + 2, t & 31, INK); if (t) num(x + step - 5, y + h - 6, pts[t & 31], INK); } else letter(x + 1, y + 1, t & 31, INK); } }
/* n lines ending with play last; a play too long for its line has its score on the next one */
static void list(u8 x, u8 y, u8 w, u8 n, u8 last) { static u8 k, two, h; k = last; y += 7 * n; for (;;) { two = width(s->play[k]) + width(s->sc[k]) + 7 > w; h = two ? 2 : 1; if (n < h) break; n -= h; y -= 7 * h; fill(x, y - 1, 1, 7 * h, s->second >> k & 1 ? BAD : DL); if (k == s->sel) fill(x + 1, y - 1, w - 1, 7 * h, SQ);
    text(x + 3, y, s->play[k], k == s->sel ? TEXT : MUTED); right(x + w - 1, two ? y + 7 : y, s->sc[k], TEXT); if (!k--) break; } }
static void across(void) { board(3, 6); fill(96, 0, 64, 102, PANEL); fill(96, 1, 62, 8, SQ); text(98, 2, "YOU", TEXT); right(136, 2, "9:41", TEXT); right(157, 2, s->mine, TEXT); text(98, 11, "MAG", TEXT); right(136, 11, "8:15", MUTED); right(157, 11, s->theirs, TEXT);
  text(98, 20, s->bag, MUTED); list(97, 29, 61, 7, 6); text(98, 79, s->sim[0], GOOD); rack(97, 88, 9, 11); }
static void down(void) { board(6, 2); rack(2, 95, 14, 14); fill(0, 111, 102, 49, PANEL); fill(2, 112, 98, 7, SQ); text(4, 113, "YOU", TEXT); right(60, 113, "9:41", TEXT); right(98, 113, s->mine, TEXT); text(4, 121, "MAGPIE", TEXT); right(60, 121, "8:15", MUTED); right(98, 121, s->theirs, TEXT);
  list(2, 131, 98, 3, 6); text(4, 153, s->sim[0], GOOD); right(98, 153, s->bag, MUTED); }
static void part(void) { static u8 r, c, r0, c0, x, y; r0 = s->crow > 4 ? s->crow - 4 : 0; if (r0 > 6) r0 = 6; c0 = s->ccol > 4 ? s->ccol - 4 : 0; if (c0 > 6) c0 = 6; for (r = 0, y = 2; r < 9; r++, y += 11) for (c = 0, x = 2; c < 9; c++, x += 11) { look(r0 + r, c0 + c); fill(x, y, tile ? 11 : 10, tile ? 11 : 10, kind); if (tile) letter(x + 2, y + 1, tile & 31, tile & 128 ? BAD : INK); if (r0 + r == s->crow && c0 + c == s->ccol) { fill(x, y, 10, 1, TEXT); fill(x, y + 9, 10, 1, TEXT); fill(x, y, 1, 10, TEXT); fill(x + 9, y, 1, 10, TEXT); } }
  fill(103, 0, 57, 102, PANEL); text(105, 2, "YOU", TEXT); right(157, 2, s->mine, TEXT); text(105, 9, "MAG", TEXT); right(157, 9, s->theirs, TEXT); small(108, 18); text(105, 66, s->play[s->sel], TEXT); right(157, 73, s->sc[s->sel], TEXT); text(105, 80, s->sim[0], GOOD); rack(104, 88, 8, 11); }
void main(void) { static u8 i, k; *(u8 *)0xFD94 = 0; *(u8 *)0xFD95 = 0xC0; *(u8 *)0xFD92 = 0x0D; for (i = 0; i < 16; i++) { ((u8 *)0xFDA0)[i] = pal[i] >> 8; ((u8 *)0xFDB0)[i] = pal[i]; } W(0xFC04, 0) W(0xFC06, 0) W(0xFC08, 0xC000) W(0xFC0A, 0xC000) W(0xFC28, 0x7F) W(0xFC2A, 0x7F) *(u8 *)0xFC83 = 0xF3; *(u8 *)0xFC90 = 1; *(u8 *)0xFC92 = 0x20; cutall();
  /* the save: two words into the EEPROM and out again */
  lynx_eeprom_write(3, 0x4D47); lynx_eeprom_write(4, 0x5049); *(u16 *)0xBFFA = lynx_eeprom_read(3); __asm__("lda #3"); __asm__("jsr %v", lynx_eeprom_read); __asm__("sta $BFFC"); __asm__("sty $BFFD");     /* cc65 2.19 gives the high byte in Y, not X */
  *(u8 *)0xBFF8 = 0x55; for (;;) { while (!(k = CMD)) ; k--; s = &samplepos[k >> 2]; k &= 3; turned = 0; fill(0, 0, 160, 102, BG); turned = k == 1; if (!k) across(); else if (k == 1) down(); else part(); CMD = 0; } }
