#include "store.h"
static u16 wat, was, csum; static u8 half, row;
/* bytes, two to a word. row: the turns' log, which skips what the screen shows of the map */
static void step(void) { wat++; if (row && wat < 0x700 && !(wat & 63)) wat += 40; }
static void put(u8 b) { csum = (u16)(csum << 1 | csum >> 15) + b; if (half ^= 1) was = b; else { v_word(wat, was | (u16)b << 8); step(); } }
static u8 get(void) { u8 b; if (half ^= 1) { was = v_peek(wat); step(); b = was; } else b = was >> 8; csum = (u16)(csum << 1 | csum >> 15) + b; return b; }
static void put2(u16 v) { put(v); put(v >> 8); } static u16 get2(void) { u8 a = get(); return a | (u16)get() << 8; }
static void put4(u32 v) { put2(v); put2(v >> 16); } static u32 get4(void) { u16 a = get2(); return a | (u32)get2() << 16; }
/* a play in 11 bytes and its tiles in 7, rest: what fills the seven after the tiles of the play */
static void put_play(const Play *p, const u8 *rest, u8 k) { u8 i, n = 0, z = p->dir == EXCHANGE ? p->n : p->len; u16 m = 0; put(p->sq); put(p->dir << 6 | p->len); for (i = 0; i < z; i++) if (p->t[i] || p->dir == EXCHANGE) { m |= (u16)1 << i; n++; } put2(m); for (i = 0; i < z; i++) if (m >> i & 1) put(p->t[i]); for (i = 0; n < 7; n++) put(i < k ? rest[i++] : 255); put2(p->score); put2(p->eq); }
static void get_play(Play *p, u8 *all) { u8 i, k = 0; u16 m; p->sq = get(); i = get(); p->dir = i >> 6; p->len = i & 63; m = get2(); for (i = 0; i < 7; i++) all[i] = get(); for (i = 0; i < 16; i++) p->t[i] = m >> i & 1 ? all[k++] : 0; p->n = k; p->score = get2(); p->eq = get2(); }
static void turn_at(u8 i) { u16 w = (u16)i * ST_TURNW; half = 0; row = 1; if (w < 672) wat = (w / 24) * 64 + 40 + w % 24; else wat = 0x700 + (w - 672); }
/* the tiles of the play are of the rack: seven places hold both; the rack is written down in the order of its letters (game_commit) */
void st_turn_put(u8 i, const Turn *t, const Judge *j) { static u8 r[7]; u8 a, b, n = 0, k = 0, x, z = t->p.dir == EXCHANGE ? t->p.n : t->p.len; u8 used = 0; turn_at(i); for (a = 0; a < z; a++) { x = t->p.t[a]; if (!x && t->p.dir != EXCHANGE) continue; if (x & BLANK) x = 0; for (b = 0; b < 7; b++) if (!(used >> b & 1) && t->rack[b] == x) { used |= 1 << b; break; } }
  for (b = 0; b < 7; b++) if (!(used >> b & 1) && t->rack[b] != 255) r[k++] = t->rack[b]; put_play(&t->p, r, k); put(t->bag); put(t->rank); put2(t->lost); put2(j->w); put2(j->p); put2((j->n > 8191 ? 8191 : j->n) << 3 | j->how); put(j->spare); }
void st_turn_get(u8 i, Turn *t, Judge *j) { u8 a, b, x; u16 h; turn_at(i); get_play(&t->p, t->rack); t->bag = get(); t->rank = get(); t->lost = get2(); j->w = get2(); j->p = get2(); h = get2(); j->n = h >> 3; j->how = h & 7; j->spare = get();
  for (a = 0; a < 7; a++) if (t->rack[a] != 255 && t->rack[a] & BLANK) t->rack[a] = 0; for (a = 1; a < 7; a++) { x = t->rack[a]; for (b = a; b && t->rack[b - 1] > x; b--) t->rack[b] = t->rack[b - 1]; t->rack[b] = x; } }
static void sim_at(u8 s) { wat = ST_SIMS + (u16)s * ST_SIMW; half = row = 0; csum = 1; }
void st_sim_clear(u8 s) { sim_at(s); v_word(wat, 0); v_word(wat + 1, 0); }
void st_sim_put(u8 s) { u8 a; u16 k; sim_at(s); wat++; put(sim.arms); put(sim.plies); put(sim.judged); put(sim.turn); for (a = 0; a < sim.arms && a < ST_ARMS; a++) { put_play(&arm[a], 0, 0); put2(sim.cnt[a]); put(sim.win[a]); put2(sim.win[a] >> 8); put4(sim.util[a]); put4(sim.eq[a]); } k = csum; sim_at(s); v_word(wat, k); }
u8 st_sim_get(u8 s) { static u8 t7[7]; u8 a, n, p, j, t; u16 k; sim_at(s); k = v_peek(wat++); n = get(); p = get(); j = get(); t = get(); if (!n || n > ST_ARMS) return 0; sim.n = 0;
  for (a = 0; a < n; a++) { get_play(&arm[a], t7); sim.cnt[a] = get2(); sim.win[a] = get(); sim.win[a] |= (u32)get2() << 8; sim.util[a] = get4(); sim.eq[a] = get4(); sim.n += sim.cnt[a]; } if (csum != k) { sim.arms = 0; sim.n = 0; return 0; } sim.arms = n; sim.plies = p; sim.judged = j; sim.turn = t; return 1; }
