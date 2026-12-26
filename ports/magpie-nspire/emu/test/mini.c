/* the whole game on this machine with the plainest console layer there is: to try the harness and the robot, not the port */
#include "app.h"
#include "big.h"
#include "screen.h"
#include "nspsys.h"
#include "platform.h"
u8 *lexmem, *lvsmem, *wkmem; static u8 px[240][320]; static u16 out[240 * 320]; static u16 pal[2][16]; static u8 dirty = 1, taps, watching; static Kept kepts[MAXTURNS / 2]; Best bests[MAXTURNS];
Best *best_of(u8 n) { return bests + n; } void best_keep(u8 n) {} u8 v_saved(void) { return 0; } void v_keep(void) {} void v_kept(Kept *k, u8 at, u8 save) { if (save) kepts[at] = *k; else *k = kepts[at]; }
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { dirty = 1; for (; h--; y++) { u16 i; for (i = 0; i < w; i++) px[y + 8][x + i] = c; } }
void g_bits(u16 x, u8 y, const u8 *f, u8 h, u8 c) { dirty = 1; for (; h--; y++) { u8 r = *f++, i; for (i = 0; r; i++, r <<= 1) if (r & 0x80) px[y + 8][x + i] = c; } }
static void show(void) { u16 *o = out; int y, x; for (y = 0; y < 240; y++) for (x = 0; x < 320; x++) *o++ = pal[x >= PANX][px[y][x]]; sys_blit(out); dirty = 0; }
u8 v_pad(void) { if (dirty) show(); sys_frame_wait(); return sys_keys(); } void v_work(void) {} u16 v_ticks(void) { return sys_frame(); }
u8 v_held(void) { return taps |= sys_keys(); } void v_busy(u8 on) { if (on) { taps = 0; v_pad(); } }
void v_theme(void) { int p, i; for (p = 0; p < 2; p++) for (i = 0; i < 16; i++) { u32 c = colors[light * 2 + p][i]; pal[p][i] = (c >> 19 & 31) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31); } dirty = 1; }
static u8 *top_; static u8 *load(const char *n, int turn) { int z = sys_file_size(n), i; u8 *p = top_; if (z < 0) { sys_puts("no file "); sys_puts(n); sys_puts("\n"); sys_exit(9); } sys_file_read(n, p, z, 0); top_ += (z + 7) & ~7; if (turn) for (i = 0; i < z / 2; i++) { u16 *q = (u16 *)p + i; *q = *q << 8 | *q >> 8; } return p; }
int main(void) { top_ = sys_heap; lexmem = load(LEXNAME ".gen.lex", 1) - 0x20000; lvsmem = load(LEXNAME ".gen.lvs", 1); wkmem = load(LEXNAME ".wk", 0); v_theme(); app(); return 0; }
