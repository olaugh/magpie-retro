/* A copy of tools/robot/robot.c (24 December 2026) with one word more, serve: from there on the commands come from the standard input, each answered by a line "ok", and
   "read ADDRESS N" sends N bytes of memory. That is how referee.c plays. The program's log then goes to the standard error output.
   The robot's script: see robot.h and ../TOOLS.md. Only the C library is used. */
#include "robot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
int robot_stepping; static int serving;
#define MAXC 4096
static char *cmd[MAXC]; static int ncmd, at, line[MAXC];
static int64_t frame, wake; static int stage;           /* of the command under way */
static uint32_t hdr, base; static uint32_t got; static char *logb; static size_t logn, logat, logcap; static FILE *logf_;
/* symbols, from nm: addresses from the start of the text */
typedef struct { uint32_t a; char *n; int64_t clk; int64_t cnt; } Sym; static Sym *sym; static int nsym;
typedef struct { char *a, *b; uint32_t pa, pb; int64_t t, sum, min, max; long n; int on; } Clk; static Clk clk[32]; static int nclk;
static int prof; static int64_t lastclk, other, total; static int lastsym = -1;

static uint32_t rd32(uint32_t a) { return (uint32_t)rh_read(a) << 24 | rh_read(a + 1) << 16 | rh_read(a + 2) << 8 | rh_read(a + 3); }
static int rd16(uint32_t a) { return (int16_t)(rh_read(a) << 8 | rh_read(a + 1)); }
/* the program's log: "M68KLOG1", the text's address, the buffer, its size, bytes written so far, the pointer's x and y (common/tlog.h) */
static int isheader(uint32_t a) { static const char m[9] = "M68KLOG1"; int i; for (i = 0; i < 8; i++) if (rh_read(a + i) != m[i]) return 0; return 1; }
static void look(void) { uint32_t w, size, buf;
  if (hdr && !isheader(hdr)) { fprintf(stderr, "robot: frame %lld: the program has gone\n", (long long)frame); hdr = 0; if (serving) rh_shot("gone.png"); }
  if (!hdr && frame % 5 == 0) { int i; uint32_t a; for (i = 0; rh_ram[i][1] && !hdr; i++) for (a = rh_ram[i][0]; a < rh_ram[i][1]; a += 2) if (rh_read(a) == 'M' && isheader(a)) { hdr = a; break; }
    if (hdr) { base = rd32(hdr + 8); got = 0; fprintf(stderr, "robot: frame %lld: a program at %06x, its log at %06x\n", (long long)frame, base, hdr); } }
  if (!hdr) return;
  buf = rd32(hdr + 12); size = rd32(hdr + 16); w = rd32(hdr + 20); if (!size || w - got > 0x1000000) return; if (w - got > size) { fprintf(stderr, "robot: %u bytes of the log were lost\n", w - got - size); got = w - size; }
  while (got != w) { char c = rh_read(buf + got++ % size); if (logn + 1 >= logcap) { logcap = logcap * 2 + 4096; logb = realloc(logb, logcap); } logb[logn++] = c; logb[logn] = 0; if (logf_) fputc(c, logf_); fputc(c, serving ? stderr : stdout); }
  if (logf_) fflush(logf_); fflush(stdout); }

typedef struct { const char *n; int st, am; } Key;
static const Key keys[] = { {"esc",0x01,0x45},{"return",0x1C,0x44},{"space",0x39,0x40},{"tab",0x0F,0x42},{"backspace",0x0E,0x41},{"delete",0x53,0x46},{"up",0x48,0x4C},{"down",0x50,0x4D},{"left",0x4B,0x4F},{"right",0x4D,0x4E},{"help",0x62,0x5F},{"undo",0x61,-1},{"insert",0x52,-1},{"home",0x47,-1},
 {"shift",0x2A,0x60},{"rshift",0x36,0x61},{"ctrl",0x1D,0x63},{"alt",0x38,0x64},{"lamiga",-1,0x66},{"ramiga",-1,0x67},{"caps",0x3A,0x62},{"enter",0x72,0x43},{"home",0x47,-1},
 {"f1",0x3B,0x50},{"f2",0x3C,0x51},{"f3",0x3D,0x52},{"f4",0x3E,0x53},{"f5",0x3F,0x54},{"f6",0x40,0x55},{"f7",0x41,0x56},{"f8",0x42,0x57},{"f9",0x43,0x58},{"f10",0x44,0x59},{0,0,0} };
static const char rows[4][13] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'", "zxcvbnm,./"}; static const int rst[4] = {0x02, 0x10, 0x1E, 0x2C}, ram_[4] = {0x01, 0x10, 0x20, 0x31};
static const char shifted[] = "!1@2#3$4%5^6&7*8(9)0_-+={[}]:;\"'<,>.?/";
/* a key by its name or character; *sh if it needs the shift key. A US keyboard */
static int keycode(const char *s, int *sh) { int i; const char *p; char c; *sh = 0; if (s[0] && !s[1]) { c = s[0]; if (isupper((unsigned char)c)) { *sh = 1; c = tolower(c); } else for (p = shifted; *p; p += 2) if (*p == c) { *sh = 1; c = p[1]; break; }
    if (c == ' ') return rh_amiga ? 0x40 : 0x39; for (i = 0; i < 4; i++) if ((p = strchr(rows[i], c)) && c) return (rh_amiga ? ram_ : rst)[i] + (int)(p - rows[i]); return -1; }
  for (i = 0; keys[i].n; i++) if (!strcmp(keys[i].n, s)) return rh_amiga ? keys[i].am : keys[i].st; if (s[0] == '0' && s[1] == 'x') return (int)strtol(s, 0, 16); return -1; }

static int bysym(const void *a, const void *b) { uint32_t x = ((const Sym *)a)->a, y = ((const Sym *)b)->a; return x < y ? -1 : x > y; }
static int loadsym(const char *f) { FILE *p = fopen(f, "r"); char l[512], n[400], t; unsigned a; if (!p) return -1; while (fgets(l, sizeof l, p)) if (sscanf(l, "%x %c %399s", &a, &t, n) == 3 && (t == 'T' || t == 't') && n[0] != '.') { sym = realloc(sym, (nsym + 1) * sizeof *sym); sym[nsym].a = a; sym[nsym].n = strdup(n); sym[nsym].clk = sym[nsym].cnt = 0; nsym++; } fclose(p); qsort(sym, nsym, sizeof *sym, bysym); return 0; }
static uint32_t addr(const char *s) { int i; if (isdigit((unsigned char)*s)) return (uint32_t)strtoul(s, 0, 0); for (i = 0; i < nsym; i++) if (!strcmp(sym[i].n, s)) return base + sym[i].a; fprintf(stderr, "robot: no symbol %s\n", s); return 0xFFFFFFFF; }
void robot_step(uint32_t pc) { int64_t c = rh_clock(); int i;
  if (prof) { int64_t d = c - lastclk; lastclk = c; total += d; if (lastsym >= 0) sym[lastsym].clk += d; else other += d;
    { uint32_t r = pc - base; int lo = 0, hi = nsym; if (r >= 0x200000 || !nsym || r < sym[0].a || (r > sym[nsym - 1].a + 0x2000)) lastsym = -1; else { while (hi - lo > 1) { int m = (lo + hi) / 2; if (sym[m].a <= r) lo = m; else hi = m; } lastsym = lo; if (sym[lo].a == r) sym[lo].cnt++; } } }
  for (i = 0; i < nclk; i++) { Clk *k = clk + i; if (k->on && pc == k->pb) { int64_t d = c - k->t; k->on = 0; k->sum += d; if (!k->n || d < k->min) k->min = d; if (d > k->max) k->max = d; k->n++; } if (pc == k->pa && !k->on) { k->on = 1; k->t = c; } } }
static int byclk(const void *a, const void *b) { int64_t x = (*(Sym *const *)a)->clk, y = (*(Sym *const *)b)->clk; return x < y ? 1 : x > y ? -1 : 0; }
static void report(void) { int i; double mhz = rh_amiga ? 7.09379 : 8.021247;
  for (i = 0; i < nclk; i++) { Clk *k = clk + i; printf("robot: %s to %s: %ld times", k->a, k->b, k->n); if (k->n) printf(", clocks: mean %.1f least %lld most %lld, mean %.3f ms", (double)k->sum / k->n, (long long)k->min, (long long)k->max, (double)k->sum / k->n / mhz / 1000); printf("\n"); }
  if (total) { Sym **o = malloc(nsym * sizeof *o); printf("robot: profile of %lld clocks (%.3f s)\n   clocks   share    calls   clocks/call\n", (long long)total, total / mhz / 1e6); for (i = 0; i < nsym; i++) o[i] = sym + i; qsort(o, nsym, sizeof *o, byclk);
    for (i = 0; i < nsym && i < 30 && o[i]->clk; i++) printf("%10lld  %5.1f%% %8lld %10.0f  %s\n", (long long)o[i]->clk, 100.0 * o[i]->clk / total, (long long)o[i]->cnt, o[i]->cnt ? (double)o[i]->clk / o[i]->cnt : 0., o[i]->n); printf("%10lld  %5.1f%%  elsewhere (the system, interrupts)\n", (long long)other, 100.0 * other / total); free(o); }
  fflush(stdout); }

int robot_load(const char *f) { FILE *p = fopen(f, "r"); char l[1024]; int n = 0; if (!p) { fprintf(stderr, "robot: no script %s\n", f); return -1; }
  while (fgets(l, sizeof l, p)) { char *s = l, *e; n++; while (isspace((unsigned char)*s)) s++; e = s + strlen(s); while (e > s && isspace((unsigned char)e[-1])) *--e = 0; if (!*s || *s == '#') continue; if (ncmd == MAXC) return -1; line[ncmd] = n; cmd[ncmd++] = strdup(s); } fclose(p); return 0; }
static int finished;
static void die(const char *why) { fprintf(stderr, "robot: line %d, %s: %s\n", line[at], cmd[at], why); report(); rh_quit(2); finished = 1; }
/* the text between quotes, and what follows it */
static char *quoted(char *s, char **rest) { static char b[512]; char *e; if (*s != '"') { snprintf(b, sizeof b, "%s", s); *rest = s + strlen(s); return b; } e = strchr(s + 1, '"'); if (!e) e = s + strlen(s); snprintf(b, sizeof b, "%.*s", (int)(e - s - 1), s + 1); *rest = *e ? e + 1 : e; return b; }
static int press(int code, int sh, int hold) { /* one key: down, held, up, a pause; 1 when done */
  if (stage == 0) { if (sh) rh_key(rh_amiga ? 0x60 : 0x2A, 1); stage = sh ? 1 : 2; wake = frame + (sh ? 2 : 0); if (sh) return 0; }
  if (stage == 1) stage = 2; if (stage == 2) { rh_key(code, 1); stage = 3; wake = frame + hold; return 0; }
  if (stage == 3) { rh_key(code, 0); stage = 4; wake = frame + 2; return 0; } if (stage == 4) { if (sh) rh_key(rh_amiga ? 0x60 : 0x2A, 0); stage = 5; wake = frame + 1; return 0; } stage = 0; return 1; }
static int64_t deadline; static int left[2], typed;
/* returns 1 when the command is done */
static int run(char *c) { char w[32] = "", a[256] = "", b[256] = "", d[256] = ""; char *arg = c, *rest; int n, sh;
  n = sscanf(c, "%31s %255s %255s %255s", w, a, b, d); while (*arg && !isspace((unsigned char)*arg)) arg++; while (isspace((unsigned char)*arg)) arg++;
#define IS(x) (!strcmp(w, x))
  if (IS("wait")) { if (!stage) { stage = 1; wake = frame + atoi(a); return 0; } stage = 0; return 1; }
  if (IS("until") || IS("expect")) { char *t = quoted(arg, &rest), *p; int64_t lim = *rest ? atoi(rest) : 3000; if (!stage) { stage = 1; deadline = frame + (IS("expect") ? 0 : lim); }
    p = logb ? strstr(logb + logat, t) : 0; if (p) { logat = p - logb + strlen(t); stage = 0; return 1; } if (frame >= deadline) { rh_shot("timeout.png"); die("not in the log in time (picture: timeout.png)"); } return 0; }
  if (IS("key") || IS("keydown") || IS("keyup")) { int k = keycode(a, &sh); if (k < 0) { die("no such key"); return 0; } if (IS("key")) return press(k, sh, n > 2 ? atoi(b) : 3); rh_key(k, IS("keydown")); return 1; }
  if (IS("type")) { char s[2] = {arg[typed], 0}; int k; if (!s[0]) { typed = 0; return 1; } k = keycode(s, &sh); if (k < 0) { die("no such key"); return 0; } if (press(k, sh, 3)) typed++; return 0; }
  if (IS("mouse")) { int dx, dy; if (!stage) { stage = 1; left[0] = atoi(a); left[1] = atoi(b); } if (!left[0] && !left[1]) { stage = 0; wake = frame + 2; return 1; }
    dx = left[0] > 30 ? 30 : left[0] < -30 ? -30 : left[0]; dy = left[1] > 30 ? 30 : left[1] < -30 ? -30 : left[1]; left[0] -= dx; left[1] -= dy; rh_mouse(dx, dy); wake = frame + 1; return 0; }
  if (IS("at")) { int x = atoi(a), y = atoi(b), dx, dy; if (!hdr) { die("no program tells where the pointer is"); return 0; } if (!stage) { stage = 1; deadline = frame + 300; } dx = x - rd16(hdr + 24); dy = y - rd16(hdr + 26); if (!dx && !dy) { stage = 0; return 1; } if (frame > deadline && serving) { stage = 0; return 1; } if (frame > deadline) { die("the pointer did not get there"); return 0; }
    /* half of the way each time where a system may speed it up */
    if (dx > 1 || dx < -1) dx /= 2; if (dy > 1 || dy < -1) dy /= 2; if (dx > 30) dx = 30; if (dx < -30) dx = -30; if (dy > 30) dy = 30; if (dy < -30) dy = -30; rh_mouse(dx, dy); wake = frame + 4; return 0; }
  if (IS("button")) { rh_button(a[0] == 'r', !strcmp(b, "down")); wake = frame + 3; return 1; }
  if (IS("click")) { if (!stage) { rh_button(a[0] == 'r', 1); stage = 1; wake = frame + 4; return 0; } rh_button(a[0] == 'r', 0); stage = 0; wake = frame + 4; return 1; }
  if (IS("shot")) { if (!stage) { stage = 1; wake = frame + 2; return 0; } stage = 0; rh_shot(a); return 1; }     /* what was drawn just now has been shown by then */
  if (IS("log")) { logf_ = fopen(a, "w"); if (logf_ && logn) fwrite(logb, 1, logn, logf_); return 1; }
  if (IS("say")) { printf("robot: frame %lld, clock %lld: %s\n", (long long)frame, (long long)rh_clock(), arg); fflush(stdout); return 1; }
  if (IS("dump")) { uint32_t p = addr(a), k = (uint32_t)strtoul(b, 0, 0), i; FILE *o = fopen(d, "wb"); if (!o) { die("cannot write"); return 0; } for (i = 0; i < k; i++) { int v = rh_read(p + i); fputc(v < 0 ? 0 : v, o); } fclose(o); return 1; }
  if (IS("poke")) { rh_write(addr(a), (uint8_t)strtoul(b, 0, 0)); return 1; }
  if (IS("sym")) { if (loadsym(a)) die("no such file"); return 1; }
  if (IS("clock")) { if (nclk < 32) { Clk *k = clk + nclk++; memset(k, 0, sizeof *k); k->a = strdup(a); k->b = strdup(b); k->pa = addr(a); k->pb = addr(b); robot_stepping = 1; } return 1; }
  if (IS("profile")) { prof = !strcmp(a, "on"); if (prof) { lastclk = rh_clock(); lastsym = -1; } robot_stepping = prof || nclk; return 1; }
  if (IS("report")) { report(); return 1; }
  if (IS("quit")) { report(); rh_quit(atoi(a)); finished = 1; return 0; }
  die("not a word of the script"); return 0; }
static void serve(void) { static char l[1024]; static int busy; for (;;) { if (frame < wake) return; if (!busy) { char *e; if (!fgets(l, sizeof l, stdin)) { finished = 1; rh_quit(0); return; } e = l + strlen(l); while (e > l && isspace((unsigned char)e[-1])) *--e = 0; busy = 1; stage = 0; }
    if (!strncmp(l, "read ", 5)) { char w[128]; unsigned n = 0, i; uint32_t p; sscanf(l + 5, "%127s %u", w, &n); p = addr(w); for (i = 0; i < n; i++) { int v = rh_read(p + i); putchar(v < 0 ? 0 : v); } fflush(stdout); busy = 0; continue; }
    if (!strcmp(l, "frame")) { printf("%lld %lld\n", (long long)frame, (long long)rh_clock()); fflush(stdout); busy = 0; continue; }
    if (!strcmp(l, "base")) { printf("%u\n", hdr ? base : 0); fflush(stdout); busy = 0; continue; }
    if (run(l)) { busy = 0; puts("ok"); fflush(stdout); } else { if (finished) return; if (frame >= wake) return; } } }
void robot_frame(void) { int guard = 100; if (finished) return; frame++; look(); if (serving) { serve(); return; } while (!finished && at < ncmd && frame >= wake && guard--) { if (!strcmp(cmd[at], "serve")) { serving = 1; serve(); return; } if (run(cmd[at])) at++; } if (at == ncmd && ncmd && !finished) { finished = 1; report(); rh_quit(0); } }

/* a PNG without compression */
static uint32_t crct[256]; static uint32_t crc(uint32_t c, const uint8_t *p, size_t n) { while (n--) c = crct[(c ^ *p++) & 255] ^ c >> 8; return c; }
static void be(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *t, const uint8_t *d, size_t n) { uint8_t b[8]; uint32_t c; be(b, (uint32_t)n); memcpy(b + 4, t, 4); fwrite(b, 1, 8, f); fwrite(d, 1, n, f); c = crc(crc(~0u, b + 4, 4), d, n); be(b, ~c); fwrite(b, 1, 4, f); }
int robot_png(const char *path, int w, int h, const uint8_t *rgb) { FILE *f = fopen(path, "wb"); uint8_t hd[13], *z; size_t raw = (size_t)(w * 3 + 1) * h, i, o = 2, k; uint32_t a = 1, b = 0, c; int y, j; uint8_t *r; if (!f) { fprintf(stderr, "robot: cannot write %s\n", path); return -1; }
  for (i = 0; i < 256; i++) { c = (uint32_t)i; for (j = 0; j < 8; j++) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1; crct[i] = c; }
  r = malloc(raw); for (y = 0; y < h; y++) { r[(size_t)y * (w * 3 + 1)] = 0; memcpy(r + (size_t)y * (w * 3 + 1) + 1, rgb + (size_t)y * w * 3, w * 3); }
  z = malloc(raw + raw / 65535 * 5 + 16); z[0] = 0x78; z[1] = 1; for (i = 0; i < raw; i += k) { k = raw - i > 65535 ? 65535 : raw - i; z[o] = i + k == raw; z[o + 1] = k; z[o + 2] = k >> 8; z[o + 3] = ~k; z[o + 4] = ~k >> 8; memcpy(z + o + 5, r + i, k); o += 5 + k; }
  for (i = 0; i < raw; i++) { a = (a + r[i]) % 65521; b = (b + a) % 65521; } be(z + o, b << 16 | a); o += 4;
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); be(hd, w); be(hd + 4, h); hd[8] = 8; hd[9] = 2; hd[10] = hd[11] = hd[12] = 0; chunk(f, "IHDR", hd, 13); chunk(f, "IDAT", z, o); chunk(f, "IEND", hd, 0); free(r); free(z); fclose(f); return 0; }
