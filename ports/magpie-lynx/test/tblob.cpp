// tblob DICT FROM TO: what the machine's C makes of a position, against the same C on the Mac: crossing letters, leaves, and the position for the sweep, up to the first sweep
#include "rig.h"
#define HOST
extern "C" {
#include "../src/eng.h"
extern s16 lval[128]; void card_open(const char *, const char *); extern u8 fw[], fk[];
}
static unsigned rs; static unsigned rn(unsigned n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs % n; }
static u8 bag[100], rack[2][27]; static int nb;
static void draw(int p) { int c = 0; for (int i = 0; i < 27; i++) c += rack[p][i]; while (c < 7 && nb) rack[p][bag[--nb]]++, c++; }
static int cmp(const char *n, int a, const void *h, int len) { const u8 *q = (const u8 *)h; int d = 0; for (int i = 0; i < len; i++) if (::ram[a + i] != q[i]) { if (!d) printf(" %s+%X: %02X not %02X", n, i, ::ram[a + i], q[i]); d++; } if (d) printf(" (%d)\n", d); return d; }
int main(int c, char **v) { setbuf(stdout, 0); std::string D = v[1]; ref_open(("build/" + D + ".d68").c_str(), ("build/" + D + ".q4").c_str(), ("build/" + D + ".wk").c_str()); card_open(("build/" + D + ".lyw").c_str(), ("build/" + D + ".lyl").c_str()); rig_open(("test_" + D).c_str()); int mb = at("ui_mb"); while (::ram[mb + 4] != 0x5A) emu_step(1000); long bad = 0, n = 0;
  for (int g = atoi(v[2]); g < atoi(v[3]); g++) { rs = g * 7919 + 1; nb = 0; for (int i = 0; i < 27; i++) for (int j = 0; j < dist[i]; j++) bag[nb++] = i; for (int i = 99; i; i--) std::swap(bag[i], bag[rn(i + 1)]); memset(rack, 0, sizeof rack); draw(0); draw(1); board_clear(); int p = 0;
    for (int t = 0; t < 26; t++) { memcpy(rk, rack[p], 27); memcpy(orack, rack[1 - p], 27); inbag = nb; blim = rk[0] == 2 ? 12 : 0; want = 1; ntop = 0; rack_set();
      memcpy(::ram + at("let"), let, 256); ::ram[at("onboard")] = onboard; memcpy(::ram + at("rk"), rk, 27); memcpy(::ram + at("orack"), orack, 27); ::ram[at("inbag")] = nb; ::ram[at("want")] = 1; ::ram[at("blim")] = blim; memset(::ram + at("crs"), 0, sizeof crs); memset(crs, 0, sizeof crs); board_all();
      ::ram[mb] = 6; int rsw = at("run_sweep"); long k = 0; while (emu_pc() != rsw && ::ram[mb]) { emu_step(1); if (++k > 60000000) { printf("stuck %04X\n", emu_pc()); return 1; } } 
      printf("game %d turn %d after %ld\n", g, t, k); int b = cmp("crs", at("crs"), crs, sizeof crs) + cmp("lval", at("prep_lval"), lval, 256); search(); b += cmp("fin", 0x4100, ram_ + 0x4100, full + 1) ; if (!b) b += cmp("blob", 0x4000, ram_ + 0x4000, 0x120), b += cmp("z", 0x5400, ram_ + 0x5400, ram_[0x4000]) + cmp("zf", 0x5500, ram_ + 0x5500, ram_[0x4000]) + cmp("ord", 0x6700, ram_ + 0x6700, ram_[0x4000]);
      for (int k = 0, d = 0; !b && !d && k < ram_[0x4000]; k++) { int ln = ram_[0x5400 + ram_[0x6700 + k]], z = ram_[0x6700 + k], f = ram_[0x5500 + z]; for (int i = 0; i < (rk[0] ? 9 : 5) && !d; i++) d = cmp("line", 0x4200 + 512 * i + 16 * ln, ram_ + 0x4200 + 512 * i + 16 * ln, 16); d += cmp("el", 0x5700 + 16 * z, ram_ + 0x5700 + 16 * z, 16) + cmp("eh", 0x5F00 + 16 * z, ram_ + 0x5F00 + 16 * z, 16) + cmp("cn", 0x5600 + z, ram_ + 0x5600 + z, 1); b += d; (void)f; }
      if (b) { printf("game %d turn %d: %d differ\n", g, t, b); if (++bad > 3) return 1; } n++; while (::ram[mb]) emu_step(1000); Play a = top[0]; if (a.dir > 1) break; for (int i = 0; i < a.len; i++) if (a.t[i]) rack[p][a.t[i] & 128 ? 0 : a.t[i]]--; draw(p); board_play(&a); p = 1 - p; } }
  printf("%ld positions, %ld BAD\n", n, bad); }
