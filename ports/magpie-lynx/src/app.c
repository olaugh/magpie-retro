/* The game: the title, a turn by the pad, MAGPIE's turn, MAGPIE against itself, the review. After magpie-tg16/game/app.c and judge.c */
#include "ui.h"
#ifndef SEED
#define SEED 0
#endif
Opts opt; u8 cur, down, focus, slot[7], used[7], sel, np, psq[7], ptile[7], halt, zoom, zx, zy, page, table, at, best, simming, more, rounds, whom, msel, done, todo, ord[ARMS]; static u8 pslot[7], autozoom; Play *hl; u16 goal; s16 shown[2]; Summary sum; static Play lit;
/* ---- buttons and clocks ---- */
static u16 before; static u8 running, rep, tick; static const u8 minutes[4] = {0, 5, 10, 25};
static void clock_run(void) { u16 n = now(), d = n - before; u8 p = G.turn, c = 0; before = n; if (!running) return; d += G.frac[p]; while (d >= 60) { d -= 60; if (G.left[p] > -5999) G.left[p]--; c = 1; } G.frac[p] = (u8)d; if (c) v_clocks(); }
static u16 pressed(void) { u16 k; IRQ_OFF; k = taps; taps = 0; if (tapp) k |= K_P; tapp = 0; IRQ_ON; return k; }
static u16 key(void) { u16 k; u8 f = (u8)ticks; while ((u8)ticks == f) {} tick++; k = pressed(); if (heldp && k & K_2) { opt.flip ^= 1; v_flip(); sv_opts(); return 0; } if (k) { rep = 0; if ((k & (K_U | K_D)) && (k & (K_L | K_R))) k &= ~(K_L | K_R); } else if (held & K_ARROWS) { if (++rep >= 18) { rep = 13; k = held & K_ARROWS; } } else rep = 0; return k; }
static u16 waitkey(void) { u16 k; v_hint(); do { k = key(); clock_run(); } while (!k); return k; }
static void hints(const char *a, const char *b, const char *c, const char *d) { hint[0] = a; hint[1] = b; hint[2] = c; hint[3] = d; }
static u16 quiet(void) { cutkeys = 0; stopf = 0; busy = 0; return pressed(); }
/* a job, with the clock going on by itself while it runs */
static u8 work(u8 f) { u8 r; busy = 1; v_hint(); r = job(f); busy = 0; return r; }
/* ---- menus ---- */
static const char *mit[10];
static u8 menu(const char *title, u8 n, u8 s) { u16 k; hints("CHOOSE", 0, 0, 0); v_menu(title, mit, n, s, 1); for (;;) { do { k = key(); clock_run(); } while (!k); if (k & K_U) s = s ? s - 1 : n - 1; if (k & K_D) s = s + 1 < n ? s + 1 : 0; if (k & (K_A | K_P)) return s; if (k & K_B) return 255; v_menu(title, mit, n, s, 0); } }
static u8 ask(const char *t, const char *yes) { mit[0] = "NO"; mit[1] = yes; return menu(t, 2, 0) == 1; }
/* ---- the rack: letters, blanks, gaps, or the vowels before the rest ---- */
static u8 place_of(u8 t) { if (t == 255) return 99; if (!t) return 98; return opt.vowels && t != 1 && t != 5 && t != 9 && t != 15 && t != 21 ? t + 32 : t; }
static void swap_slots(u8 i, u8 j) { u8 t, k; t = slot[i]; slot[i] = slot[j]; slot[j] = t; t = used[i]; used[i] = used[j]; used[j] = t; for (k = 0; k < np; k++) if (pslot[k] == i) pslot[k] = j; else if (pslot[k] == j) pslot[k] = i; if (sel == i) sel = j; else if (sel == j) sel = i; }
static void arrange(void) { u8 i, j; for (i = 1; i < 7; i++) for (j = i; j && place_of(slot[j - 1]) > place_of(slot[j]); j--) swap_slots(j, j - 1); }
static void rack_now(void) { u8 i, j, n = 0; const u8 *r = G.rack[G.watched ? G.turn : 0]; for (i = 0; i < 27; i++) for (j = r[i]; j; j--) slot[n++] = i; while (n < 7) slot[n++] = 255; for (i = 0; i < 7; i++) used[i] = 0; np = 0; arrange(); sel = 0; }
/* ---- options ---- */
static u8 cycle(u8 v, u8 n) { return v + 1 < n ? v + 1 : 0; }
static void options(void) { u8 k = 0; for (;;) { static const char *const pl[4] = {"SIM 1 PLY", "SIM 2 PLIES", "SIM 3 PLIES", "SIM 4 PLIES"};
    mit[0] = opt.light ? "COLORS LIGHT" : "COLORS DARK"; mit[1] = opt.nolabels ? "PREMIUM LABELS OFF" : "PREMIUM LABELS ON"; mit[2] = opt.nopoints ? "TILE POINTS OFF" : "TILE POINTS ON"; mit[3] = opt.vowels ? "RACK VOWELS FIRST" : "RACK A TO Z"; mit[4] = opt.lower ? "BLANKS LOWER CASE" : "BLANKS UPPER CASE"; mit[5] = opt.styled ? "PLAYS STYLED" : "PLAYS (BRACKETS)"; mit[6] = pl[opt.plies - 1]; mit[7] = opt.noshow ? "SHOW SIMMING OFF" : "SHOW SIMMING ON"; mit[8] = opt.flip ? "LEFT-HANDED" : "RIGHT-HANDED"; mit[9] = "BACK";
    k = menu("OPTIONS", 10, k); if (k == 0) { opt.light ^= 1; } else if (k == 1) opt.nolabels ^= 1; else if (k == 2) opt.nopoints ^= 1; else if (k == 3) { opt.vowels ^= 1; arrange(); } else if (k == 4) opt.lower ^= 1; else if (k == 5) opt.styled ^= 1; else if (k == 6) opt.plies = opt.plies == 4 ? 1 : opt.plies + 1; else if (k == 7) opt.noshow ^= 1; else if (k == 8) { opt.flip ^= 1; v_flip(); } else break; v_theme(); }
  sv_opts(); }
/* 3 for a new one, 2 to review this one first, 0 to go on */
static u8 newgame(void) { u8 k; if (!G.n) return 3; mit[0] = "NEW GAME"; mit[1] = "REVIEW GAME"; mit[2] = "CONTINUE GAME"; k = menu("NEW GAME?", 3, 0); return k < 2 ? 3 - k : 0; }
static void unseen(void) { v_unseen(); hints("BACK", 0, 0, 0); waitkey(); }
/* ---- the person's turn ---- */
static u8 laid(u8 i) { u8 k; for (k = 0; k < np; k++) if (psq[k] == i) return k; return 255; }
static u8 filled(u8 i) { return let[i] || laid(i) != 255; }
static u8 beyond(u8 i) { return (i & 15) == 15 || i >= 240; }
/* the tiles laid as a play in pv, with its score: 0 a play, 1 not in a line, 2 a gap, 3 it joins nothing */
static u8 lay_check(void) { u8 i, k, s, d, lo = 255, hi = 0, c, t, st, o, touch = 0, wm = 1; u16 ms = 0, cs = 0; for (i = 0; i < np; i++) { if (psq[i] < lo) lo = psq[i]; if (psq[i] > hi) hi = psq[i]; } d = np == 1 ? down : !!((lo ^ hi) & 0xF0); for (i = 0; i < np; i++) if (d ? (psq[i] ^ lo) & 15 : (psq[i] ^ lo) & 0xF0) return 1;
  if (np == 1) { if (d ? !let[(u8)(lo - 16)] && !let[(u8)(lo + 16)] : !let[(u8)(lo - 1)] && !let[(u8)(lo + 1)]) d ^= 1; if (!d && !let[(u8)(lo - 1)] && !let[(u8)(lo + 1)]) d = 0; }
  st = d ? 16 : 1; o = 17 - st; while (let[(u8)(lo - st)]) lo -= st; pv.sq = lo; pv.dir = d; k = 0; c = 0; for (s = lo; ; s += st) { i = laid(s); t = i != 255 ? ptile[i] : let[s]; if (!t || beyond(s)) break; { u8 v = t & BLANK ? 0 : points[t]; if (i == 255) { ms += v; pv.t[c++] = 0; touch = 1; } else { u8 b = bon[s], z = s, y; u16 x = 0; u8 cross = 0; if (b == 1) v *= 2; if (b == 2) v *= 3; if (b == 3) wm *= 2; if (b == 4) wm *= 3; ms += v; pv.t[c++] = t; k++; if (s == 0x77 && !onboard) touch = 1; for (z = s - o; (y = let[z]) != 0; z -= o) { cross = 1; if (!(y & BLANK)) x += points[y]; } for (z = s + o; (y = let[z]) != 0; z += o) { cross = 1; if (!(y & BLANK)) x += points[y]; } if (cross) { touch = 1; x += v; cs += b == 3 ? x * 2 : b == 4 ? x * 3 : x; } } } }
  pv.len = c; pv.n = np; for (; c < 16; c++) pv.t[c] = 0; if (k != np) return 2; if (!touch || pv.len < 2) return onboard || pv.len > 1 ? 3 : 4; pv.score = ms * wm + cs + (np == 7 ? 50 : 0); return 0; }
static void preview(void) { u8 r; if (!np) { v_msg(focus == F_RACK ? "PICK A TILE" : "YOUR TURN", focus == F_RACK ? C_DIM : C_GOOD); return; } r = lay_check(); if (!r) v_play_msg(&pv); else v_msg(r == 1 ? "NOT IN ONE LINE" : r == 2 ? "THERE IS A GAP" : r == 4 ? "TWO LETTERS AT LEAST" : onboard ? "MUST TOUCH A TILE" : "MUST COVER THE CENTER", C_DIM); }
static void nextsel(void) { u8 i; for (i = 0; i < 7; i++) { if (slot[sel] != 255 && !used[sel]) return; sel = cycle(sel, 7); } }
static void set_zoom(u8 z) { if (zoom == z) return; zoom = z; v_board(); v_side(); }
static u8 pickletter(void) { u8 c = 5; u16 k; hints("TAKE", "BACK", 0, 0); for (;;) { s_start(); s_str("BLANK IS "); s_ch('@' + c); s_str(" < >"); v_msg(line, C_GOOD); k = waitkey(); if (k & (K_U | K_R)) c = c == 26 ? 1 : c + 1; if (k & (K_D | K_L)) c = c == 1 ? 26 : c - 1; if (k & (K_A | K_P)) return c; if (k & K_B) return 0; } }
static void lay_tile(void) { u8 t, i; if (np == 7 || filled(cur) || slot[sel] == 255 || used[sel]) return; t = slot[sel]; if (!t) { t = pickletter(); if (!t) return; t |= BLANK; } psq[np] = cur; ptile[np] = t; pslot[np++] = sel; used[sel] = 1; i = cur; v_sq(i); do i += down ? 16 : 1; while (!beyond(i) && filled(i)); t = cur; if (!beyond(i)) cur = i; v_cursor(t); nextsel(); v_rack(); if (zoom) v_side(); }
static void take(u8 k) { used[pslot[k]] = 0; sel = pslot[k]; np--; for (; k < np; k++) { psq[k] = psq[k + 1]; ptile[k] = ptile[k + 1]; pslot[k] = pslot[k + 1]; } }
static void take_last(void) { u8 w = cur; if (!np) return; cur = psq[np - 1]; take(np - 1); v_cursor(w); v_rack(); if (zoom) v_side(); }
static void take_all(void) { while (np) take(np - 1); }
static void shuffle(void) { u8 i, j; for (i = 6; i; i--) { j = (u8)((u8)(tick * 7 + (u8)ticks + i * 13) % (u8)(i + 1)); if (i != j) swap_slots(i, j); } nextsel(); v_rack(); }
static void no_play(u8 d) { u8 i; for (i = 0; i < 16; i++) pv.t[i] = 0; pv.dir = d; pv.sq = pv.len = pv.n = 0; pv.score = pv.eq = 0; }
static u8 exchange(void) { u16 k; u8 i, n; take_all(); focus = F_SWAP; set_zoom(0); v_all(); sel = 0; for (;;) { v_rack(); v_msg("MARK TILES TO EXCHANGE", C_GOOD); hints("MARK", "BACK", 0, "EXCHANGE"); k = waitkey(); if (k & K_L) sel = sel ? sel - 1 : 6; if (k & K_R) sel = cycle(sel, 7); if ((k & K_A) && slot[sel] != 255) used[sel] ^= 1;
    if (k & K_B) { for (i = 0; i < 7; i++) used[i] = 0; focus = F_BOARD; return 0; }
    if (k & (K_P | K_2)) { no_play(EXCHANGE); n = 0; for (i = 0; i < 7; i++) if (used[i]) pv.t[n++] = slot[i]; if (!n) continue; pv.len = pv.n = n; focus = F_NONE; return 1; } } }
static void on_rack(u8 on) { focus = on ? F_RACK : F_BOARD; if (on) nextsel(); if (on && autozoom) set_zoom(1); v_rack(); }
/* 1 the play is made, 2 the game is given up for its review, 3 for a new one */
static u8 person(void) { static const char *const it[8] = {"PLAY", "EXCHANGE", "PASS", "UNSEEN TILES", "MIX RACK", "TAKE BACK", "OPTIONS", "NEW GAME"}; u16 k; u8 i, j, m, tryit = 0; focus = F_BOARD; rack_now(); zoom = 0; v_all(); preview(); pressed();
  for (;;) { if (focus == F_RACK) hints(filled(cur) ? "BOARD" : "LAY", np ? "LIFT" : "BACK", "MIX", zoom ? "SMALL" : "LARGE"); else hints(laid(cur) != 255 ? "LIFT" : let[cur] ? 0 : "RACK", np ? "LIFT" : 0, "TURN", zoom ? "SMALL" : "LARGE");
    k = waitkey();
    if (k & K_P) { i = !np; for (j = i; j < 8; j++) mit[j - i] = it[j]; m = menu("YOUR TURN", 8 - i, 0); if (m == 255) { v_all(); preview(); continue; } m += i; tryit = 0;
      if (!m) tryit = 1; else if (m == 1) { if (G.nbag < 7) { v_all(); v_msg("UNDER 7 TILES IN THE BAG", C_BLANK); continue; } if (exchange()) return 1; } else if (m == 2) { if (ask("PASS?", "YES, PASS")) { take_all(); no_play(PASS); return 1; } } else if (m == 3) unseen(); else if (m == 4) shuffle(); else if (m == 5) take_all(); else if (m == 6) options(); else if ((m = newgame()) != 0) { take_all(); return m; }
      v_all(); preview(); if (tryit && !lay_check()) return 1; continue; }
    if (k & K_1) { if (focus == F_RACK) shuffle(); else { down ^= 1; v_sq(cur); if (np == 1) preview(); } continue; } if (k & K_2) { autozoom = !zoom; set_zoom(!zoom); continue; }
    if (focus == F_BOARD) { i = cur; if ((k & K_U) && i >= 16) i -= 16; if (k & K_D) { if (i < 224) i += 16; else { on_rack(1); v_sq(cur); preview(); continue; } } if ((k & K_L) && (i & 15)) i--; if ((k & K_R) && (i & 15) < 14) i++; if (i != cur) { j = cur; cur = i; v_cursor(j); }
      if (k & K_A) { if (let[cur]) continue; if ((i = laid(cur)) != 255) { take(i); v_sq(cur); } on_rack(1); preview(); } if (k & K_B) { take_last(); preview(); } }
    else { if (k & K_L) { do sel = sel ? sel - 1 : 6; while (used[sel] && np < 7); v_rack(); } if (k & K_R) { do sel = cycle(sel, 7); while (used[sel] && np < 7); v_rack(); }
      if (k & K_A) { if (filled(cur)) on_rack(0); else { lay_tile(); if (np == 7) on_rack(0); } preview(); } if (k & K_D) { down ^= 1; v_sq(cur); preview(); } if (k & K_U) { on_rack(0); preview(); } if (k & K_B) { if (np) take_last(); else on_rack(0); preview(); } } } }
/* ---- MAGPIE's turn: with a clock an eighth of what is left, never more ---- */
static void plan(void) { s16 l = running ? G.left[G.turn] : 9999; u8 b = G.rack[G.turn][0]; think_.nerf = G.watched && !G.turn ? opt.lev1 : opt.level; think_.how = think_.tries = 0; think_.blim = b > 1 ? 12 : 0; think_.limit = 0;
  if (l < 9999) { think_.limit = l < 6 ? 45 : l > 2000 ? 15000 : (u16)l * 7 + (l >> 1); if (b) think_.blim = l < 40 ? 1 : l < 90 ? 4 : l < 240 ? 8 : b > 1 ? 12 : 0; }
  if (think_.nerf) return; if (!G.nbag && l >= 30) { think_.how = 1; think_.tries = 24; } else if (G.nbag == 1 && l >= 150) { think_.how = 2; think_.tries = 4; } }
static u16 shownat; static const char *const paces[4] = {"PACE SLOW", "PACE NORMAL", "PACE FAST", "STEP BY STEP"};
/* what the person wants while MAGPIE plays itself. 0: go on; 2, 3 as newgame() */
static u8 watching(u16 k) { static const u16 wait[4] = {400, 210, 60, 0}; u8 m;
  for (;;) { if (k & K_A) { if (opt.pace == 3) return 0; halt ^= 1; } if (k & (K_L | K_R)) { opt.pace = (opt.pace + (k & K_R ? 1 : 3)) & 3; halt = opt.pace == 3; }
    if (k & K_P) { mit[0] = paces[opt.pace]; mit[1] = "UNSEEN TILES"; mit[2] = "OPTIONS"; mit[3] = "NEW GAME"; m = menu("MAGPIE VS MAGPIE", 4, 0); if (!m) { opt.pace = cycle(opt.pace, 4); halt = opt.pace == 3; } else if (m == 1) unseen(); else if (m == 2) options(); else if (m == 3 && (m = newgame()) != 0) return m; v_all(); }
    v_msg(halt && opt.pace < 3 ? "PAUSED" : paces[opt.pace], C_DIM); hints(halt ? "GO ON" : "WAIT", 0, "PACE < >" + 0, 0); hint[2] = 0; v_hint(); do { k = key(); if (!halt && (u16)(now() - shownat) >= wait[opt.pace]) return 0; } while (!k); } }
static u8 magpie(void) { u8 r; u16 k; think_.seed = rnd(256); think_.seed |= rnd(256) << 8; focus = F_NONE; hints(0, 0, 0, 0); rack_now(); v_rack();
  for (;;) { v_msg("MAGPIE IS THINKING", C_GOOD); if (G.watched && (r = watching(pressed())) != 0) return r; v_msg("MAGPIE IS THINKING", C_GOOD); cutkeys = G.watched ? 255 : 0; plan(); before = now();
    if (running && G.left[G.turn] > 0) { ABS(volatile u8, ZP_CKFR) = 60 - G.frac[G.turn]; ABS(volatile u8, ZP_CKON) = 1; } if (G.watched) hints("WAIT", 0, 0, 0); r = work(F_THINK); ABS(volatile u8, ZP_CKON) = 0; clock_run_as(r ? G.turn : 1 - G.turn); if (!r) { quiet(); return 0; } k = quiet(); pend_ = k; if ((r = watching(k)) != 0) return r; } }
/* ---- looking back ---- */
u8 grade(const Turn *t) { u8 h = t->nh & 7; s16 w = t->w, p = t->p; if (h & J_DECIDED) return p < 2 ? G_BEST : p < 16 ? G_GOOD : p <= 120 ? G_INACC : p <= 240 ? G_MISTAKE : G_BLUNDER; if (h == J_SOLVED) return w ? G_BLUNDER : !p ? G_BEST : p < 16 ? G_GOOD : p <= 56 ? G_INACC : p <= 120 ? G_MISTAKE : G_BLUNDER;
  return w < 3 ? G_BEST : w < 10 ? G_GOOD : w <= 30 ? G_INACC : w <= 70 ? G_MISTAKE : G_BLUNDER; }
static u8 ours(u8 i) { return G.watched || !who(i); }
static void tally(void) { u8 i, j, k, g; Turn *t, *q; sum.lost = sum.w = 0; sum.nworst = 0; for (i = 0; i < 5; i++) sum.count[i] = 0;
  for (i = 0; i < G.n; i++) { if (who(i) != whom) continue; t = &tl[i]; if (!t->rank) continue; g = grade(t); sum.count[g]++; sum.lost += t->p; sum.w += t->w; if (g < G_INACC) continue;
    for (j = 0; j < sum.nworst; j++) { q = &tl[sum.worst[j]]; k = grade(q); if (g != k ? g > k : t->w != q->w ? t->w > q->w : t->p > q->p) break; } if (j == 5) continue; if (sum.nworst < 5) sum.nworst++; for (k = sum.nworst - 1; k > j; k--) sum.worst[k] = sum.worst[k - 1]; sum.worst[j] = i; } }
void order(void) { u8 i, k, a, b; u32 x, z; for (i = 0; i < sim.arms; i++) ord[i] = i; if (!sim.n) { if (sim.judged < sim.arms) for (i = sim.judged; i && arm[ord[i - 1]].eq < arm[sim.judged].eq; i--) { ord[i] = ord[i - 1]; ord[i - 1] = sim.judged; } return; }
  for (i = 1; i < sim.arms; i++) { a = ord[i]; for (k = i; k; k--) { b = ord[k - 1]; if (!sim.cnt[a]) break; if (sim.cnt[b]) { x = sim.win[a] * sim.cnt[b]; z = sim.win[b] * sim.cnt[a]; if (x < z || (x == z && sim.eq[a] * (s32)sim.cnt[b] <= sim.eq[b] * (s32)sim.cnt[a])) break; } ord[k] = b; } ord[k] = a; } }
/* ---- the judged turns' plays and sums, one place a turn: the person's have as many as there are, watched games share ---- */
static Slot *slot_of(u8 i) { return &slots[(G.watched ? i : i >> 1) % SLOTS]; }
static void p24(u8 *q, u32 v) { q[0] = (u8)v; q[1] = v >> 8; q[2] = v >> 16; } static u32 g24(const u8 *q) { return q[0] | (u16)q[1] << 8 | (u32)q[2] << 16; }
static void slot_put(void) { Slot *s = slot_of(sim.turn); u8 k; Arm *a; s->turn = sim.turn; s->arms = sim.arms; s->plies = sim.plies; s->judged = sim.judged; for (k = 0, a = s->a; k < sim.arms; k++, a++) { pack(&arm[k], &a->sq); p24(a->win, sim.win[k]); p24(a->util, sim.util[k]); p24(a->esum, (u32)sim.eq[k]); a->cnt[0] = (u8)sim.cnt[k]; a->cnt[1] = sim.cnt[k] >> 8; } }
static void slot_get(u8 i) { Slot *s = slot_of(i); u8 k, same = s->plies == opt.plies; Arm *a; sim.turn = i; sim.arms = 0; sim.n = 0; sim.plies = opt.plies; sim.lead = shown[who(i)] - shown[1 - who(i)]; if (s->turn != i || !tl[i].rank) return; sim.arms = s->arms; sim.judged = s->judged;
  for (k = 0, a = s->a; k < sim.arms; k++, a++) { unpack(&a->sq, &arm[k]); if (same) { sim.win[k] = g24(a->win); sim.util[k] = g24(a->util); sim.eq[k] = (s32)(g24(a->esum) << 8) >> 8; sim.cnt[k] = a->cnt[0] | (u16)a->cnt[1] << 8; sim.n += sim.cnt[k]; } else { sim.win[k] = sim.util[k] = 0; sim.eq[k] = 0; sim.cnt[k] = 0; } } }
/* the grade from the sums: the static loss counts as 50 samples */
#define PRIOR 50
static s16 worthwin(s16 lost, u8 w, u8 bag) { static const u8 f[13] = {208, 208, 179, 159, 146, 136, 128, 122, 117, 112, 108, 105, 105}; u16 x = (u16)w * (250 - w); return (s16)(((s32)lost * (u8)(x >> 6) >> 4) * f[bag >> 3] >> 8); }
static void judge_look(void) { u8 b = 0, q = sim.judged, i; Turn *t = &tl[sim.turn]; u16 wb, wq, n; s16 lw, lp; s32 a; u32 x, z; if ((t->nh & 7) == J_SOLVED || !sim.n) return; for (i = 1; i < sim.arms; i++) if (sim.cnt[i]) { x = sim.util[i] * sim.cnt[b]; z = sim.util[b] * sim.cnt[i]; if (x > z || (x == z && sim.eq[i] * (s32)sim.cnt[b] > sim.eq[b] * (s32)sim.cnt[i])) b = i; } if (!sim.cnt[b] || !sim.cnt[q]) return;
  wb = (u16)(sim.win[b] * 40 / sim.cnt[b]); wq = (u16)(sim.win[q] * 40 / sim.cnt[q]); n = sim.n; lw = (s16)wb - (s16)wq; lp = (s16)(sim.eq[b] / (s32)sim.cnt[b]) - (s16)(sim.eq[q] / (s32)sim.cnt[q]);
  a = ((s32)lw * n + (s32)worthwin(t->lost, (u8)(wb / 40), t->bag) * PRIOR) / (s32)(n + PRIOR); if (a < 0) a = 0; t->w = (s16)((a + 5) / 10); a = ((s32)lp * n + (s32)t->lost * PRIOR) / (s32)(n + PRIOR); if (a < 0) a = 0; t->p = (s16)a; t->nh = n << 3 | (t->bag > 7 && (wb <= 50 || wb >= 9950) ? J_MIX | J_DECIDED : J_MIX); }
/* the letters before turn n */
static void letters_to(u8 n) { static Play q; u8 i, k, s; if (n != bdat) { i = 0; do let[i] = 0; while (++i); onboard = 0; for (i = 0; i < n; i++) { unpack_t(i, &q); if (q.dir > 1) continue; for (k = 0, s = q.sq; k < q.len; k++, s += q.dir ? 16 : 1) if (q.t[k]) { let[s] = q.t[k]; onboard++; } } bdat = n; crsok = 0; }
  shown[0] = shown[1] = 0; for (i = 0; i < n; i++) shown[who(i)] += tl[i].score; if (n >= G.n) { shown[0] = G.score[0]; shown[1] = G.score[1]; } }
static void light(void) { hl = 0; if (at >= G.n || (table && 0)) return; if (best != 255 && best < sim.arms) lit = arm[best]; else unpack_t(at, &lit); hl = &lit; }
static void set_goal(u8 up) { goal = (u16)rounds * 10 * sim.arms; if (sim.arms) while (goal < sim.n || (up && goal == sim.n)) goal += (u16)10 * sim.arms; }
static void show_turn(void) { best = 255; rounds = 1; letters_to(at); if (at < G.n) slot_get(at); else sim.arms = 0; order(); set_goal(0); light(); if (!table) v_board(); v_side(); }
static u8 rate(u8 i) { u8 r; arg = i; letters_to(i); cutkeys = 255; r = work(F_JUDGE); stopf = 0; cutkeys = 0; if (r) { sim.plies = opt.plies; slot_put(); } return r; }
/* samples until the goal or a button */
static u16 simulate(void) { u16 k; simming = 1; showing = !opt.noshow && !table && page == PG_REVIEW; if (showing) { hl = 0; v_board(); } if (page == PG_REVIEW) v_side(); pressed(); while (sim.n < goal) { cutkeys = 255; if (!work(F_STEP)) { if (!stopf) sim.n = goal; break; } judge_look(); order(); if (showing) v_board(); v_side(); if (taps | tapp) break; } simming = 0; showing = 0; k = quiet(); slot_put(); return k; }
static void review(u8 from) { u16 k; u8 i, n; at = from; page = PG_REVIEW; focus = F_NONE; np = 0; table = 0; zoom = 0; v_clear(); show_turn();
  for (;;) { n = at < G.n && sim.arms; hints(!n ? (at < G.n ? "RATE" : 0) : (tl[at].nh & 7) == J_SOLVED || sim.arms < 2 ? 0 : sim.n >= goal ? "MORE" : "SIM", "BACK", 0, table ? "BOARD" : "TABLE"); k = waitkey();
   again: if ((k & K_R) && at + 1 < G.n) { at++; show_turn(); } if ((k & K_L) && at) { at--; show_turn(); }
    if (sim.arms && (k & (K_U | K_D))) { i = 255; if (best != 255) for (i = 0; ord[i] != best; i++) {} if (k & K_D) i = i + 1 < sim.arms || i == 255 ? i + 1 : i; else i = i == 255 ? 255 : i - 1; i = i == 255 ? 255 : ord[i]; if (i != best) { best = i; light(); if (!table) v_board(); v_side(); } }
    if (k & K_2) { table ^= 1; v_clear(); if (!table) v_board(); v_side(); } if (k & K_P) { i = opt.plies; options(); v_clear(); if (i != opt.plies) show_turn(); else { if (!table) v_board(); v_side(); } }
    if ((k & K_A) && at < G.n) { if (!sim.arms) { hints(0, "STOP", 0, 0); rate(at); show_turn(); } else if ((tl[at].nh & 7) != J_SOLVED && sim.arms > 1) { set_goal(1); hints("STOP", 0, 0, 0); k = simulate() & ~(K_A | K_B); light(); if (!table) v_board(); v_side(); if (k) goto again; } } if (k & K_B) return; } }
/* the summary. After a second of quiet the turns are simulated one by one, the one with the least samples first */
static u8 next_turn(void) { u8 i, b = 255; u16 l = 65535, n; for (i = 0; i < G.n; i++) if (ours(i)) { n = tl[i].nh >> 3; if (tl[i].rank && (tl[i].nh & 7) != J_SOLVED && n < (u16)rounds * 10 * (tl[i].rank == NOTTOP ? 6 : 5) && n < l && slot_of(i)->turn == i && slot_of(i)->arms > 1) { l = n; b = i; } } return b; }
static u16 idle(void) { u16 k; u8 i, n = 0; hints("REVIEW", simming ? "STOP" : 0, more ? "MORE" : 0, 0); v_hint(); for (;;) { if ((k = key()) != 0) return k; if (more || ++n < 60) continue; i = next_turn(); if (i == 255) { more = 1; hints("REVIEW", 0, "MORE", 0); v_side(); v_hint(); continue; }
    at = i; letters_to(i); slot_get(i); order(); goal = (u16)rounds * 10 * sim.arms; hints("REVIEW", "STOP", 0, 0); simming = 1; v_side(); k = simulate(); tally(); v_side(); if (k) return k; n = 58; } }
static void sum_show(void) { page = PG_SUM; hl = 0; tally(); v_clear(); v_side(); }
static void after(u8 whole) { u8 i, k; u16 w; s16 d = G.score[0] - G.score[1]; focus = F_NONE; np = 0; whom = 0; zoom = 0; rack_now(); v_all();
  if (whole) { if (G.watched && d) v_msg(d > 0 ? "MAGPIE 1 WINS." : "MAGPIE 2 WINS.", C_GOOD); else v_msg(d > 0 ? "YOU WIN!" : d ? "MAGPIE WINS." : "A TIE.", d >= 0 ? C_GOOD : C_BLANK); pressed(); for (i = 0; i < 90; i++) if (key()) break; v_msg("PRESS ANY BUTTON TO REVIEW", C_GOOD); hints(0, 0, 0, 0); pressed(); do {} while (!key()); }
  for (i = 0; i < SLOTS; i++) slots[i].turn = 255; for (i = 0; i < G.n; i++) tl[i].rank = 0; done = todo = msel = simming = 0; for (i = 0; i < G.n; i++) if (ours(i)) todo++; more = 0; rounds = 1; table = 0; sum_show(); hints(0, "STOP", 0, 0);
  for (i = 0; i < G.n; i++) if (ours(i)) { pressed(); if (!rate(i)) { more = 1; break; } done++; tally(); v_side(); } done = todo; quiet(); v_side();
  for (;;) { w = idle(); if ((w & K_U) && msel) msel--; if ((w & K_D) && msel < sum.nworst) msel++; if (G.watched && (w & (K_L | K_R))) { whom ^= 1; msel = 0; tally(); } if ((w & K_1) && more) { rounds++; more = 0; } if (w & K_B) more = 1; if (w & K_ARROWS) v_side();
    if ((w & K_A) && G.n) { k = rounds; review(msel ? sum.worst[msel - 1] : 0); rounds = k; table = 0; sum_show(); if (msel > sum.nworst) msel = 0; } if (w & K_P) { mit[0] = "NEW GAME"; mit[1] = "OPTIONS"; mit[2] = "BACK"; k = menu("REVIEW", 3, 0); if (!k && ask("NEW GAME?", "YES")) return; if (k == 1) options(); sum_show(); } } }
/* ---- */
static void overtime(void) { u8 p; s16 l, pen; if (!G.timed) return; for (p = 0; p < 2; p++) { l = G.left[p]; pen = 0; while (l < 0) { l += 60; pen += 10; } G.score[p] -= pen; G.last[p] -= pen; } }    /* ten points for each minute over, or part of one */
void game_begin(u16 s, u8 f) { u8 i, j, t; seed = s ? s : 1; G.nbag = 0; for (i = 0; i < 27; i++) { G.rack[0][i] = G.rack[1][i] = 0; for (j = dist[i]; j; j--) G.bag[G.nbag++] = i; } for (i = 0; i < 20; i++) rnd(2); for (i = 99; i; i--) { j = (u8)rnd(i + 1); t = G.bag[i]; G.bag[i] = G.bag[j]; G.bag[j] = t; }
  G.score[0] = G.score[1] = 0; G.last[0] = G.last[1] = 0; G.zeros = G.over = G.n = 0; G.turn = f; draw_up(f); draw_up(1 - f); i = 0; do let[i] = 0; while (++i); onboard = 0; bdat = 0; crsok = 1; G.watched = opt.watch; G.timed = minutes[opt.clk]; G.left[0] = G.left[1] = (s16)G.timed * 60; G.frac[0] = G.frac[1] = 0; }
void game_over_time(void) { if (G.over) overtime(); }
static const char *const levels[5] = {"FULL POWER", "RATED 2200", "RATED 1800", "RATED 1400", "RATED 1000"};
static u8 title(void) { static const Play name = {0, 0, 0x73, ACROSS, 6, 6, {13, 1, 7, 16, 9, 5}}; static const char *const cn[4] = {"UNTIMED", "5 MINUTES", "10 MINUTES", "25 MINUTES"}, *const fn[3] = {"DRAW FOR FIRST", "YOU START", "MAGPIE STARTS"}; static char l1[14], l2[14]; u8 k = kept == 1 ? 6 : 0, i; G.over = 1; G.n = 0; running = 0; i = 0; do let[i] = 0; while (++i); onboard = 0; bdat = 0; crsok = 1; np = 0; focus = F_NONE; zoom = 0; page = PG_GAME; lit = name; hl = &lit; v_clear(); v_board();
  for (;;) { mit[0] = "NEW GAME"; mit[1] = opt.watch ? "SELF-PLAY" : "YOU PLAY"; for (i = 0; levels[opt.lev1][i]; i++) l1[i + 2] = levels[opt.lev1][i]; l1[i + 2] = 0; for (i = 0; levels[opt.level][i]; i++) l2[i + 2] = levels[opt.level][i]; l2[i + 2] = 0; l1[0] = '1'; l2[0] = '2'; l1[1] = l2[1] = ' '; mit[2] = opt.watch ? l1 : levels[opt.level]; mit[3] = opt.watch ? l2 : fn[opt.first]; mit[4] = cn[opt.clk]; mit[5] = "OPTIONS"; mit[6] = "LAST GAME";
    k = menu(
#ifdef DICT_CSW24
      "CSW24",
#else
      "NWL23",
#endif
      6 + (kept == 1), k == 255 ? 0 : k); if (k == 0 || k == 6) break; if (k == 1) opt.watch ^= 1; if (k == 2) { if (opt.watch) opt.lev1 = cycle(opt.lev1, LEVELS); else opt.level = cycle(opt.level, LEVELS); } if (k == 3) { if (opt.watch) opt.level = cycle(opt.level, LEVELS); else opt.first = cycle(opt.first, 3); } if (k == 4) opt.clk = cycle(opt.clk, 4); if (k == 5) { options(); v_clear(); v_board(); } } hl = 0; sv_opts(); return k; }
void app(void) { u8 r, i; u16 t; opt.plies = 2; opt.pace = 1; opt.lower = 1; autozoom = 1;
#ifdef MINE
  opt.vowels = opt.styled = 1; opt.lower = 0;
#endif
  sv_open(); v_theme(); v_flip(); for (;;) { r = title(); if (r) { v_clear(); v_msg("ONE MOMENT.", C_GOOD); if (!sv_again()) continue; } else { t = SEED ? SEED : now() * 31 + tick; game_begin(t, opt.watch || !opt.first ? (t >> 3 ^ t) & 1 : opt.first - 1); sv_new(); }
    page = PG_GAME; cur = 0x77; down = 0; focus = F_NONE; r = 0; halt = opt.pace == 3; hl = 0; if (G.n) { unpack_t(G.n - 1, &lit); hl = &lit; } shownat = now() - 400; rack_now(); v_clear(); v_all();
    while (!G.over) { running = G.timed != 0; before = now(); if (!G.watched && !G.turn) { for (;;) { r = person(); clock_run(); if (r > 1) break; i = np; v_msg("ONE MOMENT.", C_DIM); hints(0, 0, 0, 0); focus = F_NONE; r = work(F_PLAY); before = now(); if (!r) break; { char w[17]; for (i = 0; i < 16 && badword[i]; i++) w[i] = '@' + (badword[i] & 31); w[i] = 0; s_start(); s_str(w); s_str(" IS NO WORD"); } v_msg(line, C_BLANK); hints("BACK", 0, 0, 0); waitkey(); } if (r > 1) break; } else { if ((r = magpie()) != 0) break; }
      running = 0; np = 0; focus = F_NONE; zoom = 0; if (G.over) overtime(); sv_turn(); unpack_t(G.n - 1, &lit); hl = &lit; rack_now(); v_all(); shownat = now(); }
    running = 0; if (r == 3) continue; G.over = 1; after(r != 2); } }
