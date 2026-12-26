/* One file on a memory card, as the console's own card manager knows files: a card is 16 blocks of 64 frames of 128 bytes; block 0 has a frame with "MC", then one for each other block, each with the exclusive or of its bytes
   at the end. Nothing is changed on a card that is not formatted, or whose directory does not hold: such a card may have somebody's games on it. From psx-spx, memory cards */
#include <string.h>
#include "hw.h"
#include "card.h"
#ifdef JOHN
#define NAME "BAMAGPIE-00002JOHN"
#else
#define NAME "BAMAGPIE-00001WORDS"
#endif
#define BLOCKS 3
u8 store_state = CARD_NONE; u16 store_card; static u8 slot_ = 255, at_[BLOCKS]; static u8 f_[128] __attribute__((aligned(4)));
extern void meanwhile(void);
static u8 rd(u8 s, u16 n, u8 *to) { u8 i, e; for (i = 0; i < 4; i++) if ((e = card_read(s, n, to)) == 0 || e == CARD_NONE) break; meanwhile(); return e; }
static u8 wr(u8 s, u16 n, const u8 *p) { static u8 c[128] __attribute__((aligned(4))); u8 i, e; for (i = 0; i < 4; i++) { e = card_write(s, n, p); if (e == CARD_NONE) break; if (!e && !(e = card_read(s, n, c)) && memcmp(c, p, 128)) e = CARD_BAD; if (!e) break; } meanwhile(); return e; }
static u8 sum_(const u8 *p) { u8 x = 0, i; for (i = 0; i < 127; i++) x ^= p[i]; return x; }
static u8 dir_[15][16];         /* state, size, next block, name's first letters are looked at in place */
/* the directory: 0 the file is there */
static u8 look(u8 s) { u8 i, k, e, n, first = 0; if ((e = rd(s, 0, f_)) != 0) return e; if (f_[0] != 'M' || f_[1] != 'C' || f_[127] != sum_(f_)) return CARD_BLANK; for (i = 0; i < 15; i++) { if ((e = rd(s, 1 + i, f_)) != 0) return e; if (f_[127] != sum_(f_)) return CARD_BAD; memcpy(dir_[i], f_, 10); if (f_[0] == 0x51 && !strcmp((char *)f_ + 10, NAME)) first = i + 1; }
  if (!first) return CARD_NOFILE; for (n = 0, k = first; n < BLOCKS; n++) { if (!k || k > 15 || dir_[k - 1][0] != (n == 0 ? 0x51 : n == BLOCKS - 1 ? 0x53 : 0x52)) return CARD_BAD; at_[n] = k; k = dir_[k - 1][9] || dir_[k - 1][8] == 255 ? 0 : dir_[k - 1][8] + 1; } return k ? CARD_BAD : 0; }
/* is it still the card that was looked over? */
static u8 same_(void) { u8 e = rd(slot_, at_[0], f_); return !e && f_[0] == 0x51 && f_[127] == sum_(f_) && !strcmp((char *)f_ + 10, NAME) && f_[8] == at_[1] - 1; }
/* the first frame of the file, for the card manager: its name in the wide letters of Shift-JIS, colors, and a picture of 16 x 16: a tile with an M */
static void title(u8 *p) { static const char t[] = "MAGPIE"; static const u16 c[4] = {0, 0xD75D & 0x7FFF | 0x8000, 0x8842, 0x9E31}; u8 i; memset(p, 0, 128); p[0] = 'S'; p[1] = 'C'; p[2] = 0x11; p[3] = BLOCKS; for (i = 0; t[i]; i++) { p[4 + i * 2] = 0x82; p[5 + i * 2] = 0x60 + t[i] - 'A'; } memcpy(p + 0x60, c, 8); }
static void icon(u8 *p) { static const u16 m[7] = {0x82, 0xC6, 0xAA, 0x92, 0x82, 0x82, 0x82}; u8 x, y; for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) { u8 v = !x || !y || x == 15 || y == 15 ? 3 : 1; if (y > 3 && y < 11 && x > 3 && x < 12 && m[y - 4] >> (11 - x) & 1) v = 2; if (x & 1) p[y * 8 + x / 2] |= v << 4; else p[y * 8 + x / 2] = v; } }
/* three free blocks: first what they hold, then their lines in the directory, the file's first line last: if the power goes meanwhile there is no file, and no other is touched */
static u8 make_(u8 s) { u8 b[BLOCKS], n = 0, i, e; for (i = 0; i < 15 && n < BLOCKS; i++) if ((dir_[i][0] & 0xF0) == 0xA0) b[n++] = i + 1; if (n < BLOCKS) return CARD_FULL; title(f_); if ((e = wr(s, b[0] * 64, f_)) != 0) return e; icon(f_); if ((e = wr(s, b[0] * 64 + 1, f_)) != 0) return e;
  for (i = BLOCKS; i--; ) { memset(f_, 0, 128); f_[0] = i == 0 ? 0x51 : i == BLOCKS - 1 ? 0x53 : 0x52; if (!i) { f_[5] = BLOCKS * 8192 >> 8; strcpy((char *)f_ + 10, NAME); } if (i < BLOCKS - 1) f_[8] = b[i + 1] - 1; else f_[8] = f_[9] = 255; f_[127] = sum_(f_); if ((e = wr(s, b[i], f_)) != 0) return e; } return look(s); }
u8 store_open(u8 make) { u8 s, e, worst = CARD_NONE, free_ = 255; if (slot_ != 255 && same_()) return 1; slot_ = 255; if (!++store_card) store_card = 1; for (s = 0; s < 2; s++) { e = look(s); if (!e) { slot_ = s; store_state = 0; return 1; } if (e == CARD_NOFILE && free_ == 255) { u8 i, n = 0; for (i = 0; i < 15; i++) n += (dir_[i][0] & 0xF0) == 0xA0; if (n >= BLOCKS) free_ = s; else e = CARD_FULL; } if (worst == CARD_NONE || e == CARD_NOFILE) worst = e; }
  if (free_ != 255) { store_state = CARD_NOFILE; if (!make) return 0; look(free_); e = make_(free_); store_state = e; if (e) return 0; slot_ = free_; return 1; } store_state = worst; return 0; }
static u16 frame(u16 at) { u16 n = at / 128 + 2; return at_[n >> 6] * 64 + (n & 63); }
u8 store_read(void *to, u16 at, u16 n) { u8 *p = to; for (; n; at += 128) { u16 k = n > 128 ? 128 : n; if (rd(slot_, frame(at), f_)) return 0; memcpy(p, f_, k); p += k; n -= k; } return 1; }
u8 store_write(const void *from, u16 at, u16 n) { const u8 *p = from; for (; n; at += 128) { u16 k = n > 128 ? 128 : n; memset(f_, 0, 128); memcpy(f_, p, k); if (wr(slot_, frame(at), f_)) { slot_ = 255; store_state = CARD_BAD; return 0; } p += k; n -= k; } return 1; }
const char *store_text(void) { switch (store_state) { case 0: case CARD_NOFILE: return 0; case CARD_NONE: return "NO MEMORY CARD, NO SAVES"; case CARD_FULL: return "CARD FULL: 3 BLOCKS NEEDED"; case CARD_BLANK: return "CARD IS NOT FORMATTED"; } return "MEMORY CARD IS DAMAGED"; }
