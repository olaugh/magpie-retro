/* One file on a memory card, as the console's own card manager knows files. A card is flash memory in sectors of 8 KB, erased as a whole and written 128 bytes at a time: sector 0 names the card, 1 and 2 are the directory, 3 and 4
   the table of what is free, both twice, with sums and a number that counts up; the older one is always written. Nothing is changed on a card that is not formatted, or of whose directory or table neither copy holds: such a card may
   have somebody's games on it. The commands and the format from Dolphin's sources (EXI_DeviceMemoryCard.cpp, GCMemcard.h) and libogc2's card.c (zlib licence) */
#include <string.h>
#include "hw.h"
#include "card.h"
#ifdef JOHN
#define NAME "MAGPIE JOHN"
#else
#define NAME "MAGPIE"
#endif
u8 store_state = CARD_NONE; u16 store_card; static u8 slot_ = 255; static u16 at_[SECTORS], nsec, lat; static u8 vsec[SECTOR] ALIGN32;
extern void meanwhile(void);
/* ---- the serial bus ---- */
#define EXI(n) R32(0x6800 + slot_no * 0x14 + (n) * 4)
static u8 slot_no;
static void sel(u8 on) { EXI(0) = (EXI(0) & 0x405) | (on ? 0x80 | 4 << 4 : 0); }
static u32 xfer(u32 v, u8 n, u8 way) { u32 t = count_(); EXI(4) = v; EXI(3) = (u32)(n - 1) << 4 | way << 2 | 1; while (EXI(3) & 1) if (count_() - t > CLOCK_HZ / 100) break; return EXI(4); }     /* way 0 in, 1 out; the first byte is the uppermost */
static void send(const u8 *p, u16 n) { for (; n > 3; n -= 4, p += 4) xfer((u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3], 4, 1); for (; n; n--) xfer((u32)*p++ << 24, 1, 1); }
static u8 there(void) { return (EXI(0) & 0x1000) != 0; }
static u8 status(void) { u8 s; sel(1); xfer(0x83000000, 2, 1); s = xfer(0, 1, 0) >> 24; sel(0); return s; }
static void clear_status(void) { sel(1); xfer(0x89000000, 1, 1); sel(0); }
static u8 ready_(u16 ms) { u32 t = now_ms(); u8 s; for (;;) { s = status(); if (!there()) return CARD_NONE; if (!(s & 0x80) && (s & 1)) return s & 0x18 ? CARD_BAD : 0; if (now_ms() - t > ms) return CARD_BAD; meanwhile(); } }
static u8 rd(u16 sec, u8 *to, u16 n) { u32 a = (u32)sec * SECTOR; static const u8 none[128]; for (; n; a += 512) { u16 k = n > 512 ? 512 : n, i; u8 c[5] = {0x52, a >> 17, a >> 9, a >> 7 & 3, a & 127}; if (!there()) return CARD_NONE; sel(1); send(c, 5); for (i = lat; i; ) { u16 q = i > 128 ? 128 : i; send(none, q); i -= q; } for (i = 0; i < k; i += 4) { u32 v = xfer(0, 4, 0); to[i] = v >> 24; to[i + 1] = v >> 16; to[i + 2] = v >> 8; to[i + 3] = v; } sel(0); to += k; n -= k; if (!(a & 0x7FF)) meanwhile(); } return there() ? 0 : CARD_NONE; }
static u8 wr(u16 sec, const u8 *p) { u32 a = (u32)sec * SECTOR; u8 e, tries; u16 i; for (tries = 0; tries < 2; tries++) { u8 c[5] = {0xF1, a >> 17, a >> 9}; if (!there()) return CARD_NONE; clear_status(); sel(1); send(c, 3); sel(0); if ((e = ready_(3000)) == CARD_NONE) return e; if (e) continue;
    for (i = 0; i < SECTOR && !e; i += 128) { u32 b = a + i; u8 d[5] = {0xF2, b >> 17, b >> 9, b >> 7 & 3, b & 127}; sel(1); send(d, 5); send(p + i, 128); sel(0); { u32 t = count_(); while (count_() - t < CLOCK_HZ / 5000) ; } e = ready_(200); } if (e == CARD_NONE) return e; if (e) continue; if ((e = rd(sec, vsec, SECTOR)) != 0) return e; if (!memcmp(vsec, p, SECTOR)) return 0; } return CARD_BAD; }
/* ---- the card's own books ---- */
typedef struct { u8 game[4], maker[2], ff, banner; char name[32]; u32 time, image; u16 icons, speed; u8 rights, copies; u16 first, size, ff2; u32 comment; } Entry; typedef char entry_is_64[sizeof(Entry) == 64 ? 1 : -1];
static u16 dirs[2][SECTOR / 2] ALIGN32, bats[2][SECTOR / 2] ALIGN32; static u8 dnow, bnow;      /* both copies; the newer of each */
static void sums(const u16 *p, u16 n, u16 *a, u16 *b) { u16 x = 0, y = 0; while (n--) { x += *p; y += ~*p++; } *a = x == 0xFFFF ? 0 : x; *b = y == 0xFFFF ? 0 : y; }
#define DUP 4093                /* a directory's count, and its sums at the end; a table's at its beginning */
static u8 dir_ok(const u16 *d) { u16 a, b; sums(d, 4094, &a, &b); return a == d[4094] && b == d[4095]; }
static u8 bat_ok(const u16 *t) { u16 a, b, i, n = 0; sums(t + 2, 4094, &a, &b); if (a != t[0] || b != t[1]) return 0; for (i = 5; i < nsec; i++) if (!t[i]) n++; return n == t[3]; }
static const u8 code[6] = {'M', 'A', 'G', 'P', '0', '0'};
/* looks a card over: 0 the file is there, and at_[] says where */
static u8 look(u8 s) { u32 id; u8 a, b, e; u16 i, k; const Entry *f; slot_no = s; if (!there()) return CARD_NONE; sel(1); xfer(0, 2, 1); id = xfer(0, 4, 0); sel(0); if (id & 0xFFFF0003u || !(id & 0xFC)) return CARD_NONE; if (id >> 11 & 7) return CARD_ODD; nsec = (id & 0xFC) * 16; lat = 4 << (id >> 8 & 7); clear_status(); if (!(status() & 0x40)) return CARD_LOCKED;
  if ((e = rd(0, vsec, 512)) != 0) return e; { u16 x, y; sums((u16 *)vsec, 254, &x, &y); if (x != ((u16 *)vsec)[254] || y != ((u16 *)vsec)[255]) return CARD_BLANK; }
  for (i = 0; i < 2; i++) if ((e = rd(1 + i, (u8 *)dirs[i], SECTOR)) != 0 || (e = rd(3 + i, (u8 *)bats[i], SECTOR)) != 0) return e;
  a = dir_ok(dirs[0]); b = dir_ok(dirs[1]); if (!a && !b) return CARD_BAD; dnow = !a || (b && (s16)(dirs[1][DUP] - dirs[0][DUP]) > 0); a = bat_ok(bats[0]); b = bat_ok(bats[1]); if (!a && !b) return CARD_BAD; bnow = !a || (b && (s16)(bats[1][2] - bats[0][2]) > 0);
  for (f = (Entry *)dirs[dnow], i = 0; i < 127; i++, f++) if (!memcmp(f->game, code, 6) && !strncmp(f->name, NAME, 32)) { if (f->size != SECTORS) return CARD_BAD; for (k = f->first, i = 0; i < SECTORS; i++) { if (k < 5 || k >= nsec) return CARD_BAD; at_[i] = k; k = bats[bnow][k]; } return k == 0xFFFF ? 0 : CARD_BAD; } return CARD_NOFILE; }
/* the first sector, for the card manager: two lines of text and a picture of 32 x 32: a tile with an M, 5 bits a color */
static void face_(u8 *p) { static const u16 m[14] = {0xC003, 0xE007, 0xF00F, 0xF81F, 0xFC3F, 0xDE7B, 0xCFF3, 0xC7E3, 0xC3C3, 0xC183, 0xC003, 0xC003, 0xC003, 0xC003}; u8 x, y; memset(p, 0, SECTOR); strcpy((char *)p, "MAGPIE"); strcpy((char *)p + 32, "SETTINGS, GAME AND SIMULATIONS"); for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) { u8 *q = p + 64 + ((y >> 2) * 8 + (x >> 2)) * 32 + ((y & 3) * 4 + (x & 3)) * 2; u16 c = 0xF797; if (x < 2 || y < 2) c = 0xFFFE; if (x > 28 || y > 27) c = 0xB1CC; if (x + y == 0 || x + y == 62 || x + 31 - y == 0 || y + 31 - x == 0) c = 0; if (y >= 7 && y < 21 && x >= 8 && x < 24 && m[y - 7] >> (23 - x) & 1) c = 0x8842; q[0] = c >> 8; q[1] = c; } }
static u16 nfree(void) { return bats[bnow][3]; }
/* a new file: first what it holds, then the table, then the directory. If the power goes in between there is no file, and no other is touched; at worst five blocks seem to be taken */
static u8 make_(void) { u16 *t = bats[bnow ^ 1], *d = dirs[dnow ^ 1], n, k, prev = 0; u8 e, i; Entry *f; if (nfree() < SECTORS) return CARD_FULL; memcpy(t, bats[bnow], SECTOR); memcpy(d, dirs[dnow], SECTOR); for (f = (Entry *)d, i = 0; i < 127 && f->game[0] != 0xFF; i++, f++) ; if (i == 127) return CARD_FULL;
  for (k = t[4], n = 0; n < SECTORS; ) { k++; if (k < 5 || k >= nsec) k = 5; if (t[k]) continue; at_[n++] = k; t[k] = 0xFFFF; if (prev) t[prev] = k; prev = k; } t[4] = k; t[3] -= SECTORS; t[2]++; sums(t + 2, 4094, &t[0], &t[1]);
  { static u8 b[SECTOR] ALIGN32; face_(b); if ((e = wr(at_[0], b)) != 0) return e; memset(b, 0xFF, SECTOR); for (i = 1; i < SECTORS; i++) if ((e = wr(at_[i], b)) != 0) return e; } if ((e = wr(3 + (bnow ^ 1), (u8 *)t)) != 0) return e; bnow ^= 1;
  memset(f, 0, sizeof *f); memcpy(f->game, code, 4); memcpy(f->maker, code + 4, 2); f->ff = 0xFF; strcpy(f->name, NAME); f->image = 64; f->icons = 2; f->speed = 3; f->rights = 4; f->first = at_[0]; f->size = SECTORS; f->ff2 = 0xFFFF; f->comment = 0; d[DUP]++; sums(d, 4094, &d[4094], &d[4095]); if ((e = wr(1 + (dnow ^ 1), (u8 *)d)) != 0) return e; dnow ^= 1; return 0; }
/* is it still the card that was looked over? Its file's first line, and a sum over the directory's end */
static u16 last_[2]; static u8 same_(void) { static u8 b[64]; if (!there()) return 0; if (rd(at_[0], b, 64) || strcmp((char *)b, "MAGPIE")) return 0; slot_no = slot_; if (rd(1 + dnow, vsec, 512)) return 0; return !memcmp(vsec, dirs[dnow], 512); }
u8 store_open(u8 make) { u8 s, e, worst = CARD_NONE, free_ = 255; (void)last_; if (slot_ != 255) { slot_no = slot_; if (same_()) return 1; } slot_ = 255; if (!++store_card) store_card = 1; for (s = 0; s < 2; s++) { e = look(s); if (!e) { slot_ = s; store_state = 0; return 1; } if (e == CARD_NOFILE) { if (nfree() < SECTORS) e = CARD_FULL; else if (free_ == 255) free_ = s; } if (worst == CARD_NONE || e == CARD_NOFILE) worst = e; }
  if (free_ != 255) { store_state = CARD_NOFILE; if (!make) return 0; if (look(free_) != CARD_NOFILE) return 0; e = make_(); store_state = e; if (e) return 0; slot_ = free_; return 1; } store_state = worst; return 0; }
u8 store_read(void *to, u8 s, u16 n) { slot_no = slot_; return slot_ != 255 && !rd(at_[s], to, (n + 3) & ~3); }
u8 store_write(const void *from, u8 s) { u8 e; slot_no = slot_; if (slot_ == 255) return 0; e = wr(at_[s], from); if (e) { slot_ = 255; store_state = e; return 0; } return 1; }
const char *store_text(void) { switch (store_state) { case 0: case CARD_NOFILE: return 0; case CARD_NONE: return "NO MEMORY CARD, NO SAVES"; case CARD_FULL: return "CARD FULL: 5 BLOCKS NEEDED"; case CARD_BLANK: return "CARD IS NOT FORMATTED"; case CARD_LOCKED: return "CARD IS LOCKED, NO SAVES"; case CARD_ODD: return "THIS CARD CANNOT BE USED"; } return "MEMORY CARD IS DAMAGED"; }
