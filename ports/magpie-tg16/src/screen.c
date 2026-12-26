/* The board, tiles, rack and words, drawn into the video RAM. 320 x 224: squares of 14 x 13, which a TV shows as 12 : 13; 256 x 224: squares of 12, shown as 13.7 : 12 */
#include "video.h"
extern const u8 pta[]; extern const u8 txn[], txnw[], txm[], txmw[], tlq[], tla[], tlb[], laba[], labb[], txa[], txaw[], txb[], txbw[], rk13[], pts[];
const Layout layouts[3] = {
  {320, 14, 10, 14, 13, 224, 14, 207, 17, 16, 138, 207, 9, tla, 11, 1, 9, 6, laba, 1, 7, 3, txa, txaw, 4, 91, txn, txnw},
  {256, 16, 14, 12, 12, 200, 16, 199, 17, 16, 138, 199, 9, tlb, 9, 1, 7, 5, labb, 1, 5, 2, txb, txbw, 4, 51, txm, txmw},
  {320, 14, 18, 11, 11, 184, 14, 207, 17, 16, 14, 190, 9, tlb, 9, 2, 0, 0, labb, 1, 5, 2, txa, txaw, 4, 131, txn, txnw}};
const Layout *L; u8 light;
#define RGB(r, g, b) ((g) << 6 | (r) << 3 | (b))
static const u16 pals[2][2][16] = {
 {{RGB(0,0,1), RGB(1,2,2), RGB(0,0,1), RGB(5,1,1), RGB(5,3,4), RGB(1,3,6), RGB(2,4,6), RGB(6,6,6), RGB(7,6,4), RGB(1,0,1), RGB(7,7,2), RGB(5,6,7), RGB(6,0,1), RGB(4,5,5), RGB(3,7,3), RGB(7,7,7)},
  {RGB(0,0,1), RGB(7,7,7), RGB(4,5,5), RGB(2,2,3), RGB(1,2,3), RGB(3,7,3), RGB(7,6,2), RGB(7,4,1), RGB(7,2,2), RGB(3,5,7), RGB(6,3,6)}},
 {{RGB(7,7,6), RGB(6,6,5), RGB(4,4,4), RGB(6,2,2), RGB(7,4,5), RGB(2,4,7), RGB(4,6,7), RGB(1,1,1), RGB(7,5,2), RGB(1,0,0), RGB(7,7,1), RGB(5,7,5), RGB(5,0,0), RGB(3,3,2), RGB(0,3,0), RGB(0,0,2)},
  {RGB(7,7,6), RGB(0,0,1), RGB(3,3,3), RGB(5,5,4), RGB(6,6,4), RGB(0,3,0), RGB(5,2,0), RGB(6,2,0), RGB(6,0,0), RGB(1,2,6), RGB(5,1,4)}}};
static const u16 glow[2][4] = {{RGB(3,7,3), RGB(2,5,2), RGB(1,3,2), RGB(2,5,2)}, {RGB(0,3,0), RGB(1,4,1), RGB(3,5,3), RGB(1,4,1)}};
void v_theme(void) { u8 p, i; for (p = 0; p < 2; p++) for (i = 0; i < 16; i++) vce_col(p << 4 | i, pals[light][p][i]); vce_col(256, pals[light][0][0]);
  /* the message's cells: palette 2, the first one but for its glow */
  for (i = 0; i < 16; i++) vce_col(32 | i, pals[light][0][i]); for (i = 0; i < 4; i++) pulse[i] = glow[light][i]; }      /* the border's color is number 256 */
#define TILE0 128       /* the first cell's: after a map of 64 x 32 */
void v_init(u8 which) { u8 x, y, w; u16 a; L = &layouts[which]; w = L->w >> 3; vdc_reg(5, 0x0008); vdc_reg(9, 0x10); vdc_reg(7, 0); vdc_reg(8, 0); vdc_reg(15, 0);
  for (y = 0; y < 28; y++) { a = (TILE0 + (u16)y * w) << 4; rowlo[y] = a; rowhi[y] = a >> 8; }
  if (which == 1) { vce_set(4); vdc_reg(10, 0x0202); vdc_reg(11, 0x041F); } else { vce_set(5); vdc_reg(10, 0x0502); vdc_reg(11, 0x0427); }
  vdc_reg(12, 0x1502); vdc_reg(13, 0x00DF); vdc_reg(14, 0x0003);
  v_theme(); g_fill(0, 0, L->w, 224, 0);
  for (y = 0; y < 28; y++) for (x = 0; x < w; x++) { a = TILE0 + (u16)y * w + x; if (x >= L->panx >> 3) a |= 0x1000; else if (x >= L->msgx >> 3 && (u8)(y - (L->msgy >> 3)) < 2) a |= 0x2000;   /* what is beside the 40 columns and under the 28 rows nobody sees: store.c */
    vdc_reg(0, (u16)y << 6 | x); vdc_reg(2, a); }
  vdc_reg(5, 0x0088); }
/* what stands at a coordinate: [ to ` are 10 to 15 in one */
u16 v_text(u16 x, u8 y, const char *s, u8 c) { while (*s) { u8 g = *s++ - 32; if (g) g_bits(x, y, L->tx + ((u16)g << 3), 8, c); x += L->txw[g]; } return x; }
u16 v_wid(const char *s) { u16 n = 0; while (*s) n += L->txw[*s++ - 32]; return n ? n - 1 : 0; }
void v_right(u16 x, u8 y, const char *s, u8 c) { v_text(x + 1 - v_wid(s), y, s, c); }
u16 v_fig(u16 x, u8 y, const char *s, u8 c) { while (*s) { u8 g = *s++; if (g == ' ') { x += 3; continue; } g -= 37; g_bits(x, y, L->nx + ((u16)g << 3), 7, c); x += L->nxw[g]; } return x; }
u16 v_figw(const char *s) { u16 n = 0; while (*s) { n += *s == ' ' ? 3 : L->nxw[*s - 37]; s++; } return n ? n - 1 : 0; }
void v_figr(u16 x, u8 y, const char *s, u8 c) { v_fig(x + 1 - v_figw(s), y, s, c); }
static const u8 value[27] = {0, 1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
static void points_at(u16 x, u8 y, u8 v, u8 c) { if (v == 10) { g_fill(x - 2, y, 1, 5, c); v = 0; } g_bits(x, y, (L->w == 320 ? pta : pts) + 5 * v, 5, c); }
static const char prem[8][9] = {"4..1...4", ".3...2..", "..3...1.", "1..3...1", "....3...", ".2...2..", "..1...1.", "4..1...3"};
static const u8 arrows[2][9] = {{0x00, 0x10, 0x18, 0xFC, 0xFE, 0xFC, 0x18, 0x10, 0x00}, {0x38, 0x38, 0x38, 0x38, 0xFE, 0x7C, 0x38, 0x10, 0x00}};
void v_square(u8 r, u8 c, u8 t, u8 kind, u8 arrow) { u16 x = L->bx + c * L->sw; u8 y = L->by + r * L->sh, p, f, w = L->sw - 1, h = L->sh - 1;
  if (t) { p = t & 0x1F; f = kind == Q_SIMP ? C_COORD : kind == Q_LASTP ? C_LAST : kind == Q_PENDP ? C_PEND : C_FACE; g_fill(x, y, w, h, f); f = kind == Q_SIMP && light ? t & BLANK ? C_DW : C_PAGE : t & BLANK ? C_RED : C_INK; g_bits(x + L->tlx, y + 1, L->ptx && L->w == 256 && value[p] == 10 ? tlq + (p == 26 ? 9 : 0) : L->tl + p * L->tlh, L->tlh, f); if (L->ptx) points_at(x + L->ptx, y + L->pty, t & BLANK ? 0 : value[p], f); return; }
  p = prem[r > 7 ? 14 - r : r][c > 7 ? 14 - c : c]; p = p == '.' ? 0 : p - '0'; f = p == 4 ? C_TW : p == 3 ? C_DW : p == 2 ? C_TL : p == 1 ? C_DL : C_EMPTY; g_fill(x, y, w, h, f);
  if (arrow) { g_fill(x, y, w, 1, C_CUR); g_fill(x, y + h - 1, w, 1, C_CUR); g_fill(x, y, 1, h, C_CUR); g_fill(x + w - 1, y, 1, h, C_CUR); g_bits(x + (w - 7) / 2, y + (h - 9 + 1) / 2, arrows[arrow - 1], 9, C_CUR); return; }
  if (p) { static const u8 lab[5] = {0, 1, 0, 1, 0}; g_bits(x + L->labt, y + L->laby, L->lab + 7 * lab[p], 7, C_LAB); g_bits(x + L->labl, y + L->laby, L->lab + (p > 2 ? 14 : 21), 7, C_LAB); } }
void v_coords(void) { u8 i; static char s[3], d[3]; g_fill(L->bx - 1, L->by - 1, L->sw * 15 + 1, L->sh * 15 + 1, C_GRID); for (i = 0; i < 15; i++) { s[0] = 'A' + i; v_text(L->bx + i * L->sw + (L->sw - v_wid(s)) / 2, L->by - 9, s, C_COORD); d[0] = i < 9 ? '1' + i : ';'; d[1] = i < 9 ? 0 : '1' + i - 10; v_figr(L->bx - 3, L->by + i * L->sh + (L->sh - 7) / 2, d, C_COORD); } }
void v_racktile(u8 i, u8 t, u8 mark) { u16 x = L->rackx + i * L->rw; u8 p = t & 0x1F, w = L->rw - 1; if (t == 255) { g_fill(x, L->racky, w, L->rh, C_EMPTY); return; } g_fill(x, L->racky, w, L->rh, mark ? C_LAST : C_FACE); if (t) g_bits(x + 1, L->racky + 1, rk13 + 13 * p, 13, C_INK); if (t) points_at(x + w - 4, L->racky + L->rh - 6, value[p], C_INK); else points_at(x + w - 4, L->racky + L->rh - 6, 0, C_RED); }
