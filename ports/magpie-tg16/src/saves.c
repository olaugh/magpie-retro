#include "saves.h"
/* A record: number or game, contents, a check that is never 0. It is written so: check 0, contents, check. Cut off anywhere, it counts as not there */
static u8 kind, now, id; static u8 b_[SV_SET + 2];
#define GAME (2 * (SV_SET + 2))
#define TURN(i) (GAME + SV_HEAD + 2 + (u16)(i) * SV_REC)
static u8 check(u8 c, const u8 *p, u8 n) { while (n--) { c = (u8)(c << 1 | c >> 7) + *p++; c ^= 0x5A; } return c ? c : 1; }
static void clear(u16 at) { u8 z = 0; bram_write(at, &z, 1); }
static void put(u16 at, u8 n, u8 key) { u8 c = check(key, b_, n); clear(at + n); bram_write(at, b_, n); bram_write(at + n, &c, 1); bram_seal(); }
static u8 get(u16 at, u8 n, u8 key) { bram_read(at, b_, n + 1); return b_[n] && b_[n] == check(key, b_, n); }
u8 sv_begin(void) { u16 n = bram_open(); kind = 0; if (n && n != SV_SIZE && n != SV_SMALL) { bram_undo(); n = bram_open(); } if (!n) { if (bram_make(SV_SIZE) || bram_make(SV_SMALL)) n = bram_open(); } kind = n == SV_SIZE ? 2 : n == SV_SMALL ? 1 : 0; if (kind) bram_seal(); return kind; }       /* the power may have gone between a record and the sum */
/* the later of the two: numbers go round, so the one that is one ahead */
u8 sv_set_get(u8 *s) { static u8 t[SV_SET]; u8 i, a, b, na = 0; if (!kind) return 0; a = get(0, SV_SET + 1, 77); if (a) { na = b_[0]; for (i = 0; i < SV_SET; i++) t[i] = b_[i + 1]; } b = get(SV_SET + 2, SV_SET + 1, 78); now = 1; if (!a && !b) return 0; if (b && (!a || (u8)(b_[0] - na) < 128)) { now = 0; for (i = 0; i < SV_SET; i++) t[i] = b_[i + 1]; } for (i = 0; i < SV_SET; i++) s[i] = t[i]; return 1; }
void sv_set_put(const u8 *s) { static u8 t[SV_SET]; u8 i, had, m; if (!kind) return; had = sv_set_get(t); m = 0; if (had) { for (i = 0; i < SV_SET && t[i] == s[i]; i++) ; if (i == SV_SET) return; } if (had) { bram_read(now ? 0 : SV_SET + 2, &m, 1); m++; } else now = 0; b_[0] = m; for (i = 0; i < SV_SET; i++) b_[i + 1] = s[i]; put(now ? SV_SET + 2 : 0, SV_SET + 1, 77 + now); }
void sv_game_none(void) { if (kind == 2) { clear(GAME + SV_HEAD + 1); bram_seal(); } }
void sv_game_new(const u8 *h) { u8 i; if (kind != 2) return; bram_read(GAME, &id, 1); id++; clear(GAME + SV_HEAD + 1); clear(TURN(0) + SV_REC - 1); b_[0] = id; for (i = 0; i < SV_HEAD; i++) b_[i + 1] = h[i]; put(GAME, SV_HEAD + 1, 3); }
u8 sv_game_get(u8 *h) { u8 i; if (kind != 2 || !get(GAME, SV_HEAD + 1, 3)) return 0; id = b_[0]; for (i = 0; i < SV_HEAD; i++) h[i] = b_[i + 1]; return 1; }
void sv_turn_put(u8 i, const Play *p, u16 left, u8 frac) { u8 a, n = 0, z = p->dir == EXCHANGE ? p->n : p->len; u16 m = 0; if (kind != 2 || i >= SV_TURNS) return; if (i + 1 < SV_TURNS) clear(TURN(i + 1) + SV_REC - 1);  /* what an older game left there must not follow */
  for (a = 0; a < z; a++) if (p->t[a] || p->dir == EXCHANGE) { m |= (u16)1 << a; b_[4 + n++] = p->t[a]; } while (n < 7) b_[4 + n++] = 0; b_[0] = p->sq; b_[1] = p->dir << 6 | p->len; b_[2] = m; b_[3] = m >> 8; b_[11] = left; b_[12] = left >> 8; b_[13] = frac; put(TURN(i), SV_REC - 1, id ^ (u8)(i * 29)); }
u8 sv_turn_get(u8 i, Play *p, u16 *left, u8 *frac) { u8 a, k = 4; u16 m; if (i >= SV_TURNS || !get(TURN(i), SV_REC - 1, id ^ (u8)(i * 29))) return 0; p->sq = b_[0]; p->dir = b_[1] >> 6; p->len = b_[1] & 63; m = b_[2] | (u16)b_[3] << 8; for (a = 0; a < 16; a++) p->t[a] = m >> a & 1 ? b_[k++] : 0; p->n = k - 4; *left = b_[11] | (u16)b_[12] << 8; *frac = b_[13]; return 1; }     /* score and equity: check_play */
