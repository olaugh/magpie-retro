/* The Neo Geo: a screen of sprites, the pad, the frame. There is no picture in memory: letters lie in the ROM by threes and twos (tools/mkgfx.py), a tile of the board is one sprite, the empty board and the panel are 20 columns */
#include "app.h"
#include "big.h"
#include "screen.h"
#include "neo.h"
#include "keep.h"
#include "words.h"
#define GFX_PALS
#include "gfx.h"
#define VA (*(volatile u16 *)0x3C0000)
#define VD (*(volatile u16 *)0x3C0002)
#define VM (*(volatile u16 *)0x3C0004)
#define BIOS_PAD (*(volatile u8 *)0x10FD96)
#define BIOS_START (*(volatile u8 *)0x10FDAC)
#define BIOS_MVS (*(volatile u8 *)0x10FD82)
volatile u32 frames; volatile u8 pad, taps, busy; static volatile u32 sixtieths = 0; static u32 step; u8 bram[BRAMSIZE + 4] __attribute__((section(".bss.keep"), aligned(2)));
u16 zover;      /* sprites there was no room for: must stay 0 */
/*             first max */
#define S_BG 1
#define S_TILE 21
#define NTILE 107
#define S_CUR 128
Zone zrack = {129, 14}, zmsg = {143, 28}, zhint = {171, 24}, zpanel = {195, 173}, zclock = {368, 13}, *zone = &zpanel;
#define NOP __asm__ volatile("nop\n\tnop")
/* one sprite, h tiles of 16 high, one or two */
static void sprite(u16 n, u16 t, u8 pal, u16 x, u16 y, u8 h, u16 t2) { volatile u16 *a = (volatile u16 *)0x3C0000; u16 at = (u16)pal << 8; a[2] = 1; a[0] = n << 6; NOP; a[1] = t; NOP; a[1] = at; if (h > 1) { NOP; a[1] = t2; NOP; a[1] = at; } NOP; a[2] = 0x200; a[0] = 0x8000 + n; NOP; a[1] = 0x0FFF; NOP; a[1] = (u16)(496 - y) << 7 | h; NOP; a[1] = x << 7; NOP; NOP; }
static void hide(u16 n) { VA = 0x8200 + n; NOP; VD = 0; NOP; NOP; }
Zone *z_begin(Zone *z) { Zone *o = zone; zone = z; z->next = 0; return o; }
void z_end(Zone *was) { Zone *z = zone; u16 i; for (i = z->next; i < z->used; i++) hide(z->first + i); z->used = z->next; zone = was; }
static void put(u16 t, u8 pal, u16 x, u16 y, u8 h, u16 t2) { if (zone->next >= zone->max) { zover++; return; } sprite(zone->first + zone->next++, t, pal, x, y, h, t2); }
#define PCOL(c) (18 + (c))
#define T_WAIT 14     /* a quiet message: as T_MUTED, but it breathes while the engine works */
/* a bar. The panel's own color is in the background already */
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { u8 k; if (c <= T_PANEL || !h) return; while (w) { k = w > 16 ? 16 : w; if (h <= 16) put(TB_FILL + ((h - 1) << 4) + k - 1, PCOL(c), x, y, 1, 0); else put(TB_FILL + 240 + k - 1, PCOL(c), x, y, 2, TB_FILL + ((h - 17) << 4) + k - 1); x += k; w -= k; } }
void g_bits(u16 x, u8 y, const u8 *rows, u8 h, u8 c) {}
/* a letter as the tables of three have it: space and A to Z 0 to 26; space, figures and . - + % : 0 to 15; 255 not in it */
static const u8 abc[96] = {0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255},
 num[96] = {0,255,255,255,255,14,255,255,255,255,255,13,255,12,11,255,1,2,3,4,5,6,7,8,9,10,15,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255};
static const u16 x729[27] = {0,729,1458,2187,2916,3645,4374,5103,5832,6561,7290,8019,8748,9477,10206,10935,11664,12393,13122,13851,14580,15309,16038,16767,17496,18225,18954}, x27[27] = {0,27,54,81,108,135,162,189,216,243,270,297,324,351,378,405,432,459,486,513,540,567,594,621,648,675,702}, x96[96] = {
#define R8(n) (n)*96,((n)+1)*96,((n)+2)*96,((n)+3)*96,((n)+4)*96,((n)+5)*96,((n)+6)*96,((n)+7)*96
 R8(0),R8(8),R8(16),R8(24),R8(32),R8(40),R8(48),R8(56),R8(64),R8(72),R8(80),R8(88)};
u16 n_text(u16 x, u8 y, const char *s, u8 c) { u8 a, b, d; for (;;) { while (*s == ' ') { s++; x += 5; } if (!*s) return x; a = s[0] - 32; b = s[1] ? s[1] - 32 : 0; 
    if ((u8)(a - 59) < 6 && s[1] != ' ') { put(TB_PAIR + x96[a], PCOL(c), x, y, 1, 0); x += 6; s++; continue; }     /* 10 to 15 */
    if ((u8)(b - 59) < 6) { put(TB_PAIR + x96[a], PCOL(c), x, y, 1, 0); x += 5; s++; continue; }
    d = s[1] && s[2] ? s[2] - 32 : 0; if (abc[a] != 255 && abc[b] != 255 && abc[d] != 255) put(TB_ABC + x729[abc[a]] + x27[abc[b]] + abc[d], PCOL(c), x, y, 1, 0);
    else if (num[a] != 255 && num[b] != 255 && num[d] != 255) put(TB_NUM + ((u16)num[a] << 8) + (num[b] << 4) + num[d], PCOL(c), x, y, 1, 0);
    else { put(TB_PAIR + x96[a] + b, PCOL(c), x, y, 1, 0); if (!s[1]) return x + 5; s += 2; x += 10; continue; }
    if (!s[1]) return x + 5; if (!s[2]) return x + 10; s += 3; x += 15; } }
void n_packed(u16 x, u8 y, const char *s, u8 lv, u8 c) { const u8 *w = wids[lv - 1]; u16 t = lv == 1 ? TB_P1 : TB_P2; u8 a, b; while (*s) { a = *s++ - 32; if (!a) { x += w[0] + 1; continue; } if (*s) { b = *s++ - 32; put(t + x96[a] + b, PCOL(c), x, y, 1, 0); x += w[a] + w[b] + 2; } else put(t + x96[a], PCOL(c), x, y, 1, 0); } }
/* ---- the board */
static u8 slots[240], freed[NTILE], nfree, curat = 255, labelled = 255;
static u16 sqx(u8 i) { return BX + (i & 15) * SQ; } static u8 sqy(u8 i) { return BY + (i >> 4) * SQ; }
static void ground(void) { u8 i, j; u16 t = TB_BG; if (nolabels == labelled) return; labelled = nolabels; if (nolabels) t += 280; for (i = 0; i < 20; i++) { u16 k = t + i; VM = 1; VA = (S_BG + i) << 6; NOP; for (j = 0; j < 14; j++) { VD = k; k += 20; NOP; VD = 1 << 8; NOP; } VM = 0x200; VA = 0x8000 + S_BG + i; NOP; VD = 0x0FFF; NOP; VD = 496 << 7 | 14; NOP; VD = (u16)i << 11; NOP; NOP; } }
void v_sq(u8 i) { u8 t = look(i), at_cur = (focus == F_BOARD || focus == F_RACK) && i == cur, s = slots[i], l, pal; u16 x = sqx(i); u8 y = sqy(i);
  if (t) { if (!s) { if (!nfree) { zover++; return; } s = slots[i] = freed[--nfree]; } l = (t & 31) - 1; pal = kind == Q_LAST ? 4 : kind == Q_PEND ? 6 : 2; if (t & BLANK) { l += 26; pal++; } if (nopoints) l += 52; sprite(S_TILE + s - 1, TB_TILE + l, pal, x, y, 1, 0); }
  else if (s) { hide(S_TILE + s - 1); slots[i] = 0; freed[nfree++] = s; }
  if (at_cur) { sprite(S_CUR, TB_CUR + (t ? 0 : down ? 2 : 1), 8 + (focus == F_RACK ? 5 : 0) + bon[i], x, y, 1, 0); curat = i; } else if (curat == i) { hide(S_CUR); curat = 255; } }
void v_board(void) { u8 r, i; ground(); for (r = 0; r < 15; r++) { i = r << 4; do { v_sq(i); i++; } while ((i & 15) != 15); } }
#if LAYOUT == 1
#define RACKX (PANX + 1)
#define RACKY 145
#define RSTEP 12
#define MSGY 168
#else
#define RACKX BX
#define RACKY 203
#define RSTEP 21
#define MSGY (PANH + 1)
#endif
void v_rack(void) { u8 i, t, up, pal; u16 x = RACKX, k; Zone *o = z_begin(&zrack);
  for (i = 0; i < 7; i++, x += RSTEP) { t = slot[i]; up = (focus == F_RACK || focus == F_SWAP) && i == sel; pal = 2; if (t == 255 || (slotused[i] && focus != F_SWAP)) t = 0; else { if (!t) t = 27; if (focus == F_SWAP && slotused[i]) pal = 4; }
    k = TB_RACK + ((nopoints ? 56 : 0) + (up ? 28 : 0) + t) * (2 * RACKC); put(k, pal, x, RACKY, 2, k + RACKC); if (RACKC > 1) put(k + 1, pal, x + 16, RACKY, 2, k + 3); } z_end(o); }
u16 packed(u16 x, u8 y, const char *t, u16 room, u8 c, u8 right);      /* panel.c: squeezed into the room */
/* words wrapped into the corner under the panel: as big.c */
void v_msg(const char *from, u8 color) { static const u8 col[4] = {T_TEXT, T_GOOD, T_BAD, T_WAIT}; static char m[40]; const char *s = m; u8 y = MSGY, n, i; Zone *o = z_begin(&zmsg); for (i = 0; i < 39 && from[i]; i++) m[i] = from[i]; m[i] = 0;
  if (i > COLS) for (n = 0; m[n]; n++) if (m[n] == ' ' && m[n + 1] == ' ') { m[n] = 0; packed(PANX + PAD, y, m, SEENW - PAD, col[color], 0); y += 9; s = m + n + 2; break; }     /* a long play, two spaces, its score: the play in one line, never broken */
  while (*s && y < 215) { while (*s == ' ' && y > MSGY) s++; n = 0; for (i = 0; s[i] && i <= COLS; i++) if (s[i] == ' ' || !s[i + 1]) { if (s[i] != ' ' && i < COLS) n = i + 1; else if (s[i] == ' ') n = i; } if (!n) n = COLS; s_start(); for (i = 0; i < n && s[i]; i++) s_ch(s[i]); s += i; n_text(PANX + PAD, y, line, col[color]); y += 9; } msgend = y; hintstale = 1; z_end(o); }
void v_all(void) { hintstale = 1; msgend = MSGY; ground(); v_board(); v_rack(); v_side(); }
/* ---- colors: two sets of 256 palettes; ours is always the first */
void v_theme(void) { u16 i; const u16 *p = pals[light][0]; v_pad(); for (i = 0; i < NPAL * 16; i++) ((volatile u16 *)0x400000)[i] = p[i]; *(volatile u16 *)0x401FFE = backs[light]; }
/* ---- the frame: start.s calls this from the interrupt; it does not touch the video memory's address */
/* It also tells the system ROM what we are doing: 1 title, 2 a game. In a game a coin only counts as a credit, and SELECT does not change the slot (wiki, BIOS_RAM_locations and DEMO_END_subroutine); on the title a coin starts the title anew */
#define BIOS_USER_MODE (*(volatile u8 *)0x10FDAF)
#define BIOS_PLAYER1 (*(volatile u8 *)0x10FDB6)
void vframe(void) { static u8 beat; sixtieths += step; if (side == P_TITLE) BIOS_USER_MODE = 1; else { BIOS_USER_MODE = 2; BIOS_PLAYER1 = 1; } u8 a = BIOS_PAD, k = a & 15; if (a & 16) k |= K_A; if (a & 32) k |= K_B; if (a & 64) k |= K_C; if ((a & 128) || (BIOS_START & 1)) k |= K_S; pad = k; taps |= k;
  if (busy) { beat++; ((volatile u16 *)0x400000)[(PCOL(T_WAIT) << 4) + 1] = (beat & 32) ? pals[light][PCOL(T_LINE)][1] : pals[light][PCOL(T_MUTED)][1]; } }
u8 v_pad(void) { u32 f = frames; while (frames == f) ; keep_clock(); return pad; }
void v_work(void) {} u16 v_ticks(void) { return sixtieths >> 16; } u8 v_held(void) { return taps; }
void v_busy(u8 on) { if (on) taps = 0; busy = on; if (!on) ((volatile u16 *)0x400000)[(PCOL(T_WAIT) << 4) + 1] = pals[light][PCOL(T_MUTED)][1]; }
/* a frame in sixtieths of a second, times 65,536: the clocks run right on every machine. 59.599 frames a second (AES), 59.186 (MVS), 50.429 (a PAL AES, which the video chip tells: wiki, Framerate and Memory_mapped_registers) */
void screen_start(void) { u16 i; u8 n; step = *(volatile u16 *)0x3C0006 & 8 ? 77973 : BIOS_MVS & 0x80 ? 66438 : 65977; VM = 1; *(volatile u16 *)0x3C0006 = 0; VA = 0x7000; NOP; for (i = 0; i < 0x500; i++) { VD = 0; NOP; } NOP; VA = 0x8000; NOP; for (i = 0; i < 0x600; i++) { VD = 0; NOP; } for (n = 0; n < NTILE; n++) freed[n] = NTILE - n; nfree = NTILE; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
