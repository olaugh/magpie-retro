/* the Super NES: pad, colors, and the calls into hw.s that draw */
#include "../../common/app.h"
#include "../../common/big.h"
#include "platform.h"
#include "../../common/keep.h"
void letters_init(void);
/* the battery RAM, in hw.s */
_Static_assert(sizeof(Game) == 2754 && sizeof(KeepClock) == 8 && sizeof(Best) == 121 && sizeof(Kept) == 88 && sizeof(KeepHead) == 18 && KV == 1, "hw.s knows other lengths");
u8 sv(u8 kind, u8 i, void *ram, u8 what) { PAR->a = (u16)ram; PAR->p3 = kind; PAR->p4 = i; PAR->p5 = what; PAR->p6 = (u16)&hd; HW(13); return PAR->p3; }
#define AT(t, m) __builtin_offsetof(t, m)
_Static_assert(AT(Game, over) == 161 && AT(Game, n) == 162 && AT(Game, t) == 167 && AT(Game, left) == 2267 && AT(Game, frac) == 2271 && AT(Game, j) + AT(Judge, spare) == 2281 && KEPTS == 46 && sizeof(Turn) == 35 && AT(Turn, rank) == 32 && AT(KeepHead, gid) == 4 && AT(KeepHead, set) == 10 && AT(KeepClock, frac) == 4 && AT(KeepClock, n) == 6, "hw.s knows other places");
void keep_fill(const void *const *t) { PAR->a = (u16)t; PAR->p6 = (u16)&hd; HW(14); }
void v_work(void) {} u16 v_ticks(void) { u16 a; do a = *(volatile u16 *)0x1E24; while (a != *(volatile u16 *)0x1E24); return a; }
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { if (!w || !h) return; PAR->dx = x; PAR->dy = y; PAR->dw = w; PAR->dh = h; PAR->dc = c; HW(6); }
void g_bits(u16 x, u8 y, const u8 *f, u8 h, u8 c) { PAR->a = (u16)f; PAR->dx = x; PAR->dy = y; PAR->dh = h; PAR->dc = c; HW(7); }
#define BUSYV (*(volatile u16 *)0x1E26)
#define PADV (*(volatile u16 *)0x1E28)
#define TAPV (*(volatile u16 *)0x1E36)
static u8 keys(u16 p) { u8 h, k; h = p >> 8; k = 0; if (h & 8) k |= K_U; if (h & 4) k |= K_D; if (h & 2) k |= K_L; if (h & 1) k |= K_R; if (h & 128) k |= K_B; if (h & 0x60) k |= K_C; if (h & 16) k |= K_S; if (p & 0x80) k |= K_A; if (p & 0x40) k |= K_C; return k; }
u8 v_pad(void) { HW(8); keep_clock(); return keys(PADV); } u8 v_held(void) { return keys(TAPV); }
void v_busy(u8 on) { u8 i; if (on) TAPV = 0; if (on) for (i = 0; i < 8; i++) v_pad(); BUSYV = on; }
void v_theme(void) { static u16 p[32]; u8 i; const u8 *c = (const u8 *)colors[light ? 2 : 0]; for (i = 0; i < 32; i++, c += 4) { u16 v = c[0] >> 3; v = v << 5 | c[1] >> 3; p[i] = v << 5 | c[2] >> 3; } for (i = 0; i < 8; i++) v_pad(); PAR->a = (u16)p; HW(10); }
/* bit 4 of $213F: a machine of 50 frames a second. ($2140, the sound chip's, stays unread) */
int main(void) { if (lex_rd(0x213E) & 0x1000) hz = 50; letters_init(); keep_load(); v_theme(); app(); return 0; }
