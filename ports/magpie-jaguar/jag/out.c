#include <stdarg.h>
#include "engine.h"
/* texts for the tests: the emulator's driver reads the ring */
char oring[4096]; volatile u32 oin; static void och(char c) { oring[oin & 4095] = c; oin++; }
static void onum(u32 v, u8 base, u8 w, char pad) { char b[12]; u8 n = 0; do { u8 d = v % base; b[n++] = d < 10 ? '0' + d : 'a' + d - 10; v /= base; } while (v); while (w > n) { och(pad); w--; } while (n) och(b[--n]); }
void out(const char *f, ...) { va_list a; va_start(a, f); for (; *f; f++) { u8 w = 0, l = 0; char pad = ' '; if (*f != '%') { och(*f); continue; } f++; if (*f == '0') pad = '0'; while (*f >= '0' && *f <= '9') w = w * 10 + *f++ - '0'; while (*f == 'l') { l = 1; f++; } switch (*f) { case 's': { const char *s = va_arg(a, const char *); while (*s) och(*s++); break; } case 'c': och(va_arg(a, int)); break; case 'x': onum(l ? va_arg(a, u32) : va_arg(a, unsigned), 16, w, pad); break; case 'u': onum(l ? va_arg(a, u32) : va_arg(a, unsigned), 10, w, pad); break; case 'd': { s32 v = l ? va_arg(a, s32) : va_arg(a, int); if (v < 0) { och('-'); v = -v; } onum(v, 10, w, pad); break; } default: och(*f); } } va_end(a); }
