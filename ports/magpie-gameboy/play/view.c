/* the Game Boy's screen. Board: one background tile a square. Panel, message and rack: a bitmap of 135 tiles kept in cartridge RAM bank 2.
   Color numbers: 0 darkest .. 3 lightest in the dark colors; the light ones turn the palette round */
#include "../../common/app.h"
#include "../../common/sim.h"
#include "../../common/big.h"
#include "screen.h"
#include <gb/cgb.h>
#include <string.h>
extern const u8 font55[], fontpts[], fontrack11[], font46[];
void keep_clock(void); u8 keep_load(void);       /* save.c */
#define CANVAS ((u8 *)0xA000)
#define NCELL 135               /* 0..74 panel 5 a row, 75..94 the message line, 95..134 the rack, 20 a row */
#define T_LET 135               /* 26 letters, 26 blanks, 52 the same for the last play, 7 for tiles being laid, 10 squares: 256 in all */
#define T_PENDG 239
#define T_SQ 246
static u8 dirty[NCELL], anydirty; static u8 cgb; volatile u8 busy; static u8 bt; static u8 npend, pendt[7];
static const u8 mk[8] = {0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01};
static u8 cell(u8 x, u8 y) { x >>= 3; if (y < 120) { y >>= 3; return (y << 2) + y + (x - 15); } if (y < 128) return 75 + x; return (y < 136 ? 95 : 115) + x; }
/* one color of the four */
static void fill4(u8 x, u8 y, u8 w, u8 h, u8 c) { u8 k, n, m, a, i, r, e = x + w; u8 *p; if (!w || !h) return; rRAMB = 2; anydirty = 1;
  while (h) { r = y & 7; n = 8 - r; if (n > h) n = h; for (a = x; a < e; a = (a | 7) + 1) { k = cell(a, y); dirty[k] = 1; p = CANVAS + ((u16)k << 4) + (r << 1); m = mk[a & 7]; if ((e & 7) && (a & 0xF8) == (e & 0xF8)) m &= ~mk[e & 7];
      for (i = n; i; i--) { if (c & 1) *p |= m; else *p &= ~m; p++; if (c & 2) *p |= m; else *p &= ~m; p++; } if (a >= 248) break; } y += n; h -= n; } rRAMB = 0; }
static void bits4(u8 x, u8 y, const u8 *f, u8 h, u8 c) { static u8 buf[14]; u8 s = x & 7, k, k2, m, m2, *p, *q; memcpy(buf, f, h); f = buf; rRAMB = 2; anydirty = 1; k = 255; for (; h; h--, y++) { m = *f++; if (k == 255 || !(y & 7)) { k = cell(x, y); dirty[k] = 1; k2 = k + 1; if (s && x < 152) dirty[k2] = 1; p = CANVAS + ((u16)k << 4) + ((y & 7) << 1); q = p + 16; } if (!m) { p += 2; q += 2; continue; }
    m2 = s ? m << (8 - s) : 0; m >>= s; if (c & 1) { *p++ |= m; if (m2) *q |= m2; q++; } else { *p++ &= ~m; if (m2) *q &= ~m2; q++; } if (c & 2) { *p++ |= m; if (m2) *q |= m2; q++; } else { *p++ &= ~m; if (m2) *q &= ~m2; q++; } } rRAMB = 0; }
/* the panel's colors */
static const u8 tc[16] = {0, 0, 1, 3, 2, 3, 1, 3, 3, 3, 2, 3, 3, 3, 0, 0};
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) BANKED { fill4((u8)x, y, (u8)w, h, tc[c]); }
void g_bits(u16 x, u8 y, const u8 *f, u8 h, u8 c) BANKED { bits4((u8)x, y, f, h, tc[c]); }

/* ---- board tiles */
static u8 tb[16];
static void tile(u8 n, u8 face, u8 ink, const u8 *g, u8 blank) { u8 i, m, r; for (i = 0; i < 8; i++) { m = i < 7 ? 0xFE : 0; r = i < 7 ? g[i] & 0xFE : 0; if (blank && i == 6) r = 0x7C; tb[i << 1] = (face & 1 ? m & ~r : 0) | (ink & 1 ? r : 0); tb[(i << 1) + 1] = (face & 2 ? m & ~r : 0) | (ink & 2 ? r : 0); } set_bkg_data(n, 1, tb); }
static const u8 *lg(u8 t) { static u8 g[7]; const u8 *f = font55 + ((t << 2) + t); u8 i; for (i = 0; i < 5; i++) g[i + 1] = f[i] >> 1; g[0] = g[6] = 0; return g; }
static const u8 none[7] = {0};
/* squares: plain, DL, TL, DW, TW; without labels the gray machine tells them by pattern */
static const u8 lab[5][7] = {{0}, {0, 0xC8, 0xA8, 0xA8, 0xA8, 0xCE, 0}, {0, 0xE8, 0x48, 0x48, 0x48, 0x4E, 0}, {0, 0xCA, 0xAA, 0xAE, 0xAE, 0xCA, 0}, {0, 0xEA, 0x4A, 0x4E, 0x4E, 0x4A, 0}};
static const u8 pat[5][7] = {{0}, {0, 0, 0x10, 0x38, 0x10, 0, 0}, {0, 0x44, 0x28, 0x10, 0x28, 0x44, 0}, {0, 0x7C, 0x44, 0x44, 0x44, 0x7C, 0}, {0, 0x7C, 0x7C, 0x7C, 0x7C, 0x7C, 0}};
static void squares(void) { u8 i; for (i = 0; i < 5; i++) { tile(T_SQ + i, 1, i >= 3 ? 3 : 2, lab[i], 0); tile(T_SQ + 5 + i, 1, i >= 3 ? 3 : 2, cgb ? none : pat[i], 0); } }
static const u8 bonk[5] = {0, 4, 3, 2, 1};
static void at_cell(u8 x, u8 y, u8 t, u8 pal) { set_bkg_tile_xy(x, y, t); if (cgb) { VBK_REG = 1; set_bkg_tile_xy(x, y, pal); VBK_REG = 0; } }
static void cursor(void) { u8 on = focus == F_BOARD || focus == F_RACK; if (on) { move_sprite(0, ((cur & 15) << 3) + 8, ((cur >> 4) << 3) + 16); set_sprite_tile(0, look(cur) ? 0 : down ? 2 : 1); set_sprite_prop(0, focus == F_RACK ? (cgb ? 1 : 0) : 0); } else move_sprite(0, 0, 0); }
void v_sq(u8 i) BANKED { u8 t = look(i), n, p, b, x = i & 15, y = i >> 4; if (t) { n = (t & 31) - 1; b = t & BLANK ? 26 : 0; if (kind == Q_PEND) { for (p = 0; p < 7; p++) if (pendt[p] == i) break; if (p == 7) { p = npend; npend = npend == 6 ? 0 : npend + 1; pendt[p] = i; } tile(T_PENDG + p, cgb ? 3 : 1, cgb ? 0 : 3, lg(t & 31), t & BLANK); n = T_PENDG + p; p = 7; } else if (kind == Q_LAST) { n += T_LET + 52 + b; p = 6; } else { n += T_LET + b; p = 5; } }
  else { b = bon[i]; n = T_SQ + b + (nolabels ? 5 : 0); p = bonk[b]; } at_cell(x, y, n, p); if (i == cur) cursor(); }
void v_board(void) BANKED { u8 r, i; for (r = 0; r < 15; r++) { i = r << 4; do { v_sq(i); i++; } while ((i & 15) != 15); } cursor(); }
void v_rack(void) BANKED { u8 i, x = 1, t, y, l, m, f, k; for (i = 0; i < 7; i++, x += 17) { t = slot[i]; l = (focus == F_RACK || focus == F_SWAP) && i == sel; fill4(x, 128, 16, 16, 0); if (t == 255 || (slotused[i] && focus != F_SWAP)) { fill4(x, 130, 16, 13, cgb ? 2 : 1); if (l) fill4(x, 143, 16, 1, 3); continue; }
    m = focus == F_SWAP && slotused[i]; f = m ? 1 : 3; k = m ? 3 : 0; y = l ? 128 : 129; fill4(x, y, 16, 14, f); if (l) fill4(x, 143, 16, 1, 3); if (t) { const u8 *g = fontrack11 + (((u16)t << 4) + ((u16)t << 2) + ((u16)t << 1)); bits4(x + 1 + (nopoints << 1), y + 1, g, 11, k); bits4(x + 9 + (nopoints << 1), y + 1, g + 11, 11, k); } if (!nopoints) { u8 q = points[t]; k = m ? 3 : 1; if (q >= 10) { bits4(x + 8, y + 8, fontpts + 5, 5, k); q -= 10; } bits4(x + 12, y + 8, fontpts + (u8)((q << 2) + q), 5, k); } } cursor(); }
void v_msgs(const char *s, u8 color) BANKED { u8 x = 1; color; fill4(0, 120, 160, 8, 0); fill4(120, 128, 40, 16, 0); while (*s && x < 156) { if (*s != ' ') bits4(x, 121, font46 + GLYPH(*s - 32), 6, color == 3 ? 2 : 3); x += 4 + EXTRA(s); s++; } }

static void flush(void) { static u8 k; u8 n, room = cgb ? 12 : 8; if (!anydirty) return; for (n = 0; n < NCELL; n++) { if (dirty[k]) { rRAMB = 2; memcpy(tb, CANVAS + ((u16)k << 4), 16); rRAMB = 0; dirty[k] = 0; set_bkg_data(k, 1, tb); if (!--room) return; } k = k == NCELL - 1 ? 0 : k + 1; } anydirty = 0; }
static volatile u8 taps, pad;  /* by the interrupt: any button since v_busy(1), and the pad now */
static u8 keys(u8 j) { u8 k = 0; if (j & J_UP) k |= K_U; if (j & J_DOWN) k |= K_D; if (j & J_LEFT) k |= K_L; if (j & J_RIGHT) k |= K_R; if (j & J_A) k |= K_A; if (j & J_B) k |= K_B; if (j & J_SELECT) k |= K_C; if (j & J_START) k |= K_S; return k; }
/* what the program waits for, it waits for with the cartridge's RAM shut: then the power may go off and nothing can write there. The interrupts do not use it */
u8 v_pad(void) BANKED { keep_clock(); DISABLE_RAM; vsync(); ENABLE_RAM; flush(); if (anydirty) flush(); return keys(pad); } u8 v_held(void) BANKED { return taps ? keys(taps) : 0; }
void v_work(void) BANKED {}
void v_busy(u8 on) BANKED { if (on) taps = 0; while (on && anydirty) v_pad(); bt = 0; busy = on; if (!on) { move_sprite(1, 0, 0); move_sprite(2, 0, 0); move_sprite(3, 0, 0); } }
static u16 rgb(u32 c) { return RGB8((u8)(c >> 16), (u8)(c >> 8), (u8)c); }
static const u32 pals[2][32] = {{0x14161b, 0x303644, 0xa3a9b7, 0xffffff, 0x14161b, 0x9e303c, 0xffc0c0, 0xffd8d8, 0x14161b, 0x7a3f70, 0xf4c0dc, 0xffe0f0, 0x14161b, 0x2c56b0, 0xb8d0ff, 0xe0ecff, 0x14161b, 0x1f6c7c, 0xa8e4f4, 0xe0faff, 0x14161b, 0xc01818, 0x303644, 0xf4e8cc, 0x14161b, 0xb41010, 0x806020, 0xf8c850, 0x103878, 0xb41010, 0x806020, 0xa8ccff},
 {0xffffff, 0xcdd2de, 0x5b6270, 0x14161b, 0xffffff, 0xf49c9c, 0x8f2424, 0x701010, 0xffffff, 0xf4bcd8, 0x7a2e4c, 0x601838, 0xffffff, 0x9cbcf8, 0x1f4a88, 0x103060, 0xffffff, 0xa8e0ec, 0x1f5368, 0x0c3c50, 0x14161b, 0xc01818, 0xcdd2de, 0xecd090, 0x14161b, 0xb41010, 0x806020, 0xf8a820, 0x103878, 0xb41010, 0x806020, 0x90bcf8}};
/* the rack is drawn with 0 for ink and 3 for the face, so on a color machine it takes the tiles' palette */
void v_theme(void) BANKED { static u16 p[32]; u8 i; if (cgb) { for (i = 0; i < 32; i++) p[i] = rgb(pals[light][i]); vsync(); set_bkg_palette(0, 8, p); p[0] = p[4] = 0; p[1] = rgb(light ? 0x1f5fbf : 0x6fa8ff); p[2] = p[1]; p[3] = p[1]; p[5] = p[6] = p[7] = rgb(light ? 0xd07000 : 0xffc030); set_sprite_palette(0, 2, p); } else { BGP_REG = light ? 0xE4 : 0x1B; OBP0_REG = light ? 0xFC : 0x03; } }
/* the thinking dots, from the interrupt */
static void vbl(void) NONBANKED { pad = joypad(); taps |= pad; if (busy) { bt++; { u8 d = (bt >> 3) & 3; shadow_OAM[1].y = d > 0 ? 136 : 0; shadow_OAM[1].x = 86; shadow_OAM[2].y = d > 1 ? 136 : 0; shadow_OAM[2].x = 91; shadow_OAM[3].y = d > 2 ? 136 : 0; shadow_OAM[3].x = 96; } } }
void v_all(void) BANKED { u8 i, j; cgb = _cpu == CGB_TYPE; for (j = 0; j < 18; j++) for (i = 0; i < 20; i++) { if (j < 15) { if (i >= 15) at_cell(i, j, cell(i << 3, j << 3), 0); } else at_cell(i, j, cell(i << 3, j << 3), j > 15 && cgb && i < 15 ? 5 : 0); }
  fill4(0, 128, 160, 16, 0); v_rack(); v_board(); v_side(); }

/* the board aside, for the simulation: the views in WRAM, the cross sets in the cartridge's bank 0; bank 3 takes both */
static void across(u8 *a, const u8 *b, u8 to, u8 from) { static u8 t[128]; u8 i; for (i = 0; i < 16; i++) { rRAMB = from; memcpy(t, b, 128); rRAMB = to; memcpy(a, t, 128); a += 128; b += 128; } rRAMB = 0; }
void board_stash(u8 save) BANKED { static u8 on; if (save) { across((u8 *)0xA800, (const u8 *)crs, 3, 0); rRAMB = 3; memcpy((u8 *)0xA000, let, 512); memcpy((u8 *)0xA200, csc, 512); rRAMB = 0; on = onboard; } else { across((u8 *)crs, (const u8 *)0xA800, 0, 3); rRAMB = 3; memcpy(let, (const u8 *)0xA000, 512); memcpy(csc, (const u8 *)0xA200, 512); rRAMB = 0; onboard = on; } }
u16 v_ticks(void) BANKED { return sys_time; }
static const u8 curs[3][16] = {{0xFE,0xFE,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0xFE,0xFE,0,0}, {0xFE,0xFE,0x82,0x82,0x92,0x92,0xBA,0xBA,0x92,0x92,0x82,0x82,0xFE,0xFE,0,0}, {0xFE,0xFE,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0x82,0xFE,0xFE,0,0}}; 
static const u8 arr[2][7] = {{0xFE,0x92,0x8A,0xFE,0x8A,0x92,0xFE}, {0xFE,0x92,0x92,0xD6,0xBA,0x92,0xFE}}; static const u8 dot[16] = {0x60,0x60,0xF0,0xF0,0xF0,0xF0,0x60,0x60};
void v_start(void) BANKED { u8 i, j; cgb = _cpu == CGB_TYPE; light = !cgb; keep_load();
  DISPLAY_OFF; for (i = 1; i < 27; i++) { const u8 *g = lg(i); tile(T_LET - 1 + i, 3, 0, g, 0); tile(T_LET + 25 + i, 3, cgb ? 1 : 0, g, !cgb); tile(T_LET + 51 + i, cgb ? 3 : 2, 0, g, 0); tile(T_LET + 77 + i, cgb ? 3 : 2, cgb ? 1 : 0, g, !cgb); } squares();
  set_sprite_data(0, 1, curs[0]); for (j = 0; j < 2; j++) { for (i = 0; i < 7; i++) tb[i << 1] = tb[(i << 1) + 1] = arr[j][i]; tb[14] = tb[15] = 0; set_sprite_data(1 + j, 1, tb); } set_sprite_data(3, 1, dot); for (i = 1; i < 4; i++) { set_sprite_tile(i, 3); set_sprite_prop(i, 0); move_sprite(i, 0, 0); }
  CRITICAL { add_VBL(vbl); } SHOW_BKG; SHOW_SPRITES; SPRITES_8x8; DISPLAY_ON; v_theme(); }
