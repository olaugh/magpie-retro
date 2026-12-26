/* Letters set as close as the room asks for: names of plays in the lists, which are never cut, and the messages of the big screens. In a bank of its own on the
   Game Boy, so what is written has to be in work RAM */
#include "app.h"
#include "big.h"
#include "screen.h"
#ifdef CONSOLE_GB
#pragma bank 5
#endif
#ifdef HOST
#include <stdio.h>
int cut;
#endif
extern const u8 FONT[], font46[];
/* three ways, lv: 0 every letter as wide as the next; 1 only as wide as it is drawn; 2 in thin letters 5 high */
static const u8 thin[8][6] = {{0x80,0x80,0x80,0x80,0x80,0},{0xC0,0x80,0x80,0x80,0xC0,0},{0xC0,0x80,0xC0,0x80,0xC0,0},{0xC0,0x80,0xC0,0x80,0x80,0},{0x80,0x80,0x80,0x80,0x80,0},{0x40,0x40,0x40,0x40,0x80,0},{0x80,0x80,0x80,0x80,0xC0,0},{0xE0,0x40,0x40,0x40,0x40,0}};
u8 full1;               /* a 1 with a foot in the thin letters too: MAGPIE 1 */
#if ADV == 5            /* exch, 14 wide, and a gap of 3, as two signs, \1 and \2 (app.c, s_play); usual and 5 high */
static const u8 exch[2][8] = {{0x00, 0x00, 0x4A, 0xAA, 0xE4, 0x8A, 0x6A, 0x00}, {0x10, 0x10, 0xD8, 0x94, 0x94, 0x94, 0xD4, 0x00}}, exchlow[2][6] = {{0x00, 0x4A, 0xA4, 0xC4, 0x6A, 0x00}, {0x10, 0xD8, 0x94, 0x94, 0xD4, 0x00}};
#define EXCH(ch) ((u8)(ch) < 3)
#define EXCHW(ch) ((ch) == 1 ? 8 : 9)
#else
#define EXCH(ch) 0
#define EXCHW(ch) 0
#endif
static u8 gs, gw;       /* a letter's empty columns at the left, and its width */
static const u8 *glyph(char ch, u8 lv) { static const char at[9] = "1CEFIJLT"; const u8 *f; u8 i, h = FONTH, m = 0;
#if ADV == 5
  if (EXCH(ch)) { gs = 0; gw = EXCHW(ch) - 1; return lv == 2 ? exchlow[ch - 1] : exch[ch - 1]; }
#endif
  if (lv == 2) { h = 6; f = font46 + (((u16)(ch - 32) << 2) + ((u16)(ch - 32) << 1)); for (i = full1; i < 8; i++) if (at[i] == ch) { f = thin[i]; break; } } else f = FONT + GLYPH(ch - 32);
  gs = 0; if (ch == ' ') { gw = lv == 2 ? 1 : 2; return f; } for (i = 0; i < h; i++) m |= f[i]; while (m && !(m & 0x80)) { m <<= 1; gs++; } gw = 0; while (m) { m <<= 1; gw++; } return f; }
/* how many letters of t go into that many pixels */
u8 w_fit(const char *t, u8 lv, u8 room) FAR { u8 n = 0, x = 0; for (; t[n]; n++) { if (lv) { glyph(t[n], lv); if (x + gw > room) break; x += gw + 1; } else { x += EXCH(t[n]) ? EXCHW(t[n]) : ADV + EXTRA(t + n); if (x > room + 1) break; } } return n; }
void w_draw(u16 x, u8 y, const char *t, u8 n, u8 lv, u8 c) FAR { static u8 g[8]; u8 i, h = lv == 2 ? 6 : FONTH; const u8 *f;
  if (lv == 2 && FONTH == 8) y++; for (; n; n--, t++) { if (!lv && !EXCH(*t)) { if (*t != ' ') g_bits(x, y, FONT + GLYPH(*t - 32), FONTH, c); x += ADV + EXTRA(t); continue; } f = glyph(*t, lv); if (*t != ' ') { for (i = 0; i < h; i++) g[i] = f[i] << gs; g_bits(x, y, g, h, c); } x += gw + 1; } }
/* A play's name t at x, y, in color c, 0 just to see. It returns the rows it takes: 1 if it goes into the beside pixels its figures leave, else 2, the figures then
   being for the second. There the name is whole on the first row if that is wide enough, else it goes on in the second. Should even that be too little, t loses
   its brackets, never a letter */
#define INDENT (WIDE ? 10 : 0)
u8 w_name(u16 x, u8 y, char *t, u8 beside, u8 full, u8 c) FAR { u8 lv, n, k;
  for (;;) { for (lv = 0; lv < 3; lv++) if (!t[n = w_fit(t, lv, beside)]) { if (c) w_draw(x, y, t, n, lv, c); return 1; }
    for (lv = 0; lv < 3; lv++) if (!t[n = w_fit(t, lv, full)]) { if (c) w_draw(x, y, t, n, lv, c); return 2; }
    for (lv = 0; lv < 3; lv++) { n = w_fit(t, lv, full); if (t[n - 1] == '(') n--; k = w_fit(t + n, lv, beside - INDENT); if (!t[n + k]) { if (c) { w_draw(x, y, t, n, lv, c); w_draw(x + INDENT, y + ROWH, t + n, k, lv, c); } return 2; } }
    for (n = k = 0; t[n]; n++) if (t[n] != '(' && t[n] != ')') t[k++] = t[n];
    if (k == n) {
#ifdef HOST
      cut++; printf("cut: %s\n", t);
#endif
      return 2; } t[k] = 0; } }
