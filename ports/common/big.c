/* The picture for the Genesis (320 across) and the Super NES (256), after MAGPIEdx: dark, ivory tiles, the panel at the right */
#include "app.h"
#include "big.h"
#include "screen.h"             /* SCRW, PANX: where the panel starts */
#define RACKY 206
extern const u8 font58[], font46[], fonttile[], fontpts[], fontrack[];
const u32 colors[4][16] = {
 {0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c},
 {0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0, 0},
 {0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c},
 {0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0, 0}};
static const u8 sqx[15] = {6,19,32,45,58,71,84,97,110,123,136,149,162,175,188};    /* squares 12 wide, 13 apart; from the top they start 2 lower */
static const u8 bg[5] = {C_EMPTY, C_DL, C_TL, C_DW, C_TW}, lab[5] = {0, C_DLL, C_TLL, C_DWL, C_TWL};
static u16 text(u16 x, u8 y, const char *s, u8 c) { while (*s) { if (*s != ' ' && x < SCRW - 4) g_bits(x, y, font58 + ((u16)(*s - 32) << 3), 8, c); s++; x += 5; } return x; }
/* a tile's points, 3 x 5, against its lower right corner */
static void digits(u16 x, u8 y, u8 p, u8 c) { if (p >= 10) { g_bits(x - 4, y, fontpts + 5, 5, c); p -= 10; } g_bits(x, y, fontpts + (u8)((p << 2) + p), 5, c); }
static void frame(u16 x, u8 y, u8 c) { g_fill(x, y, 12, 1, c); g_fill(x, y + 11, 12, 1, c); g_fill(x, y, 1, 12, c); g_fill(x + 11, y, 1, 12, c); }
void v_sq(u8 i) { u8 t = look(i), x = sqx[i & 15], y = sqx[i >> 4] + 2, b = bon[i], at_cur = (focus == F_BOARD || focus == F_RACK) && i == cur;
  if (t) { g_fill(x, y, 12, 12, kind == Q_LAST ? C_AMBER : C_IVORY); if (kind == Q_PEND) frame(x, y, C_BLUE); b = t & 31; b = (b << 3); g_bits(nopoints ? x + 3 : x + 1, nopoints ? y + 2 : y + 1, fonttile + b, 8, t & BLANK ? C_RED : C_INK); if (!nopoints) digits(x + 8, y + 6, t & BLANK ? 0 : points[t & 31], C_GRAY); }
  else { g_fill(x, y, 12, 12, bg[b]); if (b && !at_cur && !nolabels) { static const char *const nm[5] = {"", "DL", "TL", "DW", "TW"}; text(x + 2, y + 2, nm[b], lab[b]); } }
  if (at_cur) { u8 k = focus == F_RACK ? C_AMBER : C_BLUE; frame(x, y, k);
    if (!t) { static const u8 ra[7] = {0x20,0x30,0xF8,0xFC,0xF8,0x30,0x20}, da[7] = {0x38,0x38,0x38,0xFE,0x7C,0x38,0x10}; g_bits(down ? x + 2 : x + 3, down ? y + 3 : y + 2, down ? da : ra, 7, k); } }
}
void v_board(void) { u8 r, i; for (r = 0; r < 15; r++) { i = r << 4; do { v_sq(i); i++; } while ((i & 15) != 15); } }
void v_rack(void) { u8 i, x = 6, t, y; for (i = 0; i < 7; i++, x += 22) { g_fill(x, RACKY - 2, 21, 20, C_BG); t = slot[i]; y = RACKY; if ((focus == F_RACK || focus == F_SWAP) && i == sel) { y -= 2; g_fill(x, RACKY + 16, 20, 2, C_BLUE); }
    if (t == 255 || (slotused[i] && focus != F_SWAP)) { g_fill(x, RACKY, 20, 15, C_EMPTY); continue; }
    g_fill(x, y, 20, 17, focus == F_SWAP && slotused[i] ? C_AMBER : C_IVORY);
    if (t) { const u8 *f = fontrack + (((u16)t << 5) - ((u16)t << 2)); u8 a = nopoints ? x + 4 : x + 1; g_bits(a, y + 1 + nopoints, f, 14, C_INK); g_bits(a + 8, y + 1 + nopoints, f + 14, 14, C_INK); }
    if (!nopoints) digits(x + 16, y + 11, points[t], C_GRAY); } }

/* The message, in the corner under the panel. A line ends between words; only a word longer than a line is broken where the line is full. The letters are set closer if it
   takes more lines than there are or a word is broken; if one has to be, as little as the lines allow; and if that is not enough, every line is filled: rather a broken word than a lost one. With color 0 it is only laid out. Returns where it ends */
static u8 fill, broke; static u8 lines(const char *s, u8 lv, u8 c) { u8 y = PANH + 2, k, j, w; broke = 0; while (*s) { while (*s == ' ') s++; k = w_fit(s, lv, PANW - 4);
    if (!fill && s[k] && s[k] != ' ') { for (j = k; j && s[j] != ' '; j--) ; if (j) { w = w_fit(s + j + 1, lv, PANW - 4) + j + 1; if (!s[w]) k = j; else { for (; w > j && s[w] != ' '; w--) ; if (w > j) k = j; } } }
    if (s[k] && s[k] != ' ') broke = 1; if (c && y < 217) w_draw(PANX + 3, y, s, k, lv, c); s += k; y += 9; } return y; }
void v_msg(const char *from, u8 color) { static const u8 col[4] = {T_TEXT, T_GOOD, T_BAD, T_MUTED}; static char m[LINEN]; u8 i, lv = 0; for (i = 0; i < LINEN - 1 && from[i]; i++) m[i] = from[i]; m[i] = 0; g_fill(PANX, PANH, PANW, 224 - PANH, T_BG);
  fill = 0; for (; lv < 3 && (lines(m, lv, 0) > 225 || broke); lv++) ; if (lv == 3) { for (lv = 0; lv < 2 && lines(m, lv, 0) > 225; lv++) ; fill = lines(m, lv, 0) > 225; } msgend = lines(m, lv, col[color]); hintstale = 1; }
void v_all(void) { u8 i; msgend = PANH; hintstale = 1; g_fill(0, 0, SCRW, 224, C_BG); for (i = 0; i < 15; i++) { u8 n = i + 1, y = sqx[i] + 5; g_bits(sqx[i] + 4, 1, font46 + (((u16)('A' - 32 + i) << 2) + ((u16)('A' - 32 + i) << 1)), 6, C_GRAY); if (n >= 10) { g_fill(0, y, 1, 5, C_GRAY); n -= 10; } g_bits(i < 9 ? 1 : 2, y, fontpts + (u8)((n << 2) + n), 5, C_GRAY); } v_board(); v_rack(); v_side(); }
