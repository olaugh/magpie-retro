/* A copy of tools/mach/log.c: 1 KB, and an address of the data hunk */
#include "mach.h"
#define LOGN 1024
typedef struct { u32 m0, m1; u32 text; u8 *buf; u32 size, n; s16 x, y; const void *data; } Log;
static volatile Log lg; static u8 lbuf[LOGN]; u32 t_anchor = 1;     /* an address in the data hunk, for the referee: the hunks lie anywhere */
 extern char _start[];
void t_init(void) { lg.text = (u32)_start; lg.buf = lbuf; lg.size = LOGN; lg.n = 0; lg.x = lg.y = 0; lg.data = &t_anchor; lg.m0 = 0x4D36384BUL; lg.m1 = 0x4C4F4730UL + 1; }  /* M68K LOG1, last */
void t_end(void) { lg.m0 = 0; lg.m1 = 0; }
void t_ch(char c) { lbuf[lg.n % LOGN] = c; lg.n++; }
void t_str(const char *s) { while (*s) t_ch(*s++); }
void t_nl(void) { t_ch('\n'); }
void t_num(s32 n) { char b[12]; u8 i = 0; u32 u = n < 0 ? -n : n; if (n < 0) t_ch('-'); do b[i++] = '0' + u % 10; while (u /= 10); while (i) t_ch(b[--i]); }
void t_hex(u32 n) { s8 i; for (i = 28; i >= 0; i -= 4) t_ch("0123456789abcdef"[n >> i & 15]); }
void t_pointer(s16 x, s16 y) { lg.x = x; lg.y = y; }
/* gcc asks for these */
void *memset(void *d, int c, unsigned long n) { u8 *p = d; u32 v; c &= 255; v = (u32)c << 8 | c; v |= v << 16; if (n > 15) { while ((u32)p & 3) *p++ = c, n--; { u32 *q = (u32 *)p; while (n > 15) { *q++ = v; *q++ = v; *q++ = v; *q++ = v; n -= 16; } p = (u8 *)q; } } while (n--) *p++ = c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; if (n > 15 && !(((u32)p | (u32)q) & 1)) { u32 *a = (u32 *)p; const u32 *b = (const u32 *)q; while (n > 15) { *a++ = *b++; *a++ = *b++; *a++ = *b++; *a++ = *b++; n -= 16; } p = (u8 *)a; q = (const u8 *)b; } while (n--) *p++ = *q++; return d; }
void *memmove(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; if (p <= q) return memcpy(d, s, n); while (n--) p[n] = q[n]; return d; }
int memcmp(const void *a, const void *b, unsigned long n) { const u8 *p = a, *q = b; for (; n--; p++, q++) if (*p != *q) return *p - *q; return 0; }
unsigned long strlen(const char *s) { const char *p = s; while (*p) p++; return p - s; }
