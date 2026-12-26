/* The little of C's library that the game wants */
#include "libc.h"
typedef unsigned char B; typedef unsigned W __attribute__((may_alias)); typedef unsigned long long U64; typedef long long S64;
void *memcpy(void *t, const void *f, size_t n) { B *a = t; const B *b = f; if (n >= 8 && (((unsigned)a ^ (unsigned)b) & 3) == 0) { while ((unsigned)a & 3) { *a++ = *b++; n--; } while (n >= 16) { W p = ((const W *)b)[0], q = ((const W *)b)[1], r = ((const W *)b)[2], s = ((const W *)b)[3]; ((W *)a)[0] = p; ((W *)a)[1] = q; ((W *)a)[2] = r; ((W *)a)[3] = s; a += 16; b += 16; n -= 16; } while (n >= 4) { *(W *)a = *(const W *)b; a += 4; b += 4; n -= 4; } }
  while (n--) { *a++ = *b++; __asm__(""); } return t; }
void *memmove(void *t, const void *f, size_t n) { B *a = t; const B *b = f; if (a <= b || a >= b + n) return memcpy(t, f, n); while (n--) { a[n] = b[n]; __asm__(""); } return t; }
void *memset(void *t, int c, size_t n) { B *a = t; if (n >= 8) { W v = (B)c * 0x01010101u; while ((unsigned)a & 3) { *a++ = c; n--; } while (n >= 16) { ((W *)a)[0] = v; ((W *)a)[1] = v; ((W *)a)[2] = v; ((W *)a)[3] = v; a += 16; n -= 16; } while (n >= 4) { *(W *)a = v; a += 4; n -= 4; } } while (n--) { *a++ = c; __asm__(""); } return t; }
int memcmp(const void *x, const void *y, size_t n) { const B *a = x, *b = y; for (; n--; a++, b++) if (*a != *b) return *a - *b; return 0; }
size_t strlen(const char *s) { const char *p = s; while (*p) p++; return p - s; }
char *strcpy(char *t, const char *f) { char *r = t; while ((*t++ = *f++) != 0) ; return r; }
char *strncpy(char *t, const char *f, size_t n) { char *r = t; while (n && (*t++ = *f)) { f++; n--; } while (n-- > 1) *t++ = 0; return r; }
char *strcat(char *t, const char *f) { strcpy(t + strlen(t), f); return t; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (B)*a - (B)*b; }
int strncmp(const char *a, const char *b, size_t n) { while (n && *a && *a == *b) a++, b++, n--; return n ? (B)*a - (B)*b : 0; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; } }
/* 64 bits by 64: the chip divides 32 by 32 */
U64 __udivmoddi4(U64 n, U64 d, U64 *r) { U64 q = 0; if (!(n >> 32) && !(d >> 32)) { unsigned a = n, b = d; if (r) *r = a % b; return a / b; }
  if (!(d >> 32)) { unsigned b = d, h = n >> 32, l = n, i, qh = h / b, ql = 0; h %= b; if (b < 65536) { unsigned t = h << 16 | l >> 16; ql = t / b << 16; t = (t % b) << 16 | (l & 65535); ql |= t / b; h = t % b; } else for (i = 0; i < 32; i++) { unsigned c = h >> 31; h = h << 1 | l >> 31; l <<= 1; ql <<= 1; if (c || h >= b) { h -= b; ql |= 1; } } if (r) *r = h; return (U64)qh << 32 | ql; }
  { int k = 0; while (d <= n && !(d >> 63)) { d <<= 1; k++; } if (d > n) { if (k) { d >>= 1; k--; } else { if (r) *r = n; return 0; } } for (; k >= 0; k--, d >>= 1) { q <<= 1; if (n >= d) { n -= d; q |= 1; } } if (r) *r = n; return q; } }
U64 __udivdi3(U64 n, U64 d) { return __udivmoddi4(n, d, 0); } U64 __umoddi3(U64 n, U64 d) { U64 r; __udivmoddi4(n, d, &r); return r; }
S64 __divdi3(S64 n, S64 d) { U64 q = __udivmoddi4(n < 0 ? -(U64)n : n, d < 0 ? -(U64)d : d, 0); return (n < 0) != (d < 0) ? -q : q; } S64 __moddi3(S64 n, S64 d) { U64 r; __udivmoddi4(n < 0 ? -(U64)n : n, d < 0 ? -(U64)d : d, &r); return n < 0 ? -r : r; }
/* clang asks for these when it saves space */
U64 __ashldi3(U64 a, int n) { unsigned h = a >> 32, l = a; if (n >= 32) { h = l << (n - 32); l = 0; } else if (n) { h = h << n | l >> (32 - n); l <<= n; } return (U64)h << 32 | l; }
U64 __lshrdi3(U64 a, int n) { unsigned h = a >> 32, l = a; if (n >= 32) { l = h >> (n - 32); h = 0; } else if (n) { l = l >> n | h << (32 - n); h >>= n; } return (U64)h << 32 | l; }
S64 __ashrdi3(S64 a, int n) { int h = (unsigned)((U64)a >> 32); unsigned l = (unsigned)a; if (n >= 32) { l = h >> (n - 32); h >>= 31; } else if (n) { l = l >> n | (unsigned)h << (32 - n); h >>= n; } return (S64)((U64)(unsigned)h << 32 | l); }
/* %d %u %x %c %s %l and widths, 0 and '.' with texts */
int vsprintf(char *t, const char *f, va_list a) { char *o = t, b[24]; for (; *f; f++) { int w = 0, z = 0, m = -1, l = 0, n, neg, left = 0; const char *s; U64 v; if (*f != '%') { *o++ = *f; continue; } f++; if (*f == '-') { left = 1; f++; } if (*f == '0') { z = 1; f++; } while (*f >= '0' && *f <= '9') w = w * 10 + *f++ - '0'; if (*f == '.') { f++; m = 0; while (*f >= '0' && *f <= '9') m = m * 10 + *f++ - '0'; } while (*f == 'l') { l++; f++; }
    if (*f == 's') { s = va_arg(a, const char *); if (!s) s = "(null)"; for (n = 0; s[n] && n != m; n++) ; } else if (*f == 'c') { b[0] = (char)va_arg(a, int); s = b; n = 1; } else if (*f == '%') { s = "%"; n = 1; }
    else { char *q = b + 24; unsigned r = *f == 'x' ? 16 : 10; neg = 0; if (l > 1) v = va_arg(a, U64); else if (*f == 'd') { long d = va_arg(a, long); neg = d < 0; v = neg ? -(S64)d : d; } else v = (unsigned)va_arg(a, unsigned); if (l > 1 && *f == 'd' && (S64)v < 0) { neg = 1; v = -v; } if (v >> 32) do { unsigned d = (unsigned)(v % r); *--q = d < 10 ? '0' + d : 'a' + d - 10; v /= r; } while (v); else { unsigned y = v; do { unsigned d = y % r; *--q = d < 10 ? '0' + d : 'a' + d - 10; y /= r; } while (y); } if (neg) { if (z) { *o++ = '-'; w--; } else *--q = '-'; } s = q; n = b + 24 - q; }
    if (!left) for (; w > n; w--) *o++ = z ? '0' : ' '; memcpy(o, s, n); o += n; if (left) for (; w > n; w--) *o++ = ' '; } *o = 0; return o - t; }
int sprintf(char *t, const char *f, ...) { va_list a; int n; va_start(a, f); n = vsprintf(t, f, a); va_end(a); return n; }
