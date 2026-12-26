/* The Neo Geo's screen behind screen/vid.h: 380 sprites, 96 on a line, and no picture in memory. Letters lie in the ROM by threes and twos (tools/mkgfx.py), a tile of the board is one sprite, the empty board and the panel are 20
   columns. A new sprite gets its tile and place while its height is 0, so it is not seen; what the heights are to be stands in tall[], and n_flush() writes all of them while no picture is sent. So a row of the panel goes over
   to its new text at once, and nothing flickers. Of two sprites the one with the higher number is on top: the bars that lie under a text have numbers of their own, UNDER */
#include "app.h"
#include "neo.h"
#include "heat.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "pad.h"
#define GFX_PALS
#include "gfx.h"
#define L vid.l
#define VA (*(volatile u16 *)0x3C0000)
#define VD (*(volatile u16 *)0x3C0002)
#define VM (*(volatile u16 *)0x3C0004)
#define NOP __asm__ volatile("nop\n\tnop")
#define S_BG 1
#define UNDER 21
#define OVER 63
#define LAST 380
volatile u32 frames, tick60; volatile u8 busy; static u16 frac, step; static u8 whole_;
Vid vid; u16 vid_epoch; void (*vid_touch)(void); u8 d_opt, d_heat;
u16 zover, zearly; static u16 nxt[LAST + 1], tall[LAST + 1], ready[2], given[2], nready, *own, stray, slots[240], racks[7]; static u8 changed, cleared;
/* ---- sprites ---- */
static void give(u16 n) { u8 k = n >= OVER; tall[n] = 0; nxt[n] = given[k]; given[k] = n; }
void n_free(u16 *c) { u16 n = *c, m; if (!n) return; changed = 1; do { m = nxt[n]; give(n); n = m; } while (n); *c = 0; }
void n_own(u16 *c) { n_free(c); own = c; }
/* the heights, 380 words, within the 40 lines between two pictures: some 11,000 of their 30,000 clocks */
void n_flush(void) { u32 f; u16 n, m, i; const u16 *p; u8 k; if (!changed) return; f = frames; while (frames == f) ; VM = 1; VA = 0x8200 + UNDER; p = tall + UNDER; i = LAST - UNDER; do VD = *p++; while (i--); 
  for (k = 0; k < 2; k++) { for (n = given[k]; n; n = m) { m = nxt[n]; nxt[n] = ready[k]; ready[k] = n; if (k) nready++; } given[k] = 0; } changed = cleared = 0; }
void n_clear(void) { u16 n; for (n = 0; n < 240; n++) slots[n] = 0; for (n = 0; n < 7; n++) racks[n] = 0; ready[0] = ready[1] = given[0] = given[1] = nready = 0; stray = 0; own = &stray; for (n = UNDER; n <= LAST; n++) give(n); changed = cleared = 1; }
u16 n_room(void) { u16 n, k = nready; for (n = given[1]; n; n = nxt[n]) k++; return k; }
static void lay(u16 t, u8 pal, u16 x, u16 y, u8 under) { u8 k = !under; u16 n = ready[k]; volatile u16 *a = (volatile u16 *)0x3C0000; if (!n) { if (given[k]) { if (!cleared) zearly++; panel_yield(); n_flush(); n = ready[k]; } if (!n) { zover++; return; } } ready[k] = nxt[n]; if (k) nready--; nxt[n] = *own; *own = n;
  a[2] = 1; a[0] = n << 6; NOP; a[1] = t; NOP; a[1] = (u16)pal << 8; NOP; a[0] = 0x8400 + n; NOP; a[1] = x << 7; NOP; tall[n] = (u16)(496 - y) << 7 | 1; changed = 1; }
void n_sprite(u16 t, u8 pal, u16 x, u16 y) { lay(t, pal, x, y, 0); }
/* ---- bars and texts ---- */
/* the background has the panel's color already */
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { u16 k, r, v; if (c == T_BG || c == T_PANEL) return; for (; h; h -= r, y += r) { r = h > 16 ? 16 : h; for (v = 0; v < w; v += k) { k = w - v > 16 ? 16 : w - v; lay(TB_FILL + ((r - 1) << 4) + k - 1, P_TEXT + c, x + v, y, c == T_SEL); } } }
/* a letter as the tables of three have it: space and A to Z 0 to 26; space, figures and . - + % : 0 to 15; 255 not in it */
static u8 abc(u8 a) { return a == ' ' ? 0 : (u8)(a - 'A') < 26 ? a - 'A' + 1 : 255; }
static u8 num(u8 a) { return a == ' ' ? 0 : (u8)(a - '0') < 10 ? a - '0' + 1 : a == '.' ? 11 : a == '-' ? 12 : a == '+' ? 13 : a == '%' ? 14 : a == ':' ? 15 : 255; }
#define TWO(tb, a, b) ((tb) + (u16)al[a] * NAL + al[b])
void n_cells(u16 x, u16 y, const char *s, u8 n, u8 c) { u8 a, b, d, k, i, j, m, p = P_TEXT + c; const u8 *w = advs[0]; for (;;) { while (n && *s == ' ') { s++; n--; x += 5; } if (!n) return; a = *s; b = n > 1 ? s[1] : ' '; d = n > 2 ? s[2] : ' '; k = w[a] + w[b];
    if (k + lends[0][d] <= 16) { i = abc(a); j = abc(b); m = abc(d); if (i != 255 && j != 255 && m != 255) { lay(TB_ABC + (u16)i * 729 + (u16)j * 27 + m, p, x, y, 0); goto three; } i = num(a); j = num(b); m = num(d); if (i != 255 && j != 255 && m != 255) { lay(TB_NUM + ((u16)i << 8 | j << 4 | m), p, x, y, 0); three: if (n < 4) return; x += k + w[d]; s += 3; n -= 3; continue; } }
    lay(TWO(TB_PAIR, a, b), p, x, y, 0); if (n < 3) return; x += k; s += 2; n -= 2; } }
void n_close(u16 x, u16 y, const char *s, u8 n, u8 c, u8 f, u8 sp) { const u8 *w = wids[f]; u16 t = !f ? TB_P1 : f == 1 ? TB_P2 : TB_P3; u8 a; while (n) { a = *s++; n--; if (a == ' ') { x += sp; continue; } if (n && *s != ' ') { lay(TWO(t, a, (u8)*s), P_TEXT + c, x, y, 0); x += w[a] + w[(u8)*s++] + 2; n--; } else { lay(TWO(t, a, ' '), P_TEXT + c, x, y, 0); x += w[a] + 1; } } }
void n_exch(u16 x, u16 y, u8 small, u8 c) { u16 t = TB_EXCH + 2 * small; lay(t, P_TEXT + c, x, y, 0); lay(t + 1, P_TEXT + c, x + 8, y, 0); }
void n_bold(u16 x, u16 y, const char *s, u8 n, u8 c, u8 close) { u16 t = close ? TB_B1 : TB_B0; const u8 *w = close ? wids[3] : advs[1]; u8 a, b; while (n) { a = s[0]; b = n > 1 ? s[1] : 0; lay(t + (u16)(a - 'A') * 27 + (b ? b - 'A' + 1 : 0), P_TEXT + c, x, y, 0); if (!b) return; x += w[a] + w[b] + 2 * close; s += 2; n -= 2; } }
void n_sign(u16 x, u16 y, u8 k) { lay(TB_SIGN + k, P_SIGN, x, y, 0); }
void n_heatscale(u16 x, u16 y, u16 w) { u16 t, k; if (w > 96) w = 96; if (w < 12) return; t = TB_SCALE + (w - 12) * 6; for (k = 0; k < w; k += 16) lay(t++, P_SCALE, x + k, y, 0); }
/* ---- the board and the rack ---- */
void d_square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags) { u16 x = L->bx + (u16)col * L->sw, y = L->by + (u16)row * L->sh; u8 m = vid.mode; n_own(&slots[row << 4 | col]);
  if (tile) { u8 b = !(tile & BLANK) ? 0 : d_opt & D_LOWER ? 2 : 1; lay(TB_TILE(m) + (d_opt & D_NOPOINTS || kind == Q_SIM ? 78 : 0) + b * 26 + (tile & 31) - 1, P_TILE + (kind - 1) * 2 + (b != 0), x, y, 0); }
  else if (flags & D_CUR) lay(TB_CUR(m) + (flags & D_DOWN ? 2 : 1), P_CUR + bonus, x, y, 0);
  else if (d_heat && d_heat <= HEATS) lay(TB_HEAT(m) + (d_opt & D_NOLABELS ? 0 : bonus), P_HEAT + d_heat - 1, x, y, 0); }
/* a tile is two sprites side by side, or one for the narrow rack, and two high; raised with a line under it when it is picked */
void d_rack(u8 i, u8 tile, u8 flags) { u16 x = L->rx + (u16)i * L->rp, y = L->ry - 2, t; u8 r, c, pal = P_RACK + (flags & R_MARK ? 1 : 0); n_own(&racks[i]); t = TB_RACK(vid.mode) + (((d_opt & D_NOPOINTS ? 56 : 0) + (flags & R_SEL && tile != 255 ? 28 : 0) + (tile == 255 ? 0 : tile ? tile : 27)) << 2); for (r = 0; r < 2; r++) for (c = 0; c < 2; c++, t++) if (!c || L->rw > 16) lay(t, pal, x + (c << 4), y + (r << 4), 0); }
void d_rack_none(u8 i) { n_free(&racks[i]); }
/* ---- the mode ---- */
/* the empty board and the panel: what is under everything */
static void ground(void) { u8 i, j; u16 t = TB_BG(vid.mode) + (d_opt & D_NOLABELS ? 280 : 0), k; for (i = 0; i < 20; i++) { k = t + i; VM = 1; VA = (S_BG + i) << 6; NOP; for (j = 0; j < 14; j++) { VD = k; k += 20; NOP; VD = 1 << 8; NOP; } VM = 0x200; VA = 0x8200 + S_BG + i; NOP; VD = 496 << 7 | 14; NOP; VD = (u16)i << 11; NOP; NOP; } }
void d_coords(void) { n_flush(); ground(); }
void vid_theme(u8 light) { u16 i; const u16 *p = pals[light != 0][0]; volatile u16 *q = (volatile u16 *)0x400000; u32 f = frames; vid.light = light != 0; vid_epoch++; while (frames == f) ; for (i = 0; i < NPAL * 16; i++) *q++ = *p++; *(volatile u16 *)0x401FFE = backs[vid.light]; }
u16 vid_detect(void) { vid.card = CARD_VGA; return vid.modes = 3; } u8 vid_best(void) { return 0; } void vid_leave(void) { } u16 vid_linear(void) { return 1; }
u8 vid_set(u8 m) { if (m >= NMODES) return 0; vid.mode = m; vid.bpp = 8; vid.l = &layouts[m]; return 1; }
void vid_flush(void) { n_flush(); }
/* ---- the frame: start.s calls this from the interrupt; it must not touch the video memory ---- */
/* It tells the system ROM what we are doing: 1 title, 2 a game. In a game a coin only counts as a credit, and SELECT does not change the slot (wiki, BIOS_RAM_locations and DEMO_END_subroutine); on the title a coin starts the title anew */
#define BIOS_PAD (*(volatile u8 *)0x10FD96)
#define BIOS_START (*(volatile u8 *)0x10FDAC)
#define BIOS_MVS (*(volatile u8 *)0x10FD82)
#define BIOS_USER_MODE (*(volatile u8 *)0x10FDAF)
#define BIOS_PLAYER1 (*(volatile u8 *)0x10FDB6)
static u16 ring[32]; static volatile u8 rin, rout; static u16 last;
u16 pad_next(u16 *b) { if (rin == rout) return 0; *b = ring[rout & 31]; rout++; return 1; }
void vframe(void) { static u8 beat, side_; u16 a = BIOS_PAD | (u16)(BIOS_START & 1) << 8; u32 f = (u32)frac + step; tick60 += f >> 16; frac = (u16)f; if (!(BIOS_MVS & 0x80)) a |= (u16)(BIOS_START & 2) << 8; if (side == P_TITLE) BIOS_USER_MODE = 1; else { BIOS_USER_MODE = 2; BIOS_PLAYER1 = 1; }
  if (whole_) tick60++; if (a != last) { last = a; if ((u8)(rin - rout) < 32) { ring[rin & 31] = a; rin++; } else ring[(rin - 1) & 31] = a; }
  { volatile u16 *q = (volatile u16 *)0x400000 + ((P_TEXT + T_WAIT) << 4) + 1; if (busy) { beat++; *q = pals[vid.light][P_TEXT + (beat & 32 ? T_LINE : T_MUTED)][1]; side_ = 1; } else if (side_) { side_ = beat = 0; *q = pals[vid.light][P_TEXT + T_MUTED][1]; } } }
u16 v_ticks(void) { return (u16)tick60; } u32 now_ms(void) { u32 t = tick60; return t * 16 + t * 2 / 3; }
/* a frame in 60ths of a second, times 65,536: the clocks run right on every machine. 59.599 frames a second (AES), 59.186 (MVS), 50.429 (a PAL AES, which the video chip tells: wiki, Framerate and Memory_mapped_registers) */
void screen_start(void) { u16 i; u32 s = *(volatile u16 *)0x3C0006 & 8 ? 77973 : BIOS_MVS & 0x80 ? 66438 : 65977; whole_ = s >> 16; step = (u16)s; VM = 1; *(volatile u16 *)0x3C0006 = 0; VA = 0x7000; NOP; for (i = 0; i < 0x500; i++) { VD = 0; NOP; } NOP; VA = 0; NOP; for (i = 0; i < 0x6000; i++) { VD = 0; NOP; } NOP; VA = 0x8000; NOP; for (i = 0; i < 0x200; i++) { VD = 0x0FFF; NOP; } NOP; VA = 0x8200; NOP; for (i = 0; i < 0x400; i++) { VD = 0; NOP; } n_clear(); }
