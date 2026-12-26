/* arm2run: runs one RISC OS application image on an emulated ARM2, with a dozen OS calls done by the host.
 *
 * THIS IS NOT RISC OS. It is a test harness: an ARM2 processor (the ARMv2 instruction set, 26-bit addresses,
 * the flags in R15), flat memory from &8000, and the SWIs listed in do_swi(). Any other SWI, any instruction
 * later than ARMv2, any unaligned word access and any access outside the application's memory stops the run
 * with a message, so a program that plays a whole game here has used nothing else.
 *
 * usage: arm2run [-k KB] [-t timing-file] [-d directory] image
 *   -k   size of the application's memory slot (default 3500)
 *   -t   writes a line at each OS_ReadLine with the ARM2 time since the last one
 *   -d   the directory that is the current directory; "w.2" is then file 2 in directory w
 *
 * Time: counted in 8 MHz ticks as an ARM2 with MEMC takes them. A sequential memory cycle is 1 tick, a
 * non-sequential one 2, an internal cycle 1, and a run of words restarts at each 16-byte boundary. Video
 * and refresh DMA, disc time and the time inside the OS are left out, so a real machine is slower. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

typedef uint32_t u32;
#define BASE 0x8000u
#define PCMASK 0x03fffffcu
#define N_ 0x80000000u
#define Z_ 0x40000000u
#define C_ 0x20000000u
#define V_ 0x10000000u

static uint8_t *ram;                    /* ram[a - BASE] */
static u32 limit, r[16], psr;           /* r[15] holds the address only; psr the flags (I, F and mode are 0) */
static uint64_t ticks, count, last_ticks, swis[64];
static FILE *timing, *file[16];
static char cmdline[256];

static void die(const char *why, u32 v)
{
  fflush(stdout);
  fprintf(stderr, "\narm2run: %s %08x at pc %08x\n", why, v, r[15]);
  for (int i = 0; i < 16; i++) fprintf(stderr, "r%-2d %08x%s", i, r[i], i % 4 == 3 ? "\n" : "  ");
  exit(3);
}

static uint8_t *at(u32 a, u32 n)
{
  if (a < BASE || a + n > limit || a + n < a) die("access outside the application's memory", a);
  return ram + (a - BASE);
}

static u32 load(u32 a)
{
  u32 w;
  if (a & 3) die("unaligned word load", a);
  memcpy(&w, at(a, 4), 4);
  return w;
}

static void store(u32 a, u32 w)
{
  if (a & 3) die("unaligned word store", a);
  memcpy(at(a, 4), &w, 4);
}

static char *str(u32 a, char *to)
{
  int i = 0;
  while (*at(a + i, 1) >= ' ' && i < 255) to[i] = *at(a + i, 1), i++;
  to[i] = 0;
  return to;
}

static void put(int c)
{
  /* what the screen would do: LF moves down, CR goes back; VDU 12 clears, shown here as a rule */
  if (c == 13) return;
  if (c == 12) fputs("---------------- cls\n", stdout); else putchar(c);
}

static void do_swi(u32 n)
{
  char name[256], path[600];
  int xbit = (n & 0x20000) != 0;
  n &= ~0x20000u;
  if (n < 64) swis[n]++;
  psr &= ~V_;
  switch (n) {
  case 0x00: put(r[0] & 255); break;                                    /* OS_WriteC */
  case 0x03: put(10); put(13); break;                                   /* OS_NewLine */
  case 0x06: break;                                                     /* OS_Byte: only 126 is used */
  case 0x0c: {                                                          /* OS_GBPB */
    FILE *f = r[1] < 16 ? file[r[1]] : NULL;
    size_t k;
    if (f == NULL || (r[0] != 2 && r[0] != 4)) die("OS_GBPB arguments", r[0]);
    k = r[0] == 2 ? fwrite(at(r[2], r[3]), 1, r[3], f) : fread(at(r[2], r[3]), 1, r[3], f);
    r[2] += k; r[3] -= k;
    psr = r[3] ? psr | C_ : psr & ~C_;
    break;
  }
  case 0x0d:                                                            /* OS_Find */
    if (r[0] == 0) {
      if (r[1] >= 16 || !file[r[1]]) die("OS_Find close of handle", r[1]);
      fclose(file[r[1]]); file[r[1]] = NULL;
    } else if (r[0] == 0x40 || r[0] == 0x80) {
      int h = 1;
      str(r[1], name);
      snprintf(path, sizeof path, "%s", name);
      for (char *p = path; *p; p++) if (*p == '.') *p = '/'; else if (*p == '/') *p = '.';
      while (h < 16 && file[h]) h++;
      if (h == 16) die("too many files", h);
      file[h] = fopen(path, r[0] == 0x40 ? "rb" : "wb");
      r[0] = file[h] ? h : 0;
    } else die("OS_Find reason", r[0]);
    break;
  case 0x0e: {                                                          /* OS_ReadLine */
    char line[1024];
    size_t k;
    fflush(stdout);
    if (timing) {
      fprintf(timing, "%.3f s, %llu instructions\n", (ticks - last_ticks) / 8e6, (unsigned long long) count);
      fflush(timing);
    }
    if (!fgets(line, sizeof line, stdin)) { fputs("\n", stdout); exit(0); }
    k = strcspn(line, "\r\n");
    if (k > r[1]) k = r[1];
    memcpy(at(r[0], k + 1), line, k);
    *at(r[0] + k, 1) = 13;
    fwrite(line, 1, k, stdout); putchar('\n');                          /* the OS echoes what is typed */
    r[1] = k; psr &= ~C_;
    last_ticks = ticks;
    break;
  }
  case 0x10: r[0] = BASE; r[1] = limit; r[2] = BASE; break;             /* OS_GetEnv */
  case 0x11: fflush(stdout); exit(0);                                   /* OS_Exit */
  default: die(xbit ? "SWI (X) not in this harness" : "SWI not in this harness", n);
  }
}

static u32 reg(int n, u32 ahead) { return n == 15 ? ((r[15] + ahead) & PCMASK) | psr : r[n]; }

static void jump(u32 a) { r[15] = a & PCMASK; ticks += 4; }     /* refill: one N and one S more than 1 S counted */

/* shifter: value, and the carry out in *co */
static u32 shifted(u32 op, u32 *co, u32 ahead)
{
  u32 v, n, c = psr & C_;
  int byreg = (op >> 4) & 1, type = (op >> 5) & 3;
  v = reg(op & 15, ahead);
  n = byreg ? r[(op >> 8) & 15] & 255 : (op >> 7) & 31;
  if (byreg && n == 0) { *co = c; return v; }
  if (!byreg && n == 0) {
    if (type == 0) { *co = c; return v; }
    if (type == 3) { *co = v & 1; return (v >> 1) | (c ? 0x80000000u : 0); }
    n = 32;
  }
  switch (type) {
  case 0:
    *co = n > 32 ? 0 : n == 32 ? v & 1 : (v >> (32 - n)) & 1;
    return n >= 32 ? 0 : v << n;
  case 1:
    *co = n > 32 ? 0 : n == 32 ? v >> 31 : (v >> (n - 1)) & 1;
    return n >= 32 ? 0 : v >> n;
  case 2:
    if (n >= 32) { *co = v >> 31; return v >> 31 ? 0xffffffffu : 0; }
    *co = (v >> (n - 1)) & 1;
    return (u32) ((int32_t) v >> n);
  default:
    n &= 31;
    if (n == 0) { *co = v >> 31; return v; }
    *co = (v >> (n - 1)) & 1;
    return (v >> n) | (v << (32 - n));
  }
}

static int cond(u32 c)
{
  int n = !!(psr & N_), z = !!(psr & Z_), cy = !!(psr & C_), v = !!(psr & V_), t;
  switch (c >> 1) {
  case 0: t = z; break;
  case 1: t = cy; break;
  case 2: t = n; break;
  case 3: t = v; break;
  case 4: t = cy && !z; break;
  case 5: t = n == v; break;
  case 6: t = !z && n == v; break;
  default: t = 1;
  }
  return (c & 1) ? !t : t;
}

static void step(void)
{
  u32 pc = r[15], op = load(pc);
  count++;
  ticks += (pc & 15) == 0 ? 2 : 1;
  if (!cond(op >> 28)) { r[15] = pc + 4; return; }

  if ((op & 0x0f000000) == 0x0f000000) {
    ticks += 4;
    r[15] = pc + 4;
    do_swi(op & 0xffffff);
    return;
  }
  if ((op & 0x0e000000) == 0x0a000000) {                                /* B, BL */
    u32 to = pc + 8 + ((u32) ((int32_t) (op << 8) >> 8) << 2);
    if (op & (1u << 24)) r[14] = ((pc + 4) & PCMASK) | psr;
    jump(to);
    return;
  }
  if ((op & 0x0e000000) == 0x08000000) {                                /* LDM, STM */
    int rn = (op >> 16) & 15, n = __builtin_popcount(op & 0xffff), first = 1;
    u32 base = r[rn], a, end;
    if (n == 0 || rn == 15) die("odd LDM/STM", op);
    end = (op & (1u << 23)) ? base + 4 * n : base - 4 * n;
    a = (op & (1u << 23)) ? base + ((op >> 24) & 1) * 4 : end + (((op >> 24) & 1) ? 0 : 4);
    if ((op & (1u << 22)) && !((op & (1u << 20)) && (op & 0x8000))) die("LDM/STM of user registers", op);
    r[15] = pc + 4;
    ticks += 2 + ((op >> 20) & 1) + 1;                                  /* N, I or the N after, less one */
    if (op & (1u << 20)) {
      if (op & (1u << 21)) r[rn] = end;
      for (int i = 0; i < 16; i++) if (op & (1u << i)) {
        u32 w = load(a);
        a += 4; ticks += (a & 15) == 0 ? 2 : 1;
        if (i == 15) { if (op & (1u << 22)) psr = w & 0xf0000000u; jump(w); } else r[i] = w;
      }
    } else {
      for (int i = 0; i < 16; i++) if (op & (1u << i)) {
        store(a, i == 15 ? ((pc + 12) & PCMASK) | psr : r[i]);
        a += 4; ticks += (a & 15) == 0 ? 2 : 1;
        if (first && (op & (1u << 21))) r[rn] = end;                    /* written back after the first word */
        first = 0;
      }
    }
    return;
  }
  if ((op & 0x0c000000) == 0x04000000) {                                /* LDR, STR */
    int rn = (op >> 16) & 15, rd = (op >> 12) & 15, wb = (op >> 21) & 1;
    u32 co, off, base = rn == 15 ? (pc + 8) & PCMASK : r[rn], a;
    if ((op & (1u << 25)) && (op & 0x10)) die("undefined instruction", op);
    off = (op & (1u << 25)) ? shifted(op & ~0x10u, &co, 8) : op & 0xfff;
    a = (op & (1u << 23)) ? base + off : base - off;
    if (!(op & (1u << 24))) { u32 t = a; a = base; if (wb) die("LDRT/STRT", op); base = t; } else base = a;
    if (rn == 15 && (wb || !(op & (1u << 24)))) die("write back to the pc", op);
    r[15] = pc + 4;
    if (op & (1u << 20)) {
      u32 v = (op & (1u << 22)) ? *at(a, 1) : load(a);
      ticks += 3;
      if (wb || !(op & (1u << 24))) r[rn] = base;
      if (rd == 15) jump(v); else r[rd] = v;
    } else {
      u32 v = rd == 15 ? ((pc + 12) & PCMASK) | psr : r[rd];
      ticks += 3;
      if (op & (1u << 22)) *at(a, 1) = v; else store(a, v);
      if (wb || !(op & (1u << 24))) r[rn] = base;
    }
    return;
  }
  if ((op & 0x0c000000) == 0) {
    int rn = (op >> 16) & 15, rd = (op >> 12) & 15, code = (op >> 21) & 15, s = (op >> 20) & 1;
    u32 a, b, co = !!(psr & C_), v, cin = !!(psr & C_), cout, ov = !!(psr & V_), ahead = 8;
    if ((op & 0x0fc000f0) == 0x90) {                                    /* MUL, MLA: the fields differ */
      u32 m = r[(op >> 8) & 15];
      int d = (op >> 16) & 15, c = 1;
      if (d == 15 || d == (int) (op & 15)) die("MUL with Rd = Rm or pc", op);
      for (u32 t = m >> 2; t; t >>= 2) c++;
      ticks += c > 16 ? 16 : c;
      v = r[op & 15] * m + ((op & (1u << 21)) ? r[(op >> 12) & 15] : 0);
      r[d] = v;
      if (s) psr = (psr & ~(N_ | Z_)) | (v & N_) | (v ? 0 : Z_);
      r[15] = pc + 4;
      return;
    }
    if (!(op & (1u << 25)) && (op & 0x90) == 0x90) die("instruction later than ARMv2 (halfword, long multiply or SWP)", op);
    if (!s && code >= 8 && code <= 11) die("instruction later than ARMv2 (MRS, MSR or BX)", op);
    if (!(op & (1u << 25)) && (op & 0x10)) { ahead = 12; ticks++; }
    a = rn == 15 ? (pc + ahead) & PCMASK : r[rn];
    if (op & (1u << 25)) {
      u32 n = (op >> 7) & 30;
      b = op & 255;
      if (n) { b = (b >> n) | (b << (32 - n)); co = b >> 31; }
    } else {
      b = shifted(op, &co, ahead);
      co = !!co;
    }
    cout = co;
#define ADD(x, y, k) do { uint64_t t = (uint64_t) (x) + (y) + (k); v = (u32) t; cout = (u32) (t >> 32); ov = ((~((x) ^ (y)) & ((x) ^ v)) >> 31) & 1; } while (0)
    switch (code) {
    case 0: case 8: v = a & b; break;
    case 1: case 9: v = a ^ b; break;
    case 2: case 10: ADD(a, ~b, 1); break;
    case 3: ADD(b, ~a, 1); break;
    case 4: case 11: ADD(a, b, 0); break;
    case 5: ADD(a, b, cin); break;
    case 6: ADD(a, ~b, cin); break;
    case 7: ADD(b, ~a, cin); break;
    case 12: v = a | b; break;
    case 13: v = b; break;
    case 14: v = a & ~b; break;
    default: v = ~b;
    }
    r[15] = pc + 4;
    if (code >= 8 && code <= 11) {
      if (rd == 15) psr = v & 0xf0000000u;                              /* TEQP and its kin */
      else psr = (v & N_) | (v ? 0 : Z_) | (cout ? C_ : 0) | (ov ? V_ : 0);
      return;
    }
    if (rd == 15) { if (s) psr = v & 0xf0000000u; jump(v); return; }
    r[rd] = v;
    if (s) psr = (v & N_) | (v ? 0 : Z_) | (cout ? C_ : 0) | (ov ? V_ : 0);
    return;
  }
  die("coprocessor or undefined instruction", op);
}

static void report(void)
{
  if (timing) fprintf(timing, "end: %.3f s in all, %llu instructions\n", ticks / 8e6, (unsigned long long) count);
}

int main(int argc, char **argv)
{
  int c;
  u32 kb = 3500;
  FILE *f;
  size_t n;
  const char *dir = NULL;
  while ((c = getopt(argc, argv, "k:t:d:")) != -1) switch (c) {
    case 'k': kb = atoi(optarg); break;
    case 't': timing = fopen(optarg, "w"); break;
    case 'd': dir = optarg; break;
    default: return 2;
  }
  if (optind >= argc || !(f = fopen(argv[optind], "rb"))) { fprintf(stderr, "usage: arm2run [-k KB] [-t file] [-d dir] image\n"); return 2; }
  limit = BASE + kb * 1024;
  ram = calloc(kb, 1024);
  /* fill free memory with a value that is not zero, as memory on a real machine is not clean */
  memset(ram, 0xa5, kb * 1024);
  n = fread(ram, 1, kb * 1024, f);
  fclose(f);
  if (n < 128) return 2;
  if (dir && chdir(dir) != 0) { perror(dir); return 2; }
  strcpy(cmdline, "scrab");
  atexit(report);
  r[15] = BASE;
  r[13] = 0;
  r[14] = BASE;
  for (;;) step();
}
