/* ordinary C, compiled for ARM and for Thumb, with rt.s under it: prints numbers that must be the same here, in qemu and on the Mac */
typedef unsigned u; typedef unsigned long long ull; typedef long long ll;
#ifdef MAC
#include <stdio.h>
#include <string.h>
static void ch(int c) { putchar(c); }
#else
extern int onqemu; void *memcpy(void *, const void *, unsigned long); void *memmove(void *, const void *, unsigned long); void *memset(void *, int, unsigned long); int memcmp(const void *, const void *, unsigned long);
static void ch(int c) { if (onqemu) *(volatile u *)0x101F1000 = c; else { register int a __asm__("r0") = c; __asm__ volatile("svc #1" : "+r"(a) : : "r1", "memory"); } }
#endif
static void hex(u x) { int i; for (i = 28; i >= 0; i -= 4) ch("0123456789abcdef"[x >> i & 15]); ch('\n'); }
static u rs = 12345; static u rn(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
#define N 20000
static u a[N], b[N]; static unsigned char s[N * 4], z[N * 4]; static short h[N];
static void sort(u *p, int lo, int hi) { int i = lo, j = hi; u m = p[(lo + hi) / 2]; while (i <= j) { while (p[i] < m) i++; while (p[j] > m) j--; if (i <= j) { u t = p[i]; p[i++] = p[j]; p[j--] = t; } } if (lo < j) sort(p, lo, j); if (i < hi) sort(p, i, hi); }
static u sum(const void *q, int n) { const unsigned char *p = q; u c = ~0u; int k; while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); } return ~c; }
static int by(int k, int x) { switch (k) { case 0: return x + 1; case 1: return x * 7; case 2: return x ^ 55; case 3: return x >> 3; case 4: return -x; case 5: return x % 13; case 6: return x / 10; default: return x - k; } }
static int f1(int x) { return x * 3; } static int f2(int x) { return x ^ 99; } static int f3(int x) { return x >> 1; } static int (*const fs[3])(int) = {f1, f2, f3};
#ifndef ROUNDS
#define ROUNDS 1
#endif
int main(void) { int i, j, r; u x, y; ull q; ll t; for (r = 0; r < ROUNDS; r++) {
  for (i = 0; i < N; i++) a[i] = rn(); hex(sum(a, sizeof a)); sort(a, 0, N - 1); for (i = 1; i < N; i++) if (a[i - 1] > a[i]) hex(0xBAD); hex(sum(a, sizeof a));
  x = 0; for (i = 0; i < 20000; i++) { u m = rn(), n = rn() >> (rn() & 31); if (!n) n = 1; x = x * 31 + m / n; x = x * 31 + m % n; { int o = (int)m >> (rn() & 15), p = (int)n; if (p == -1) p = 3; x = x * 31 + o / p; x = x * 31 + o % p; } } hex(x);
  x = 0; for (i = 0; i < 4000; i++) { ull m = (ull)rn() << 32 | rn(), n = ((ull)rn() << 32 | rn()) >> (rn() & 63); if (!n) n = 7; q = m / n; x = x * 31 + (u)q + (u)(q >> 32); q = m % n; x = x * 31 + (u)q + (u)(q >> 32); t = (ll)m / (ll)(n >> 1 | 1); x = x * 31 + (u)t + (u)(t >> 32); t = (ll)m % (ll)(n >> 1 | 1); x = x * 31 + (u)t + (u)(t >> 32); y = rn() & 63; x += (u)(m << y >> 32) ^ (u)(m >> y) ^ (u)((ll)m >> y); } hex(x);
  for (i = 0; i < N * 4; i++) s[i] = rn() >> 9; memset(z, 7, sizeof z); for (i = 0; i < 2000; i++) { u f = rn() % (N * 4 - 300), g = rn() % (N * 4 - 300), n = rn() % 300; if (i % 3) memcpy(z + f, s + g, n); else if (i & 1) memset(z + f, i, n); else memmove(z + f, z + (g % 200 + f > N * 4 - 300 ? f : f + g % 200), n), memmove(z + f + (g & 63), z + f, n & 127); x += memcmp(z + f, s + g, n) == 0; } hex(sum(z, sizeof z)); hex(x);
  for (i = 0; i < N; i++) h[i] = rn(); t = 0; for (j = 0; j < 8; j++) for (i = 0; i + 8 < N; i++) t += (int)h[i] * h[i + j]; hex(t); hex(t >> 32);
  x = 1; for (i = 0; i < 100000; i++) x = by(i & 7, x) + fs[i % 3](x); hex(x);
  memset(b, 0, sizeof b); for (i = 2; i < N; i++) if (!b[i]) for (j = i + i; j < N; j += i) b[j] = i; hex(sum(b, sizeof b)); }
  return 0; }
