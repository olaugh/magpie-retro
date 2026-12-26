/* The little of C's library that the game wants */
#include "libc.h"
typedef unsigned char B; typedef unsigned long long D __attribute__((may_alias)); typedef unsigned W;
void *memcpy(void *t, const void *f, size_t n) { B *a = t; const B *b = f; if (n >= 16 && (((W)a ^ (W)b) & 7) == 0) { while ((W)a & 7) { *a++ = *b++; n--; } while (n >= 32) { D p = ((const D *)b)[0], q = ((const D *)b)[1], r = ((const D *)b)[2], s = ((const D *)b)[3]; ((D *)a)[0] = p; ((D *)a)[1] = q; ((D *)a)[2] = r; ((D *)a)[3] = s; a += 32; b += 32; n -= 32; } while (n >= 8) { *(D *)a = *(const D *)b; a += 8; b += 8; n -= 8; } }
  while (n--) { *a++ = *b++; __asm__(""); } return t; }
void *memmove(void *t, const void *f, size_t n) { B *a = t; const B *b = f; if (a <= b || a >= b + n) return memcpy(t, f, n); while (n--) { a[n] = b[n]; __asm__(""); } return t; }
void *memset(void *t, int c, size_t n) { B *a = t; if (n >= 16) { D v = (B)c * 0x0101010101010101ull; while ((W)a & 7) { *a++ = c; n--; } while (n >= 32) { ((D *)a)[0] = v; ((D *)a)[1] = v; ((D *)a)[2] = v; ((D *)a)[3] = v; a += 32; n -= 32; } while (n >= 8) { *(D *)a = v; a += 8; n -= 8; } } while (n--) { *a++ = c; __asm__(""); } return t; }
int memcmp(const void *x, const void *y, size_t n) { const B *a = x, *b = y; for (; n--; a++, b++) if (*a != *b) return *a - *b; return 0; }
size_t strlen(const char *s) { const char *p = s; while (*p) p++; return p - s; }
char *strcpy(char *t, const char *f) { char *r = t; while ((*t++ = *f++) != 0) ; return r; }
char *strncpy(char *t, const char *f, size_t n) { char *r = t; while (n && (*t++ = *f)) { f++; n--; } while (n-- > 1) *t++ = 0; return r; }
char *strcat(char *t, const char *f) { strcpy(t + strlen(t), f); return t; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (B)*a - (B)*b; }
int strncmp(const char *a, const char *b, size_t n) { while (n && *a && *a == *b) a++, b++, n--; return n ? (B)*a - (B)*b : 0; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; } }
/* %d %u %x %c %s %l and widths, 0 and '.' with texts; %f for the tests */
int vsprintf(char *t, const char *f, va_list a) { char *o = t, b[24]; for (; *f; f++) { int w = 0, z = 0, m = -1, l = 0, n, neg, left = 0; const char *s; unsigned long long v; if (*f != '%') { *o++ = *f; continue; } f++; if (*f == '-') { left = 1; f++; } if (*f == '0') { z = 1; f++; } while (*f >= '0' && *f <= '9') w = w * 10 + *f++ - '0'; if (*f == '.') { f++; m = 0; while (*f >= '0' && *f <= '9') m = m * 10 + *f++ - '0'; } while (*f == 'l') { l++; f++; }
    if (*f == 's') { s = va_arg(a, const char *); if (!s) s = "(null)"; for (n = 0; s[n] && n != m; n++) ; } else if (*f == 'c') { b[0] = (char)va_arg(a, int); s = b; n = 1; } else if (*f == '%') { s = "%"; n = 1; }
    else if (*f == 'f') { double d = va_arg(a, double); char *q = b + 24; int i; if (m < 0) m = 2; neg = d < 0; if (neg) d = -d; for (i = 0; i < m; i++) d *= 10; v = (unsigned long long)(d + 0.5); for (i = 0; i < m; i++) { *--q = '0' + (int)(v % 10); v /= 10; } if (m) *--q = '.'; do { *--q = '0' + (int)(v % 10); v /= 10; } while (v); if (neg) *--q = '-'; s = q; n = b + 24 - q; }
    else { char *q = b + 24; unsigned r = *f == 'x' ? 16 : 10; neg = 0; if (l > 1) v = va_arg(a, unsigned long long); else if (*f == 'd') { long d = va_arg(a, long); neg = d < 0; v = neg ? -(long long)d : d; } else v = (unsigned)va_arg(a, unsigned); if (l > 1 && *f == 'd' && (long long)v < 0) { neg = 1; v = -v; } do { unsigned d = (unsigned)(v % r); *--q = d < 10 ? '0' + d : 'a' + d - 10; v /= r; } while (v); if (neg) { if (z) { *o++ = '-'; w--; } else *--q = '-'; } s = q; n = b + 24 - q; }
    if (!left) for (; w > n; w--) *o++ = z ? '0' : ' '; memcpy(o, s, n); o += n; if (left) for (; w > n; w--) *o++ = ' '; } *o = 0; return o - t; }
int sprintf(char *t, const char *f, ...) { va_list a; int n; va_start(a, f); n = vsprintf(t, f, a); va_end(a); return n; }
