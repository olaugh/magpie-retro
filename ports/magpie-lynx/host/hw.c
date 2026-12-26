/* What the machine does, on the Mac: the card, and the sweep in plain C over the same position in ram_ (a word at a time from each start; the order of equal plays may differ) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/eng.h"
#include "refall.h"
u8 ram_[65536]; u8 *card; u32 cardat; void cart_block(u8 b) { cardat = b * 2048; } void cart_skip(u16 n) { cardat += n; } u16 now(void) { return ticks; }
void card_open(const char *lyw, const char *lyl) { card = malloc(524288); memset(card, 255, 524288); FILE *f = fopen(lyl, "rb"); if (!f || !fread(card + BK_LEAVES * 2048, 1, 32768, f)) exit(1); fclose(f); f = fopen(lyw, "rb"); if (!f || !fread(card + BK_DICT * 2048, 1, 524288 - BK_DICT * 2048, f)) exit(1); fclose(f); }
#define B(a) ram_[a]
static int z, ln, F, CN, full_, bl; static u8 L[7]; long hs_states;
static int e_(int k) { return B(B_EL + 16 * z + k) | B(B_EH + 16 * z + k) << 8; } static int fld(int f, int c) { return B(B_LINES + 512 * f + 16 * ln + c); }
static int T(void) { return nh < want ? 0x8000 - 4000 : hits[want - 1].eq; }
static void hit(int e, int c, int u, int n) { Hit h; int i; memset(&h, 0, sizeof h); if (B(B_OPEN)) for (i = 0; i < n; i++) { int q = F + i; if ((q == 2 || q == 6 || q == 8 || q == 12) && strchr("\1\5\11\17\25", L[i] & 31)) e -= 6; } if (e <= T()) return; h.eq = e; h.ln = ln; h.f = F; h.end = c; h.used = u; memcpy(h.l, L, 7);
  if (nh < want) nh++; for (i = nh - 1; i && hits[i - 1].eq < h.eq; i--) hits[i] = hits[i - 1]; hits[i] = h; }
static void go(int c, unsigned node, int used, int ms, int cs, int wm, int n, int crossed) { hs_states++; if (c > 14 || e_(c) <= T()) return; int t = fld(0, c); for (;;) { u8 l, acc, end; unsigned ch, nx = ref_node(node, &l, &acc, &end, &ch);
    int laidk; for (laidk = 0; laidk < 2; laidk++) { int v, m = 0, u = used, nms = ms, ncs = cs, nwm = wm, nn = n, x; if (t) { if (laidk || l != t) break; nms += fld(1, c); x = 0; } else { int s = B(B_LSLOT + l) & (full_ ^ used) & fld(4, c); if (laidk) { s &= bl; int set = fld(5 + (l >> 3), c); if (!(set >> (l & 7) & 1)) s = 0; } else s &= ~bl; if (!s) continue; for (m = 128; !(m & s); m >>= 1) {} u |= m; L[nn++] = l | (laidk ? 128 : 0); v = laidk ? 0 : B(B_PTS + (fld(3, c) | l)); nms += v; x = fld(1, c); int w = fld(2, c); if (x != 255) { x += v; if (w == 1) x += x; if (w == 2) x *= 3; ncs += x; } if (w) nwm *= w + 1; }
      if (acc && !fld(0, c + 1) && c >= CN) { int e = ((ncs + nwm * nms) << 3) + (B(B_FINL + u) | B(B_FINH + u) << 8); e &= 0xFFFF; if (e > T() && !(ln > 14 && !(u & (u - 1)) && ncs)) hit(e, c, u, nn); }
      if (ch) go(c + 1, ch, u, nms, ncs, nwm, nn, 0); }
    if (end) return; node = nx; } }
long n_runs; void run_sweep(void) { n_runs++; int i; full_ = B(B_FULL); bl = B(B_BLANK); for (i = 0; i < B(B_N); i++) { z = B(B_ORD + i); ln = B(B_ZLINE + z); F = B(B_ZF + z); CN = B(B_ZCN + z); go(F, 1, 0, 0, 0, 1, 0, 0); } }
