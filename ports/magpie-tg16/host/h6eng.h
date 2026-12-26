/* the emulated HuC6280 beside the twin: a card with the engine's banks (test/mk.sh), the words and the tables, its memory set from the twin's */
#include <stdint.h>
#include "../tools/h6.h"
#ifndef PRES6
#define PRES6 2560
#endif
#define VCRS 0x7300
static H6 *h6; static u8 *wr0;  /* work RAM at $2000 */
static u16 *vr;
static void into(u8 *im, int bank, const char *n, int first, int last) { FILE *f = fopen(n, "rb"); static u8 b[1 << 20]; int z, i; if (!f) { perror(n); exit(1); } z = fread(b, 1, sizeof b, f); fclose(f); for (i = 0; i < z; i += 8192) { int k = bank + i / 8192; if (k > 127) k -= 102; memcpy(im + 8192 * k, b + i, z - i < 8192 ? z - i : 8192); } }
static void h6_start(const char *dict, const char *common) { static u8 im[1 << 20]; char n[300]; int p = !strcmp(dict, "CSW24") ? 66 : 48;
  sprintf(n, "build/%s.nw", dict); into(im, 32, n, 0, 0); sprintf(n, "build/%s.lv8", dict); into(im, 32 + p, n, 0, 0); sprintf(n, "%s/build/%s.wk", common, dict); into(im, 36 + p, n, 0, 0);
  sprintf(n, "build/tb_%s.e1", dict); into(im, 1, n, 0, 0); sprintf(n, "build/tb_%s.e3", dict); into(im, 2, n, 0, 0); sprintf(n, "build/tb_%s.e2", dict); into(im, 3, n, 0, 0); sprintf(n, "build/tb_%s.tb", dict); into(im, 4, n, 0, 0); sprintf(n, "build/tb_%s.fix", dict); into(im, 0, n, 0, 0);
  h6 = h6_new(im, sizeof im); wr0 = h6_ram(h6); vr = h6_vram(h6); h6_mpr(h6, 5, 4); }
#define M(a) wr0[(a) - 0x2000]
#define N16(a, x) (M(a) = (u8)(x), M((a) + 1) = (u8)((x) >> 8))
#define N8(a, x) (M(a) = (x))
#define G16(a) ((s16)(M(a) | M((a) + 1) << 8))
static void bad_end(int entry) { int i; printf("the HuC6280 stopped badly, entry %d: %x at %04x\n", entry, h6_bad(h6), h6_pc(h6));
#ifdef PROF
  { extern u16 h6_ring[]; extern u8 h6_rp; for (i = 0; i < 256; i++) printf("%04x%c", h6_ring[(u8)(h6_rp + i)], i % 24 == 23 ? '\n' : ' '); puts(""); } for (i = 0; i < 256; i++) printf("%02x%s", wr0[i], i % 16 == 15 ? "\n" : " ");
#endif
  exit(1); }
static double h6_go(int entry) { int64_t t = h6_cycles(h6); h6_bench(h6, 0xE000 + 16 * entry); if (h6_bad(h6) & 15) bad_end(entry); return h6_cycles(h6) - t; }
static u32 h6_crs(int d, int i) { u16 *q = vr + VCRS + d * 512 + 2 * i; return q[0] | (u32)q[1] << 16; }
static void h6_play(u8 *p, const Play *q) { p[0] = q->eq; p[1] = q->eq >> 8; p[2] = q->score; p[3] = q->score >> 8; memcpy(p + 4, &q->sq, 20); }
static void h6_top(void) { int i; for (i = 0; i < ntop; i++) h6_play(&M(0x2D00 + 24 * i), &top[i]); N8(0x2EC2, wanted); N8(0x2EC3, ntop); N16(0x2EC7, thresh); N8(0x2EC4, 0); N8(0x2EC5, sub[0]); N8(0x2EC6, sub[1]); for (i = 0; i < 4; i++) N8(0x2F00 + i, rmask >> (8 * i)); N16(0x2F04, 0); }
static int h6_cmp(const char *what) { int i; static u8 b[24]; if (M(0x2EC3) != ntop) return 1; for (i = 0; i < ntop; i++) { h6_play(b, &top[i]); if (memcmp(b, &M(0x2D00 + 24 * i), 24)) return 2 + i; } return G16(0x2EC7) != thresh; }
