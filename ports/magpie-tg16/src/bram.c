/* The files of the backup RAM: $8000 "HUBM", the end's address, the first free byte's, 8 zeros; from $8010 files, each: length (all of it, 16 + contents), minus the sum of all that follows, 2 zeros, a name of 10, contents; after the last a length of 0.
   (This order of the fields was read in github.com/joey-astrologo/PC-Engine-CD-BRAM-Restore; its licence was not looked at, and no code of it is here.) */
#include "bram.h"
static const char mine[13] = "\0\0MAGPIE    ";
/* On the card br_put reads with the constants' window switched away: what it writes must stand in RAM, so the name is copied first */
static u16 word(u16 at) { u8 b[2]; br_get(at, b, 2); return b[0] | (u16)b[1] << 8; }
static void put(u16 at, u16 v) { u8 b[2]; b[0] = v; b[1] = v >> 8; br_put(at, b, 2); }
static u16 end_, last, me;      /* offsets: one after the RAM, the zero length after the last file, our file */
u8 bram_state(void) { u8 h[4], x, y; br_get(0, h, 4); if (h[0] == 'H' && h[1] == 'U' && h[2] == 'B' && h[3] == 'M') { end_ = word(4) & 0x7FFF; if (end_ > 2048 || end_ < 64) end_ = 2048; return B_OK; }
  br_get(2047, &x, 1); y = ~x; br_put(2047, &y, 1); br_get(2047, h, 1); br_put(2047, &x, 1); return h[0] == y ? B_RAW : B_NONE; }
/* where our file is, 0 if it is not there; last = 0 if the list makes no sense: then hands off */
static void find(void) { u16 at = 16, n, f = 0; u8 h[12], i; last = me = 0; for (;;) { if (at > end_ - 2) return; n = word(at); if (!n) break; if (n < 16 || n > end_ - 2 - at) return; br_get(at + 4, h, 12); for (i = 0; i < 12 && h[i] == (u8)mine[i]; i++) ; if (i == 12) f = at; at += n; } last = at; me = f; }
u16 bram_free(void) { if (bram_state() != B_OK) return 0; find(); return last && last + 18 < end_ ? end_ - last - 18 : 0; }
u16 bram_open(void) { me = 0; if (bram_state() != B_OK) return 0; find(); return me ? word(me) - 16 : 0; }
void bram_read(u16 off, void *to, u16 n) { br_get(me + 16 + off, to, n); } void bram_write(u16 off, const void *from, u16 n) { if (me) br_put(me + 16 + off, from, n); }
void bram_seal(void) { static u8 b[16]; u16 n, i, s = 0; u8 k, m; if (!me) return; n = word(me); for (i = 4; i < n; i += m) { m = n - i < 16 ? n - i : 16; br_get(me + i, b, m); for (k = 0; k < m; k++) s += b[k]; } put(me + 2, 0 - s); }
void bram_undo(void) { u16 n, i; u8 b; if (!me || me + (n = word(me)) != last) return; for (i = 16; i < n; i++) { br_get(me + i, &b, 1); if (b) return; } put(me, 0); put(6, 0x8000 + me); me = 0; }
u8 bram_make(u16 n) { u16 at, i; u8 z = 0, name[12]; if (bram_free() < n || me || !n) return 0; at = last; put(at + 16 + n, 0); for (i = 0; i < 12; i++) name[i] = mine[i]; br_put(at + 4, name, 12); for (i = 0; i < n; i++) br_put(at + 16 + i, &z, 1); me = at; { u16 s = 0; for (i = 0; i < 12; i++) s += (u8)mine[i]; put(at + 2, 0 - s); }
  put(at, n + 16); put(6, 0x8000 + at + 16 + n); return 1; }     /* its length last, the low byte alone being no file that ends right: see host/bram.c. Until then the list ends where it did */
/* sets up a backup RAM that nobody has set up: whatever stands in it is lost. "HUBM" last, so that a power cut leaves it not set up */
void bram_format(void) { u8 h[4]; put(16, 0); put(4, 0x8800); put(6, 0x8010); put(8, 0); put(10, 0); put(12, 0); put(14, 0); h[0] = 'H'; h[1] = 'U'; h[2] = 'B'; h[3] = 'M'; br_put(0, h, 4); }
