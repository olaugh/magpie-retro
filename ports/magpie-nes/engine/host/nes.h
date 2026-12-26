/* the emulated 6502 beside the twin: a cartridge with the engine's banks (test/mk.sh), the words and the tables, and its memory set from the twin's */
#include <stdint.h>
#include <stddef.h>
typedef struct NES NES; NES *nes_new(const u8 *, int); int64_t nes_cycles(NES *); void nes_bench(NES *, int pc); u8 *nes_ram(NES *), *nes_wram(NES *); int nes_bad(NES *); void nes_poke(NES *, int, int);
static NES *nes; static u8 *nw0;        /* RAM bank 0 */
static void into(u8 *im, int bank, const char *n) { FILE *f = fopen(n, "rb"); if (!f) { perror(n); exit(1); } fread(im + 16 + 8192 * bank, 1, 1 << 20, f); fclose(f); }
static void nes_start(const char *dict, const char *common) { static u8 im[16 + (1 << 21)]; char n[300]; int c = !strcmp(dict, "CSW24"), p = c ? 66 : 48; memcpy(im, "NES\x1a", 4); im[4] = 64; im[6] = 0x52; im[7] = 8; im[10] = 0xA0; im[11] = 9;
  sprintf(n, "build/%s.nw", dict); into(im, 0, n); sprintf(n, "build/%s.lv8", dict); into(im, p, n); sprintf(n, "%s/build/%s.wk", common, dict); into(im, p + 4, n);
  sprintf(n, "build/tb_%s.e1", dict); into(im, 125, n); sprintf(n, "build/tb_%s.e3", dict); into(im, 123, n); sprintf(n, "build/tb_%s.e2", dict); if (!access(n, 0)) into(im, 124, n); sprintf(n, "build/tb_%s.fix", dict); into(im, 127, n);
  nes = nes_new(im, 16 + (1 << 20)); if (!nes) { puts("no cartridge"); exit(1); } nw0 = nes_wram(nes); }
#define N16(a, x) (nw0[(a) - 0x6000] = (u8)(x), nw0[(a) - 0x5FFF] = (u8)((x) >> 8))
#define N8(a, x) (nw0[(a) - 0x6000] = (x))
#define G16(a) ((s16)(nw0[(a) - 0x6000] | nw0[(a) - 0x5FFF] << 8))
int nes_pc(NES *), nes_a(NES *);
#ifdef PROF
extern int64_t prof[]; extern u16 ring[256]; extern u8 ringp;
#endif
static void bad_end(int entry) { int i; printf("the 6502 stopped badly, entry %d: %x at %04x\n", entry, nes_bad(nes), nes_pc(nes));
#ifdef PROF
  for (i = 0; i < 256; i++) printf("%04x%c", ring[(u8)(ringp + i)], i % 24 == 23 ? '\n' : ' '); puts(""); for (i = 0; i < 256; i++) printf("%02x%s", nes_ram(nes)[i], i % 16 == 15 ? "\n" : " ");
#endif
  exit(1); }
static double nes_go(int entry) { int64_t t = nes_cycles(nes); nes_bench(nes, 0xE000 + 16 * entry); if (nes_bad(nes) & 15) { bad_end(entry); } return nes_cycles(nes) - t; }
static void nes_board(void) { int i, k; u8 *b5 = nw0 + 5 * 8192; memcpy(nw0, let, 512); memcpy(nw0 + 0x200, csc, 512); for (i = 0; i < 512; i++) for (k = 0; k < 4; k++) b5[k * 512 + i] = crs[0][i] >> (8 * k); N8(0x66C0, onboard); }
static void nes_rack(void) { int i; memcpy(nw0 + 0x680, rk, 27); memcpy(nw0 + 0x69B, orack, 27); memcpy(nw0 + 0x6B6, rtile, 7); N8(0x66BD, nrack); N8(0x66BE, full); N8(0x66BF, inbag); N8(0x66C1, nerf); for (i = 0; i < 128; i++) N16(0x6400 + 2 * i, lval[i]); for (i = 0; i < 8; i++) N16(0x66C9 + 2 * i, bestleave[i]);
  memcpy(nw0 + 0x6D9, dsum, 9); N16(0x66E2, out_bonus); memcpy(nw0 + 0x6E4, lbase, 27); }
static void nes_play(u8 *p, const Play *q) { p[0] = q->eq; p[1] = q->eq >> 8; p[2] = q->score; p[3] = q->score >> 8; memcpy(p + 4, &q->sq, 20); }
static void nes_top(void) { int i; for (i = 0; i < ntop; i++) nes_play(nw0 + 0x500 + 24 * i, &top[i]); N8(0x66C2, wanted); N8(0x66C3, ntop); N16(0x66C7, thresh); N8(0x66C4, 0); N8(0x66C5, sub[0]); N8(0x66C6, sub[1]); for (i = 0; i < 4; i++) N8(0x6700 + i, rmask >> (8 * i)); N16(0x6704, 0); }
static int nes_cmp(const char *what) { int i; static u8 b[24]; if (nw0[0x6C3] != ntop) return 1; for (i = 0; i < ntop; i++) { nes_play(b, &top[i]); if (memcmp(b, nw0 + 0x500 + 24 * i, 24)) return 2 + i; } return G16(0x66C7) != thresh; }
