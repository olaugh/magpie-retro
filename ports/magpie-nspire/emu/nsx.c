/* nsx [options] PROGRAM.elf [commands]: runs a program of the CX II port. No commands: until it ends. README.md has the list */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include "nspemu.h"
#ifdef ROBOT
#include "robot.h"
#endif
static M *m;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static void check(void) { if (emu_state(m) == EMU_FAULT) { fflush(stdout); fprintf(stderr, "the program broke: %s\n", emu_why(m)); for (int i = 0; i < 15; i++) fprintf(stderr, "r%-2d %08x%s", i, emu_reg(m, i), i % 5 == 4 ? "\n" : "  "); uint32_t o; const char *n = emu_near(m, emu_reg(m, 14), &o); fprintf(stderr, "lr is in %s+%x\n", n ? n : "?", o); exit(3); } }
static void run(int n) { emu_frames(m, n); check(); }
#ifdef ROBOT
static int rrd(unsigned a) { return emu_r8(m, a); } static long rfr(void) { return emu_frame(m); } static void rwr(unsigned a, int v) { emu_w8(m, a, v); } static void rpic(const char *f) { emu_ppm(m, f); }
static void ended(void) { if (emu_state(m) == EMU_EXIT) { printf("the program ended by itself, with %d\n", emu_code(m)); exit(3); } }
static void rpress(int k, int n) { emu_keys(m, k); run(n); if (k) { emu_keys(m, 0); run(n); } ended(); }
#endif
static uint32_t A(const char *s) { uint32_t a; char b[100]; const char *p = strchr(s, '+'); if (p && p - s < 100) { memcpy(b, s, p - s); b[p - s] = 0; if (emu_sym(m, b, &a)) return a + strtoul(p + 1, 0, 0); } if (emu_sym(m, s, &a)) return a; char *e; a = strtoul(s, &e, 16); if (*e || !*s) { fprintf(stderr, "no symbol or address %s\n", s); exit(2); } return a; }
static uint64_t keys(const char *s) { static const char nm[] = "UDLRBCAS"; uint64_t k = 0; if (s[0] == '#') return strtoull(s + 1, 0, 16); for (; *s; s++) { const char *p = strchr(nm, *s); if (!p) { fprintf(stderr, "no key %c\n", *s); exit(2); } k |= 1ull << (p - nm); } return k; }
static int usage(void) { fputs("nsx [-mhz N] [-hz N] [-ram MB] [-base HEX] [-ikb N] [-dkb N] [-ways N] [-lat N] [-word N] [-wr N] [-tlb BYTES] [-svc N] [-disk N] [-blit 0|1|2] [-dir D] [-w] [-q] [-prof CYCLES] [-time] PROGRAM.elf [f N | k KEYS N | h KEYS | s FILE.ppm | b|w|l ADDR | d ADDR N | u ADDR VALUE FRAMES | S FILE | e | x SECONDS | R LEX LVS GAMES SEED]...\n", stderr); return 2; }
int main(int c, char **v) { EmuCfg f; int i = 1, timed = 0, rc = 0; double t0; emu_defaults(&f); f.dir = ".";
  for (; i < c && v[i][0] == '-'; i++) { const char *o = v[i] + 1; if (!strcmp(o, "w")) { f.writable = 1; continue; } if (!strcmp(o, "q")) { f.quiet = 1; continue; } if (!strcmp(o, "time")) { timed = 1; continue; } if (i + 1 >= c) return usage(); const char *a = v[++i]; uint32_t n = strtoul(a, 0, !strcmp(o, "base") ? 16 : 0);
    if (!strcmp(o, "mhz")) f.mhz = n; else if (!strcmp(o, "hz")) f.hz = n; else if (!strcmp(o, "ram")) f.size = n << 20; else if (!strcmp(o, "base")) f.base = n; else if (!strcmp(o, "ikb")) f.ikb = n; else if (!strcmp(o, "dkb")) f.dkb = n; else if (!strcmp(o, "ways")) f.ways = n; else if (!strcmp(o, "lat")) f.lat = n; else if (!strcmp(o, "word")) f.word = n; else if (!strcmp(o, "wr")) f.wr = n; else if (!strcmp(o, "tlb")) f.tlb = n; else if (!strcmp(o, "svc")) f.svc = n; else if (!strcmp(o, "disk")) f.disk = n; else if (!strcmp(o, "blit")) f.blit = n; else if (!strcmp(o, "dir")) f.dir = a; else if (!strcmp(o, "prof")) f.pc_every = n; else return usage(); }
  if (i >= c) return usage(); if (!(m = emu_new(&f))) { fputs("these sizes make no machine\n", stderr); return 2; } if (emu_load(m, v[i])) { fprintf(stderr, "%s\n", emu_why(m)); return 2; } t0 = now(); i++;
  if (i == c) { while (emu_state(m) == EMU_RUNNING) run(600); rc = emu_code(m); }
  for (; i < c; i++) { static const char one[] = "fhsbwlSx", two[] = "kd"; int need = strchr(one, v[i][0]) ? 1 : strchr(two, v[i][0]) ? 2 : v[i][0] == 'u' ? 3 : v[i][0] == 'R' ? 4 : 0; if (!v[i][0] || v[i][1] || i + need >= c) return usage();
    switch (v[i][0]) {
    case 'f': run(atoi(v[++i])); break; case 'h': emu_keys(m, keys(v[++i])); break; case 'k': emu_keys(m, keys(v[i + 1])); run(atoi(v[i + 2])); emu_keys(m, 0); run(4); i += 2; break;
    case 'e': while (emu_state(m) == EMU_RUNNING) run(600); rc = emu_code(m); break; case 'x': { double s = atof(v[++i]); run((int)(s * f.hz)); break; }
    case 's': if (emu_ppm(m, v[++i])) { perror(v[i]); return 2; } break; case 'S': if (emu_symfile(m, v[++i])) { perror(v[i]); return 2; } break;
    case 'b': printf("%02x\n", emu_r8(m, A(v[++i]))); break; case 'w': printf("%04x\n", emu_r16(m, A(v[++i]))); break; case 'l': printf("%08x\n", emu_r32(m, A(v[++i]))); break;
    case 'd': { uint32_t a = A(v[i + 1]); int n = atoi(v[i + 2]); i += 2; while (n-- > 0) { printf("%d ", emu_r16(m, a)); a += 2; } puts(""); break; }
    case 'u': { uint32_t a = A(v[i + 1]); int x = strtol(v[i + 2], 0, 16), most = atoi(v[i + 3]), n = 0; i += 3; while (emu_r8(m, a) != x && n < most && emu_state(m) == EMU_RUNNING) { run(1); n++; } printf("until: %d\n", emu_r8(m, a) == x ? n : -1); break; }
#ifdef ROBOT
    case 'R': { char t[] = "/tmp/nsxsymXXXXXX"; int h = mkstemp(t); Robot q = {rrd, rpress, rfr, 0, 1, rpic, rwr}; if (h < 0) return 2; close(h); if (emu_symfile(m, t)) return 2; rc = robot_run(&q, t, v[i + 1], v[i + 2], atoi(v[i + 3]), atoi(v[i + 4]), 0); unlink(t); i += 4; break; }
#endif
    default: return usage(); } }
  fflush(stdout); if (timed) { double t = now() - t0; emu_stats(m, stderr); fprintf(stderr, "%.3f s here: %.1f times as fast as the machine, busy time %.1f times\n", t, emu_cycles(m) / (f.mhz * 1e6) / t, (emu_cycles(m) - emu_idle(m)) / (f.mhz * 1e6) / t); } if (f.pc_every) emu_profile(m, stderr, 30); emu_free(m); return rc; }
