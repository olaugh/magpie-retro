/* text in letters as wide as they are */
#include "nes.h"
u8 wid(const char *s) { u8 w = 0; while (*s) w += font7w[(u8)(*s++ - 32)]; return w ? w - 1 : 0; }
u8 txt(u8 x, u8 y, const char *s, u8 c) { u8 k; while (*s) { k = *s++ - 32; if (k) g_bits(x, y, font7 + ((u16)k << 3), 8, c); x += font7w[k]; } return x; }
void rtxt(u8 xr, u8 y, const char *s, u8 c) { txt(xr + 1 - wid(s), y, s, c); }
