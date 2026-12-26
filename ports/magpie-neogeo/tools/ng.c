/* ng ROM.neo [options] [commands]: a Neo Geo without a window, around Geolith's core (tools-dl/neogeo-geolith, BSD-3), with ngdevkit's nullbios. tools/mkemu.sh builds it
   options: -mvs the arcade board (else the home console); -pal a home console of 50 frames; -bios DIR; -w1 N, -w2 N wait cycles for each read of the fixed ROM and of the bank; -snd run the Z80 all the time (else only for the first 120 frames);
            -sym FILE (nm's), -mark: every write to the program's u16 `mark` prints "MARK value clocks since the last" and the long `res`
   commands: f N frames; k BUTTONS N hold U D L R A B C D S(tart) E(select) O (a coin) for N frames, then 4 without; s FILE.png; w b l ADDR|symbol print; u SYMBOL VALUE MAX until; poke SYMBOL BYTE;
            ov: did two texts ever touch; z N: send N to the Z80, print its answer and where it is; cut N: the next save to the card stops after N bytes and the power is off; pull / card out and in, wp write protected, raw a new card without a format; full N: N blocks taken by another game;
            nv FILE / NV FILE save / load the backup RAM, mc FILE / MC FILE the card; reset; x lines: sprites on the fullest line, and in use; R SYMFILE GAMES SEED the robot (test/robot.c); T SYMBOL N: clocks of the next call of the function */
#include "geo.c"
#include "geo_m68k.h"
#include "geo_z80.h"
int geo_z80_pc(void), geo_z80_iff(void);
#include "geo_ymfm.h"
#include <stdio.h>
#include <stdarg.h>
#include "geo_neo.h"
#include "m68k/m68k.h"
#ifdef ROBOT
#include "../test/robot.h"
#endif
#define W 320
extern int geo_lines; int pal; extern unsigned short geo_lspc_mode0(void); unsigned short geo_lspc_mode_rd(void) { return geo_lspc_mode0() | (pal ? 8 : 0); }
static uint32_t vb[W * 400]; static int keys, w1, w2, snd, marks, quiet_; static long nfr; static unsigned long long clk, waits, rd1, rd2; static uint8_t *RAM; static unsigned amark, ares_; static unsigned waited;
static char nm[6000][48]; static unsigned na[6000]; static int nn;
static unsigned sym(const char *s) { for (int i = 0; i < nn; i++) if (!strcmp(nm[i], s)) return na[i]; char *e; unsigned v = strtoul(s, &e, 16); if (*e) { printf("no symbol %s\n", s); exit(1); } return v; }
/* waits: what the CPU's reads and writes cost beyond the 68000's own clocks */
extern unsigned geo_rd8(unsigned), geo_rd16(unsigned), geo_rd32(unsigned); extern void geo_wr8(unsigned, unsigned), geo_wr16(unsigned, unsigned), geo_wr32(unsigned, unsigned);
static inline void cost(unsigned a, int n) { a >>= 20; if (a == 0) { rd1 += n; waited += w1 * n; } else if (a == 2) { rd2 += n; waited += w2 * n; } else if (a >= 8 && a < 12) waited += 2 * n; }
static unsigned long vlast; static unsigned vtight; static int vwr;   /* VRAM accesses closer than 12 clocks */
static unsigned atclk(void) { return m68k_cycles_run(); }
static inline void vchk(unsigned a) { if ((a & 0xFFFFF8) == 0x3C0000 && (a & 6) != 4) { unsigned long now = clk + atclk(); if (vwr && now - vlast < 12) vtight++; vlast = now; vwr = 1; } }
unsigned m68k_read_memory_8(unsigned a) { a &= 0xFFFFFF; cost(a, 1); return geo_rd8(a); } unsigned m68k_read_memory_16(unsigned a) { a &= 0xFFFFFF; cost(a, 1); return geo_rd16(a); } unsigned m68k_read_memory_32(unsigned a) { a &= 0xFFFFFF; cost(a, 2); return geo_rd16(a) << 16 | geo_rd16(a + 2); }
static unsigned lo, hi = 0;  /* below the stack's floor? */
static unsigned dep; static void st(unsigned a) { (void)a; }
void m68k_write_memory_8(unsigned a, unsigned v) { a &= 0xFFFFFF; st(a); geo_wr8(a, v); } void m68k_write_memory_16(unsigned a, unsigned v) { a &= 0xFFFFFF; vchk(a); geo_wr16(a, v); } void m68k_write_memory_32(unsigned a, unsigned v) { a &= 0xFFFFFF; vchk(a); geo_wr16(a, v >> 16); vlast -= 0; geo_wr16(a + 2, v & 0xFFFF); }
static unsigned rw(unsigned a) { return RAM[a & 0xFFFF] << 8 | RAM[(a + 1) & 0xFFFF]; } static unsigned rl(unsigned a) { return rw(a) << 16 | rw(a + 2); }
static int wdog; static unsigned lastm; static unsigned long long mclk0; static unsigned fnat, fnret; static int fnleft; static unsigned long long fn0;
/* the system ROM's memory card call, which nullbios leaves empty: as the development wiki has it (CARD, Memory_card), here outside the machine. The card's own order of things is NOT the real one:
   "MS", then from 4 on eight saves of 4 bytes (number, sub, blocks), from 64 on whose each of the 27 blocks is, from 320 on the blocks */
static unsigned minsp = 0x10F300; static int cardcalls, card = 1, wprot; static long cutat = -1; static int cutnow, saved[2], lastans;
static int findsave(uint8_t *m, unsigned fcb, unsigned sub) { for (int e = 0; e < 8; e++) { uint8_t *q = m + 4 + 4 * e; if (q[3] && (q[0] << 8 | q[1]) == (int)fcb && q[2] == sub) return e; } return -1; }
static void drop(uint8_t *m, int e) { m[4 + 4 * e + 3] = 0; for (int b = 0; b < 27; b++) if (m[64 + b] == e + 1) m[64 + b] = 0; }
static void cardcall(void) { uint8_t *m = ngsys.memcard; unsigned cmd = RAM[0xFDC4], at = rl(0xFDC8), n = (rw(0xFDCC) + 63) / 64, fcb = rw(0xFDCE), sub = rw(0xFDD0), a = 0; cardcalls++; int e;
  if (!card) a = 0x80; else if (cmd != 2 && wprot) a = 0x85; else if (cmd == 0) { memset(m, 0, 2048); m[0] = 'M'; m[1] = 'S'; } else if (m[0] != 'M' || m[1] != 'S') a = 0x81; else { e = findsave(m, fcb, sub);
    if (cmd == 4) { if (e < 0) a = 0x82; else drop(m, e); }
    else if (cmd == 3) { int fr = 0; for (int b = 0; b < 27; b++) if (!m[64 + b] || m[64 + b] == e + 1) fr++; if ((int)n > fr) a = 0x84; else { if (e >= 0) drop(m, e); else { for (e = 0; e < 7 && m[4 + 4 * e + 3]; e++) ; } uint8_t *q = m + 4 + 4 * e; q[0] = fcb >> 8; q[1] = fcb; q[2] = sub; q[3] = n; unsigned k = 0; for (int b = 0; b < 27 && k < n * 64; b++) if (!m[64 + b]) { m[64 + b] = e + 1; for (int j = 0; j < 64; j++, k++) { if (cutat >= 0 && (long)k == cutat) { cutnow = 1; cutat = -1; return; } m[320 + 64 * b + j] = RAM[(at + k) & 0xFFFF]; } } if (sub < 2) saved[sub]++; } }
    else if (cmd == 2) { if (e < 0) a = 0x82; else { unsigned k = 0; if (n > m[4 + 4 * e + 3]) n = m[4 + 4 * e + 3]; for (int b = 0; b < 27 && k < n * 64; b++) if (m[64 + b] == e + 1) for (int j = 0; j < 64; j++, k++) RAM[(at + k) & 0xFFFF] = m[320 + 64 * b + j]; } } else a = 0x82; }
  RAM[0xFDC6] = lastans = a; unsigned sp = m68k_get_reg(NULL, M68K_REG_SP), pc = rl(sp); m68k_set_reg(M68K_REG_SP, sp + 4); m68k_set_reg(M68K_REG_PC, pc); }
static FILE *pcl; static int loud;
static void frame(int draw) { geo_lspc_set_skip_render(!draw); while (mcycs < (MCYC_PER_LINE * geo_lines)) { unsigned pc = m68k_get_reg(NULL, M68K_REG_PC); if (pc == 0xC00468) { cardcall(); if (cutnow) return; continue; } { unsigned sp = m68k_get_reg(NULL, M68K_REG_SP); if (nfr > 30 && sp < minsp && sp > 0x100000) minsp = sp; } if (0) pc = m68k_get_reg(NULL, M68K_REG_PC); if (fnat) { if (fnret) { if (pc == fnret && m68k_get_reg(NULL, M68K_REG_SP) > dep) { printf("CALL %llu clocks\n", clk - fn0); fnret = 0; if (!--fnleft) fnat = 0; } } else if (pc == fnat) { dep = m68k_get_reg(NULL, M68K_REG_SP); fnret = rl(dep); fn0 = clk; } }
    waited = 0; icycs = geo_m68k_run(1) + waited; clk += icycs; waits += waited; mcycs += icycs * DIV_M68K; ngsys.watchdog += icycs * DIV_M68K; if (ngsys.watchdog >= watchdog_cycs) { wdog++; if (!quiet_) printf("WATCHDOG at frame %ld, pc %x\n", nfr, m68k_get_reg(NULL, M68K_REG_PPC)); geo_reset(0); }
    if (ngsys.sys == SYSTEM_MVS) geo_rtc_sync(icycs); geo_lspc_run(icycs);
    if (marks) { unsigned m = rw(amark); if (m != lastm) { printf("MARK %u %llu %d\n", m, clk - mclk0, (int)rl(ares_)); mclk0 = clk; lastm = m; } }
    if (snd || nfr < 120) while (zcycs < mcycs) { size_t z = geo_z80_run(1); zcycs += z * DIV_Z80; ymcycs += z; if (ymcycs >= DIV_YM2610) { ymcycs -= DIV_YM2610; geo_ymfm_exec(); } } else zcycs = mcycs; }
  { short *y = geo_ymfm_get_buffer(); if (nfr > 60) for (int i = 0; i < 1800; i++) if (abs(y[i]) > loud) loud = abs(y[i]); }
  mcycs %= (MCYC_PER_LINE * geo_lines); zcycs %= (MCYC_PER_LINE * geo_lines); nfr++; if (pcl) fprintf(pcl, "%x\n", m68k_get_reg(NULL, M68K_REG_PC)); }
static int tpos; static void lines(int); static void overlap(void); static void png(const char *f);
#ifdef ROBOT
static int ncuts;
#define NCUT ncuts++;
#else
#define NCUT
#endif
static void frames(int n) { while (n--) { frame(n < 2); if (cutnow) { cutnow = 0; NCUT for (int j = 0; j < 65536; j++) RAM[j] = rand() >> 7; geo_reset(1); printf("power cut during a save\n"); } if (nfr > 200 && nfr % 11 < 2) { if (nfr % 11 == 0) { lines(0); tpos = -1; } overlap(); } } }
static unsigned in1(unsigned p) { (void)p; return ~keys & 255; } static unsigned in2(unsigned p) { (void)p; return 255; }
static unsigned sta(void) { return (ngsys.sys == SYSTEM_AES ? 0x07 : 0x1F) & ~(keys >> 12 & 1); } static unsigned stb(void) { return (~(keys >> 8) & 3) | 12 | (card ? 0 : 0x30) | (wprot ? 0x40 : 0); } static unsigned styp(void) { return 0xC0; } static unsigned dip(void) { return 0xFF; }
static void press(int k, int n) { keys = k; frames(n); if (k) { keys = 0; frames(4); } }
static void be(uint8_t *b, unsigned v) { b[0] = v >> 24; b[1] = v >> 16; b[2] = v >> 8; b[3] = v; }
static void chunk(FILE *o, const char *t, const uint8_t *d, unsigned n) { uint8_t b[4]; be(b, n); fwrite(b, 1, 4, o); fwrite(t, 1, 4, o); fwrite(d, 1, n, o); unsigned c = crc32(crc32(0, (const uint8_t *)t, 4), d, n); be(b, c); fwrite(b, 1, 4, o); }
static void png(const char *f) { static uint8_t raw[(W * 3 + 1) * 224], z[400000]; uLongf n = sizeof z; uint8_t *p = raw, h[13]; for (int y = 0; y < 224; y++) { *p++ = 0; for (int x = 0; x < W; x++) { uint32_t c = vb[(y + 24) * W + x]; *p++ = c >> 16; *p++ = c >> 8; *p++ = c; } }
  compress(z, &n, raw, sizeof raw); FILE *o = fopen(f, "wb"); if (!o) { perror(f); exit(1); } fwrite("\x89PNG\r\n\x1a\n", 1, 8, o); be(h, W); be(h + 4, 224); memcpy(h + 8, "\x08\x02\0\0\0", 5); chunk(o, "IHDR", h, 13); chunk(o, "IDAT", z, n); chunk(o, "IEND", 0, 0); fclose(o); }
static uint8_t *rdf(const char *f, long *n) { FILE *i = fopen(f, "rb"); if (!i) { perror(f); exit(1); } fseek(i, 0, SEEK_END); *n = ftell(i); rewind(i); uint8_t *b = malloc(*n + 16); if (fread(b, 1, *n, i) != (size_t)*n) exit(1); fclose(i); return b; }
/* sprites as the chip would list them */
/* texts that touch: the lit pixels of all text sprites (tiles TB_ABC to the signs, build/gfx/gfx.h) in one picture; none may lie on another's */
#include "../build/gfx/gfx.h"
static unsigned overl, once; static uint8_t *crom; static void overlap(void) { static short own[224][320]; const uint16_t *v = geo_mem_ptr(GEO_MEMTYPE_VRAM, 0); if (!crom) return; memset(own, 0, sizeof own); for (int a = 21; a < 381; a++) { int sc = v[0x8200 + a], t = v[a << 6]; if (!(sc & 63) || t < TB_ABC || t >= TB_SCALE) continue; int ax = v[0x8400 + a] >> 7, ay = (496 - (sc >> 7)) & 511;
    for (int half = 0; half < 2; half++) for (int y = 0; y < 16; y++) { const uint8_t *q = crom + t * 128 + half * 64 + y * 4; int m = q[0] | q[1] | q[2] | q[3]; for (int i = 0; i < 8; i++) if (m >> i & 1) { int x = ax + (half ? 0 : 8) + i, yy = ay + y; if (x > 319 || yy > 223) { if (!overl++) printf("BAD text outside the picture at %d,%d, frame %ld\n", x, yy, nfr); return; } if (own[yy][x]) { if (tpos != yy * 1024 + x) { tpos = yy * 1024 + x; once++; return; } if (overl++ < 4) { printf("BAD texts touch at %d,%d, frame %ld\n", x, yy, nfr); png(getenv("PIC") ? "build/touch.png" : "build/touch.png"); } return; } own[yy][x] = a; } } } tpos = -1; }        /* a picture may end while the heights are written: only what the next one shows too counts */
static int mxline, mxall; static void lines(int say) { const uint16_t *v = geo_mem_ptr(GEO_MEMTYPE_VRAM, 0); int cnt[224] = {0}, used = 0, y0 = 0, h = 0, best = 0, at = 0; for (int s = 1; s < 381; s++) { int c = v[0x8200 + s]; if (!(c & 64)) { y0 = (496 - (c >> 7)) & 511; h = c & 63; } if (!h) continue; used++; for (int y = 0; y < 224; y++) if (((y - y0) & 511) < h * 16) cnt[y]++; } for (int y = 0; y < 224; y++) if (cnt[y] > best) best = cnt[y], at = y; if (best > mxline) mxline = best; if (used > mxall) mxall = used; if (say) printf("sprites in use %d of 380, at most %d on a line (line %d) of 96; VRAM accesses too close: %u\n", used, best, at, vtight); }
#ifdef ROBOT
static int rread(unsigned a) { return a >= 0x100000 && a < 0x200000 ? RAM[a & 0xFFFF] : geo_rd8(a); } static long rfr(void) { return nfr; } static void rpress(int k, int n) { keys = k; frames(n); if (k) { keys = 0; frames(3); } }
static int ridle(void) { static unsigned a, b; unsigned pc = m68k_get_reg(NULL, M68K_REG_PC); if (!a) { a = sym("working"); b = a + 0x20; } return pc >= a && pc < b && RAM[sym("rin") & 0xFFFF] == RAM[sym("rout") & 0xFFFF]; } static void roff(void) { for (int j = 0; j < 65536; j++) RAM[j] = rand() >> 7; geo_reset(1); } static int ncuts; static void rcut(int n) { cutat = n; } static int rcuts(void) { return ncuts; }
#endif
static void lg(int l, const char *f, ...) { if (l > 2) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); } }
static int raw; static int boot(const char *rom, const char *bios, int mvs) { long n; char zp[1000];
  geo_log_set_callback(lg); geo_set_region(REGION_EU); geo_set_system(mvs ? SYSTEM_MVS : SYSTEM_AES); if (!bios) bios = NGBIOS; sprintf(zp, "%s/%s", bios, mvs ? "neogeo.zip" : "aes.zip"); { uint8_t *z = rdf(zp, &n); if (!geo_bios_load_mem(z, n)) { puts("bios?"); return 1; } }
  { uint8_t *r = rdf(rom, &n); crom = r + 4096 + 0x300000 + 0x20000 + 0x20000 + 0x80000; geo_init(); if (!geo_neo_load(r, n)) return 1; geo_z80_set_mrom(!mvs); }
  geo_lspc_set_buffer(vb); geo_lspc_set_palette(1); geo_input_set_callback(0, in1); geo_input_set_callback(1, in2); geo_input_sys_set_callback(0, sta); geo_input_sys_set_callback(1, stb); geo_input_sys_set_callback(2, styp); geo_input_sys_set_callback(3, dip); geo_mixer_set_callback(0); RAM = (uint8_t *)geo_m68k_ram_ptr(); for (int j = 0; j < 65536; j++) RAM[j] = rand() >> 7;
  memset(ngsys.memcard, 0, 2048); if (!raw) { ngsys.memcard[0] = 'M'; ngsys.memcard[1] = 'S'; } geo_reset(1); return 0; }
int main(int c, char **v) { const char *bios = 0; int i = 2, mvs = 0; setvbuf(stdout, 0, _IOLBF, 0); for (; i < c && v[i][0] == '-'; i++) { char *o = v[i] + 1; if (!strcmp(o, "mvs")) mvs = 1; else if (!strcmp(o, "pal")) { pal = 1; geo_lines = 312; } else if (!strcmp(o, "bios")) bios = v[++i]; else if (!strcmp(o, "w1")) w1 = atoi(v[++i]); else if (!strcmp(o, "w2")) w2 = atoi(v[++i]); else if (!strcmp(o, "snd")) snd = 1; else if (!strcmp(o, "nocard")) card = 0; else if (!strcmp(o, "raw")) raw = 1; else if (!strcmp(o, "mark")) marks = 1; else if (!strcmp(o, "pc")) pcl = fopen(v[++i], "w"); else if (!strcmp(o, "sym")) { FILE *f = fopen(v[++i], "r"); char b[200], t; unsigned a; if (!f) { perror(v[i]); return 1; } while (nn < 6000 && fscanf(f, "%x %c %199s", &a, &t, b) == 3) { na[nn] = a; snprintf(nm[nn++], 48, "%s", b); } fclose(f); } else { printf("option %s?\n", o); return 1; } }
  if (boot(v[1], bios, mvs)) return 1; if (marks) { amark = sym("mark"); ares_ = sym("res"); } (void)lo; (void)hi;
  for (; i < c; i++) { char *o = v[i];
    if (!strcmp(o, "f")) frames(atoi(v[++i]));
    else if (!strcmp(o, "k")) { static const char bn[] = "UDLRABCDSE__O"; int k = 0; for (char *p = v[++i]; *p; p++) k |= 1 << (strchr(bn, *p) - bn); press(k, atoi(v[++i])); }
    else if (!strcmp(o, "s")) png(v[++i]); else if (!strcmp(o, "x")) { lines(1); printf("most so far: %d in use, %d on a line\n", mxall, mxline); } else if (!strcmp(o, "reset")) geo_reset(1);
    else if (!strcmp(o, "b")) printf("%u\n", RAM[sym(v[++i]) & 0xFFFF]); else if (!strcmp(o, "w")) printf("%u\n", rw(sym(v[++i]))); else if (!strcmp(o, "l")) printf("%u\n", rl(sym(v[++i])));
    else if (!strcmp(o, "poke")) { unsigned a = sym(v[++i]); RAM[a & 0xFFFF] = atoi(v[++i]); }
    else if (!strcmp(o, "u")) { unsigned a = sym(v[++i]); int x = atoi(v[++i]), m = atoi(v[++i]), k = 0; while (k < m && RAM[a & 0xFFFF] != x) { frame(0); k++; } if (k == m) { printf("until %s = %d: not in %d frames (pc %x)\n", v[i - 2], x, m, m68k_get_reg(NULL, M68K_REG_PC)); return 2; } }
    else if (!strcmp(o, "T")) { fnat = sym(v[++i]); fnleft = atoi(v[++i]); }
    else if (!strcmp(o, "nv")) geo_savedata_save(GEO_SAVEDATA_NVRAM, v[++i]); else if (!strcmp(o, "NV")) geo_savedata_load(GEO_SAVEDATA_NVRAM, v[++i]); else if (!strcmp(o, "mc") || !strcmp(o, "MC")) { FILE *f = fopen(v[i + 1], o[0] == 'm' ? "wb" : "rb"); if (!f) { perror(v[i + 1]); return 1; } if (o[0] == 'm') fwrite(ngsys.memcard, 1, 2048, f); else if (fread(ngsys.memcard, 1, 2048, f) != 2048) return 1; fclose(f); i++; }
    else if (!strcmp(o, "off")) { for (int j = 0; j < 65536; j++) RAM[j] = rand() >> 7; geo_reset(1); } else if (!strcmp(o, "sp")) printf("stack: %u bytes at most\n", 0x10F300 - minsp); else if (!strcmp(o, "left")) { unsigned g = sym("G"); printf("clocks left: person %d, MAGPIE %d s\n", (short)rw(g + 2328 + 2 * RAM[sym("you") & 0xFFFF]), (short)rw(g + 2328 + 2 * (1 - RAM[sym("you") & 0xFFFF]))); } else if (!strcmp(o, "cards")) printf("%d card calls, saves %d and %d, last answer %02x, blocks %d and %d\n", cardcalls, saved[0], saved[1], lastans, ngsys.memcard[7], ngsys.memcard[11]);
    else if (!strcmp(o, "m")) { unsigned a = sym(v[i + 1]) & 0xFFFF; FILE *f = fopen(v[i + 3], "wb"); fwrite(RAM + a, 1, atoi(v[i + 2]), f); fclose(f); i += 3; }
    else if (!strcmp(o, "ov")) printf("texts that touch: %u\n", overl); else if (!strcmp(o, "pull")) card = 0; else if (!strcmp(o, "card")) card = 1; else if (!strcmp(o, "wp")) wprot ^= 1; else if (!strcmp(o, "cut")) cutat = atoi(v[++i]);
    else if (!strcmp(o, "full")) { int k = atoi(v[++i]); uint8_t *m = ngsys.memcard; m[32] = 0x99; m[33] = 0x99; m[34] = 0; m[35] = k; for (int b = 0; b < k; b++) m[64 + 26 - b] = 8; }
    else if (!strcmp(o, "z")) { snd = 1; geo_wr16(0x320000, atoi(v[++i]) << 8); frames(6); printf("Z80 told %s: answers %02x, at %04x, IFF %d\n", v[i], geo_rd8(0x320000), geo_z80_pc(), geo_z80_iff()); }
    else if (!strcmp(o, "clocks")) printf("%llu clocks, %llu waited, %llu reads of the fixed ROM, %llu of the bank, %ld frames; loudest sample after frame 60: %d; watchdog %d\n", clk, waits, rd1, rd2, nfr, loud, wdog);
#ifdef ROBOT
    else if (!strcmp(o, "R")) { Robot r = {rread, rpress, rfr, png, ridle, roff, rcut, rcuts, mvs}; char *sy = v[++i]; int g = atoi(v[++i]), sd = atoi(v[++i]), x = robot_run(&r, sy, g, sd); unsigned cu = rw(sym("cut")), zo = rw(sym("zover"));
      printf("seed %d: texts that touch %u, cut %u, sprites refused %u, two steps %u, heat reduced %u, most sprites %d, on a line %d of 96, video memory too fast %u, watchdog %d, stack %u\n", sd, overl, cu, zo, rw(sym("zearly")), rw(sym("heat_less")), mxall, mxline, vtight, wdog, 0x10F300 - minsp); if (x || overl || cu || zo || wdog || mxline > 96) { puts("BAD seed"); return 1; } }
#endif
    else { printf("command %s?\n", o); return 1; } }
  return 0; }
