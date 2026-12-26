/* The game: the title, a turn by the pad, MAGPIE's turn, MAGPIE against itself, the review. After common/app.c, with the newest ports' ways: NEW GAME asks, simulations stop at ten samples a play and go on for more. It draws nothing itself */
#include "app.h"
#include "sim.h"
#include "saves.h"
u8 cur, down, focus, slot[7], used[7], sel, np, psq[7], ptile[7], side, phase, mn, msel, level, lev1, first, clk, watch, pace, halt, whom, at, best, simming, summing, more, rounds, done, todo, stopping, ending; static u8 pslot[7]; const Play *hl; const char *mitem[10], *mtitle; Opts opt; u16 goal; volatile u8 asking;
Play pv;                        /* the person's play */
/* what MAGPIE's last turn was allowed and did: the robot makes the same again */
struct { u8 blanks, how, tries, done, cut; u16 seed, limit; } asked;
static u8 tick;                 /* pictures waited for */
static const char *const levels[5] = {"FULL POWER", "RATED 2200", "RATED 1800", "RATED 1400", "RATED 1000"}, *const sides[2][5] = {{"1: FULL POWER", "1: RATED 2200", "1: RATED 1800", "1: RATED 1400", "1: RATED 1000"}, {"2: FULL POWER", "2: RATED 2200", "2: RATED 1800", "2: RATED 1400", "2: RATED 1000"}}, *const paces[4] = {"PACE SLOW", "PACE NORMAL", "PACE FAST", "STEP BY STEP"}, *const firsts[3] = {"DRAW FOR FIRST", "YOU START", "MAGPIE STARTS"}, *const cnames[4] = {"UNTIMED", "5 MINUTES", "10 MINUTES", "25 MINUTES"}, *const plnames[4] = {"SIM 1 PLY", "SIM 2 PLIES", "SIM 3 PLIES", "SIM 4 PLIES"};
/* ---- the pad and the clocks: whoever is to move pays for the time ---- */
static u16 before; static u8 running; static const u8 minutes[4] = {0, 5, 10, 25};
static void clock_run(void) { u16 n = v_ticks(), d = n - before; u8 p = G.turn, c = 0; before = n; if (!running) return; d += G.frac[p]; while (d >= 60) { d -= 60; if (G.left[p] > -5999) G.left[p]--; c = 1; } G.frac[p] = (u8)d; if (c) v_clocks(); }
/* the clock goes on by itself during a search */
static void ck_go(void) { if (running && G.left[G.turn] > 0) { ckfr = 60 - G.frac[G.turn]; ckon = 1; } }
static void ck_stop(void) { ckon = 0; }
static void frame_(void) { u8 f = (u8)v_ticks(); while ((u8)v_ticks() == f) ; tick++; }
/* what is pressed; the directions repeat */
static u8 rep, pend; static u8 key(void) { u8 k; frame_(); k = pad_taps() | pend; pend = 0; if (k) { rep = 0; if ((k & (K_U | K_D)) && (k & (K_L | K_R))) k &= (u8)~(K_L | K_R); } else if (held & 0xF0) { if (++rep >= 18) { rep = 14; k = held & 0xF0; } } else rep = 0; return k; }
static u8 waitkey(void) { u8 k; v_hint(); do { k = key(); clock_run(); } while (!k); return k; }
static void overtime(void) { u8 p; s16 l, pen; for (p = 0; p < 2; p++) { l = G.left[p]; pen = 0; while (l < 0) { l += 60; pen += 10; } G.score[p] -= pen; G.last[p] -= pen; } }       /* ten points for each minute over, or part of one */
/* ---- menus ---- */
static u8 inopt; static u8 menu(const char *title, u8 n, u8 start) { u8 k, r, was = side, keep = msel; mtitle = title; mn = n; msel = start; if (was != P_TITLE) side = P_MENU; for (;;) { v_side(); k = waitkey(); if (k & K_U) msel = msel ? msel - 1 : n - 1; if (k & K_D) msel = msel + 1 < n ? msel + 1 : 0; if (k & (K_A | K_S)) break; if (k & K_B) { msel = 255; break; } }
  r = msel; if (was != P_TITLE) { side = was; msel = keep; if (!inopt) v_side(); } return r; }       /* the summary has a line of its own chosen */
static u8 sure(const char *t) { mitem[0] = "NO"; mitem[1] = "YES"; return menu(t, 2, 0) == 1; }
/* ---- the rack: letters, blanks, gaps, or vowels before the rest ---- */
static u8 place_of(u8 t) { if (t == 255) return 99; if (!t) return 98; return opt.vowels && !(t == 1 || t == 5 || t == 9 || t == 15 || t == 21) ? t + 32 : t; }
static void swap_slots(u8 i, u8 j) { u8 t, k; t = slot[i]; slot[i] = slot[j]; slot[j] = t; t = used[i]; used[i] = used[j]; used[j] = t; for (k = 0; k < np; k++) if (pslot[k] == i) pslot[k] = j; else if (pslot[k] == j) pslot[k] = i; if (sel == i) sel = j; else if (sel == j) sel = i; }
static void arrange(void) { u8 i, j; for (i = 1; i < 7; i++) for (j = i; j && place_of(slot[j - 1]) > place_of(slot[j]); j--) swap_slots(j, j - 1); }
static void rack_show(const u8 *r) { u8 i, j, n = 0; for (i = 1; i < 28; i++) { u8 t = i == 27 ? 0 : i; for (j = 0; j < r[t]; j++) slot[n++] = t; } while (n < 7) slot[n++] = 255; for (i = 0; i < 7; i++) used[i] = 0; arrange(); sel = 0; v_rack(); }
static void rack_now(void) { rack_show(G.rack[G.watched ? G.turn : you]); }
/* ---- what the backup RAM keeps, if there is one (src/saves.c): the choices, and the game as its seed and its plays ---- */
#ifdef DICT_CSW24
#define DICTNO 1
#else
#define DICTNO 0
#endif
#define SETS 14
static u8 keeps, head[SV_HEAD]; static u8 *const kept[SETS] = {&opt.light, &opt.nolabels, &opt.nopoints, &opt.vowels, &opt.lower, &opt.styled, &opt.noshow, &opt.plies, &level, &lev1, &first, &clk, &watch, &pace}; static const u8 most[SETS] = {1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 2, 3, 1, 3};
static u8 sbuf[SV_SET];
static void sets_put(void) { u8 i; if (!keeps) return; for (i = 0; i < SV_SET; i++) sbuf[i] = i < SETS ? *kept[i] : 0; sbuf[SV_SET - 1] = 1; sv_set_put(sbuf); }
static void sets_get(void) { u8 i; if (!sv_set_get(sbuf) || sbuf[SV_SET - 1] != 1 || !sbuf[7]) return; for (i = 0; i < SETS; i++) if (sbuf[i] > most[i]) return; for (i = 0; i < SETS; i++) *kept[i] = sbuf[i]; }
/* after each play. The old game goes only when the new one has its first */
static void turn_save(u8 p) { if (keeps < 2) return; if (G.n == 1) sv_game_new(head); sv_turn_put(G.n - 1, &turn_of(G.n - 1)->p, G.left[p], G.frac[p]); }
/* ---- options: the same list from everywhere ---- */
static void options(void) { static const char *keep[10]; u8 k = 0, i, wn = mn, ws = msel; const char *wt = mtitle; for (i = 0; i < 10; i++) keep[i] = mitem[i]; inopt = 1;
  for (;;) { mitem[0] = opt.light ? "COLORS LIGHT" : "COLORS DARK"; mitem[1] = opt.nolabels ? "PREMIUM LABELS OFF" : "PREMIUM LABELS ON"; mitem[2] = opt.nopoints ? "TILE POINTS OFF" : "TILE POINTS ON"; mitem[3] = opt.vowels ? "RACK VOWELS FIRST" : "RACK A TO Z"; mitem[4] = opt.lower ? "BLANKS LOWER CASE" : "BLANKS UPPER CASE"; mitem[5] = opt.styled ? "PLAYS STYLED" : "PLAYS (BRACKETS)"; mitem[6] = plnames[opt.plies - 1]; mitem[7] = opt.noshow ? "SHOW SIMMING OFF" : "SHOW SIMMING ON"; mitem[8] = "BACK";
    k = menu("OPTIONS", 9, k); if (k == 0) { opt.light ^= 1; v_theme(); } else if (k == 1) opt.nolabels ^= 1; else if (k == 2) opt.nopoints ^= 1; else if (k == 3) { opt.vowels ^= 1; arrange(); v_rack(); } else if (k == 4) opt.lower ^= 1; else if (k == 5) opt.styled ^= 1; else if (k == 6) opt.plies = opt.plies == 4 ? 1 : opt.plies + 1; else if (k == 7) opt.noshow ^= 1; else break; if (k == 1 || k == 2 || k == 4) { v_fresh(); v_board(); v_rack(); } }
  sets_put(); inopt = 0; for (i = 0; i < 10; i++) mitem[i] = keep[i]; mn = wn; msel = ws; mtitle = wt; v_side(); }
static void peek(void) { u8 was = side; side = P_UNSEEN; v_side(); waitkey(); side = was; v_side(); }
/* 3 for a new one, 2 to review this one first, 0 to go on */
static u8 newgame(void) { u8 k; if (!G.n) return 3; mitem[0] = "YES, NEW GAME"; mitem[1] = "REVIEW GAME"; mitem[2] = "CONTINUE GAME"; k = menu("NEW GAME?", 3, 0); return k < 2 ? 3 - k : 0; }
/* ---- the person's turn ---- */
static u8 pvr; static void moveto(u8 i) { cur = i; v_board(); }
static u8 laid(u8 i) { u8 k; for (k = 0; k < np; k++) if (psq[k] == i) return k; return 255; }
static u8 filled(u8 i) { return let[0][i] || laid(i) != 255; }
static u8 beyond(u8 i) { return (i & 15) == 15 || i >= 240; }
static void preview(void) { pvr = E_LINE; if (np) pvr = check_play(psq, ptile, np, &pv); if (!np) v_msg(focus == F_RACK ? "PICK A TILE" : "YOUR TURN", focus == F_RACK ? MS_QUIET : MS_GOOD); else if (pvr == E_LINE) v_msg("NOT IN ONE LINE", MS_QUIET); else if (pvr == E_GAP) v_msg("THERE IS A GAP", MS_QUIET); else if (pvr == E_TOUCH) v_msg(onboard ? "MUST TOUCH A TILE" : "MUST COVER THE CENTER", MS_QUIET); else v_play_msg(&pv); }
static void nextsel(void) { u8 i; for (i = 0; i < 7; i++) { if (slot[sel] != 255 && !used[sel]) return; sel = sel == 6 ? 0 : sel + 1; } }
static u8 pickletter(void) { u8 c = 5, k; for (;;) { asking = c; s_start(); s_str("BLANK IS: "); s_ch('@' + c); v_msg(line, MS_GOOD); k = waitkey(); if (k & (K_U | K_R)) c = c == 26 ? 1 : c + 1; if (k & (K_D | K_L)) c = c == 1 ? 26 : c - 1; if (k & (K_A | K_S)) { asking = 0; return c; } if (k & K_B) { asking = 0; return 0; } } }
static void lay_tile(void) { u8 t, i; if (np == 7 || filled(cur) || slot[sel] == 255 || used[sel]) return; t = slot[sel]; if (!t) { t = pickletter(); if (!t) { preview(); return; } t |= BLANK; }
  psq[np] = cur; ptile[np] = t; pslot[np++] = sel; used[sel] = 1; i = cur; do i += down ? 16 : 1; while (!beyond(i) && filled(i)); if (!beyond(i)) cur = i; v_board(); nextsel(); v_rack(); preview(); }
static void take(u8 k) { used[pslot[k]] = 0; sel = pslot[k]; np--; for (; k < np; k++) { psq[k] = psq[k + 1]; ptile[k] = ptile[k + 1]; pslot[k] = pslot[k + 1]; } }
static void take_last(void) { if (!np) return; cur = psq[np - 1]; take(np - 1); v_board(); v_rack(); preview(); }
static void take_all(void) { while (np) take(np - 1); v_board(); v_rack(); }
static void shuffle(void) { u8 i; for (i = 6; i; i--) { u8 j = (u8)((u8)(tick * 7 + (u8)v_ticks() + i * 13) % (u8)(i + 1)); if (i != j) swap_slots(i, j); } nextsel(); v_rack(); }
static u8 try_play(void) { u8 i; if (!np) return 0; pvr = check_play(psq, ptile, np, &pv); if (pvr == OK) return 1; if (pvr != E_WORD) { preview(); return 0; } s_start(); for (i = 0; i < 16 && badword[i]; i++) s_ch('@' + badword[i]); s_str(" IS NOT A WORD"); v_msg(line, MS_BAD); return 0; }
static u8 passing(void) { u8 i; for (i = 0; i < 16; i++) pv.t[i] = 0; pv.dir = PASS; pv.sq = pv.len = pv.n = 0; pv.score = pv.eq = 0; return 1; }
static u8 exchange(void) { u8 k, i, n; take_all(); focus = F_SWAP; sel = 0; v_board(); for (;;) { v_rack(); v_msg("MARK TILES TO EXCHANGE", MS_GOOD); k = waitkey(); if (k & K_L) sel = sel ? sel - 1 : 6; if (k & K_R) sel = sel == 6 ? 0 : sel + 1; if ((k & K_A) && slot[sel] != 255) used[sel] ^= 1;
    if (k & K_B) { for (i = 0; i < 7; i++) used[i] = 0; focus = F_BOARD; v_rack(); v_board(); preview(); return 0; }
    if (k & K_S) { n = 0; for (i = 0; i < 16; i++) pv.t[i] = 0; for (i = 0; i < 7; i++) if (used[i]) pv.t[n++] = slot[i]; if (!n) continue; pv.dir = EXCHANGE; pv.sq = 0; pv.score = 0; pv.len = pv.n = n; pv.eq = leave_after(&pv); return 1; } } }
static void to_board(void) { focus = F_BOARD; v_rack(); v_board(); preview(); }
static void to_rack(void) { focus = F_RACK; nextsel(); v_board(); v_rack(); preview(); }
/* returns 1 with the play in pv, 2 when the game is given up for its review, 3 for a new one */
static u8 person(void) { static const char *const it[8] = {"PLAY", "EXCHANGE", "PASS", "UNSEEN TILES", "MIX RACK", "TAKE BACK", "OPTIONS", "NEW GAME"}; u8 k, i, j, m; np = 0; focus = F_BOARD; rack_show(G.rack[you]); v_board(); preview(); pad_taps();
  for (;;) { k = waitkey();
    if (k & K_S) { i = !np; for (j = i; j < 8; j++) mitem[j - i] = it[j]; m = menu("YOUR TURN", 8 - i, 0); if (m == 255) continue; m += i;
      if (!m) { if (try_play()) return 1; } else if (m == 1) { if (G.nbag < 7) v_msg("UNDER 7 TILES IN THE BAG", MS_BAD); else if (exchange()) return 1; } else if (m == 2) { if (sure("PASS?")) { take_all(); return passing(); } } else if (m == 3) peek(); else if (m == 4) shuffle(); else if (m == 5) { take_all(); preview(); } else if (m == 6) options(); else if ((m = newgame()) != 0) { take_all(); return m; } continue; }
    if (k & K_C) { if (focus == F_RACK) shuffle(); else { down ^= 1; v_board(); } continue; }
    if (focus == F_BOARD) { i = cur; if ((k & K_U) && i >= 16) i -= 16; if (k & K_D) { if (i < 224) i += 16; else { to_rack(); continue; } } if ((k & K_L) && (i & 15)) i--; if ((k & K_R) && (i & 15) < 14) i++; if (i != cur) moveto(i);
      if (k & K_A) { if (let[0][cur]) continue; if ((i = laid(cur)) != 255) { take(i); v_board(); v_rack(); } to_rack(); } if (k & K_B) take_last(); }
    else { if (k & K_L) { do sel = sel ? sel - 1 : 6; while (used[sel] && np < 7); v_rack(); } if (k & K_R) { do sel = sel == 6 ? 0 : sel + 1; while (used[sel] && np < 7); v_rack(); }
      if (k & K_A) { if (filled(cur)) to_board(); else { lay_tile(); if (np == 7) to_board(); } } if (k & K_D) { down ^= 1; v_board(); } if (k & K_U) to_board(); if (k & K_B) { if (np) take_last(); else to_board(); } } } }
/* ---- MAGPIE's turn. A search has 20 seconds, less as its clock runs down: an eighth of what is left ---- */
#define LONGEST 1200
#define LOWTIME 20
#define ENDPLAY 24
#define BAGPLAYS 4
static u16 turn_limit(void) { s16 l = G.left[G.turn]; if (!running || l >= 160) return LONGEST; if (l < 4) return 30; return (u16)(l << 3) - (l >> 1); }
/* letters a blank is tried as, 0 for all: fewer as the clock runs down */
static u8 blank_letters(void) { s16 l = G.left[G.turn]; u8 low = LOWTIME; if (!running || (!rk[0] && (inbag || !orack[0]))) return 0; if (rk[0] > 1) low += low >> 1; if (l < low) return 1; l -= low; if (l < low) return 4; l -= low; return l < low ? 8 : 0; }
static void think(void) { s16 l = running ? G.left[G.turn] : 999; u8 was = e_short; busy = 1; before = v_ticks();     /* the drawing is not on its account, as it is not on the person's */
  nerf = G.watched && !G.turn ? lev1 : level; nseed = asked.seed; wanted = 1; blanks = asked.blanks = blank_letters(); asked.how = asked.tries = asked.done = 0; e_limit = asked.limit = turn_limit(); ck_go();
  if (!nerf && !inbag && l >= 20) { asked.how = 1; endtry = 16; asked.tries = ENDPLAY; endticks = e_limit; if (running) e_limit >>= 1; endgame(0, ENDPLAY); asked.done = endused; endticks = 0; }
  else if (!nerf && inbag == 1 && l >= 60) { asked.how = 2; asked.tries = BAGPLAYS; asked.done = onebag(BAGPLAYS, G.turn, G.score[G.turn] - G.score[1 - G.turn], e_limit, 0); }
  else generate();
  ck_stop(); e_limit = 0; asked.cut = e_short - was; nerf = 0; blanks = 0; busy = 0; }
static u16 shownat;
/* what the person wants while MAGPIE plays itself, once the next play is known (cut 0) or its search was stopped by a button (1). 0: go on; 2, 3 as newgame() */
static u8 watching(u8 cut, u8 k) { static const u16 wait[4] = {400, 210, 90, 0}; u8 m;
  for (;;) { if (k & K_A) { if (pace == 3) return 0; halt ^= 1; } if ((k & K_B) && pace < 3) { halt = 1; return 0; } if (k & (K_L | K_R)) { pace = (pace + (k & K_R ? 1 : 3)) & 3; halt = pace == 3; }
    if (k & K_S) { mitem[0] = paces[pace]; mitem[1] = "UNSEEN TILES"; mitem[2] = "OPTIONS"; mitem[3] = "NEW GAME"; m = menu("MAGPIE VS MAGPIE", 4, 0); if (!m) { pace = (pace + 1) & 3; halt = pace == 3; } else if (m == 1) peek(); else if (m == 2) options(); else if (m == 3 && (m = newgame()) != 0) return m; }
    if (cut) return 0; v_msg(halt && pace < 3 ? "PAUSED" : paces[pace], MS_QUIET); v_hint(); do { k = key(); if (!halt && (u16)(v_ticks() - shownat) >= wait[pace]) return 0; } while (!k); } }
static u8 again(Play *p); static u8 magpie(void) { static Play p; u8 k, r; asked.seed = rnd(256); asked.seed |= rnd(256) << 8; focus = F_NONE; cutkeys = G.watched ? 255 : 0; pad_taps();
  for (;;) { v_hint(); v_msg("MAGPIE IS THINKING", MS_GOOD); game_ready(); simcut = 0; think(); k = simcut; simcut = 0; p = top[0]; clock_run(); if (!G.watched) break;
    /* a search stopped by a button is begun anew with the same seed. Its time stays on the clock */
    if ((r = watching(k, pad_taps())) != 0) { cutkeys = 0; return r; } before = v_ticks(); if (!k) break; }
  cutkeys = 0; running = 0; game_ready(); again(&p);   /* a search leaves its own value in it, a weak level leaves out the last tiles' part, and the review compares equities */
  game_commit(&p); return 0; }
/* ---- looking back ---- */
static Play lit; static void light_play(void) { if (at >= G.n || !(sim.arms || (turn_of(at), 1))) { hl = 0; return; } lit = best != 255 && best < sim.arms ? arm[best] : turn_of(at)->p; hl = &lit; }
static void set_goal(u8 up) { goal = judge_goal(sim.arms); if (sim.arms) while (goal < sim.n || (up && goal == sim.n)) goal += (u16)10 * sim.arms; }
static void show_turn(void) { static u8 r[27]; hl = 0; best = 255; rounds = 1; judge_load(at); if (at < G.n) { unpack_rack(turn_of(at), r); rack_show(r); } order(); set_goal(0); light_play(); v_board(); v_side(); v_msg("", MS_QUIET); }
/* samples until the goal or a button. The table is drawn again after each, at most once a picture */
static void simulate(void) { u16 t = 0; set_goal(1); simming = 1; stopping = 0; v_msg("SIMMING.", MS_GOOD); v_hint(); busy = 1; simcut = 0; cutkeys = 255; if (!opt.noshow) hl = 0, v_board(); pad_taps(); v_side();
  while (sim.n < goal && !taps && sim_step()) if (v_ticks() != t) { t = v_ticks(); board_stash(0); turn_of(at); judge_look(); order(); v_side(); }
  cutkeys = 0; simcut = 0; busy = 0; simming = 0; pend = pad_taps() & ~(K_A | K_B); simshow_off();       /* I or II only stopped it; the others do what they always do */
  board_stash(0); judge_save(); order(); light_play(); v_board(); v_side(); v_msg("", MS_QUIET); }
static void review(u8 from) { u8 k, i, n; at = from; side = P_MOVES; focus = F_NONE; show_turn();
  for (;;) { k = waitkey(); if ((k & K_R) && at + 1 < G.n) { at++; show_turn(); } if ((k & K_L) && at) { at--; show_turn(); }
    if (sim.arms && (k & (K_U | K_D))) { n = best; for (i = 0; i < sim.arms && ord[i] != best; i++) ; if (best == 255) { if (k & K_D) n = ord[0] == sim.judged && sim.arms > NBEST ? ord[1] : ord[0]; } else { if (k & K_D) { do i++; while (i < sim.arms && sim.arms > NBEST && ord[i] == sim.judged); if (i < sim.arms) n = ord[i]; } else { do i--; while (i < 200 && sim.arms > NBEST && ord[i] == sim.judged); n = i < 200 ? ord[i] : 255; } } if (n != best) { best = n; light_play(); v_board(); v_side(); } }
    if (k & K_A) { turn_of(at); if (!sim.arms) { v_msg("RATING.", MS_GOOD); stopping = 1; v_hint(); busy = 1; cutkeys = K_B; pad_taps(); judge_make(at); cutkeys = 0; busy = 0; stopping = 0; pad_taps(); show_turn(); } else if (jc.how != J_SOLVED && sim.arms > 1) simulate(); }
    if (k & K_S) { i = opt.plies; options(); if (i != opt.plies) show_turn(); } if (k & K_B) return; } }
/* the summary waits for a button; after a second of quiet it goes on with the simulation of the turns that are judged, each to ten samples a play */
static u8 idle(void) { u8 k, i, n; v_hint(); for (n = 0; ; ) { if ((k = key()) != 0) return k; if (more || ++n < 60) continue; i = judge_next(); if (i == 255) { more = 1; v_msg("", MS_QUIET); v_side(); v_hint(); continue; }
    if (!judge_load(i)) { cutkeys = 255; busy = 1; pad_taps(); judge_make(i); busy = 0; cutkeys = 0; simcut = 0; letters_back(); if ((k = pad_taps()) != 0) return k; continue; }
    summing = i + 1; goal = judge_goal(sim.arms); s_start(); s_str("SIMMING TURN "); s_num(i + 1); s_ch('.'); v_msg(line, MS_GOOD); v_hint(); busy = 1; cutkeys = 255; simcut = 0;
    { u16 t = v_ticks(); while (sim.n < goal && !taps) { if (!sim_step()) { if (!simcut) sim.n = goal; break; } if ((u16)(v_ticks() - t) > 60) { t = v_ticks(); letters_back(); v_side(); board_stash(0); } } }
    cutkeys = 0; simcut = 0; busy = 0; judge_save(); letters_back(); summing = 0; tally(); v_side(); k = pad_taps(); if (k) { v_msg("", MS_QUIET); return k; } n = 58; } }
static void sum_show(void) { side = P_SUM; hl = 0; at = 255; letters_back(); rack_now(); v_board(); v_side(); v_msg("", MS_QUIET); }
static void after(u8 whole) { u8 i, k, n; s16 d = G.score[0] - G.score[1]; focus = F_NONE; hl = 0; np = 0; whom = 0; phase = 0; side = P_HIST; v_board(); rack_now(); v_side();
  if (whole) { ending = 1; v_hint(); if (G.watched && d) { s_start(); s_str("MAGPIE "); s_ch(d > 0 ? '1' : '2'); s_str(" WINS."); v_msg(line, MS_GOOD); } else v_msg(d > 0 ? "YOU WIN!" : d ? "MAGPIE WINS." : "A TIE.", d >= 0 ? MS_GOOD : MS_BAD); pad_taps(); waitkey(); ending = 0; }
  v_init(1); phase = 1; done = todo = msel = 0; for (i = 0; i < G.n; i++) if (ours(i)) todo++; tally(); side = P_SUM; hl = 0; letters_back(); v_board(); rack_now(); v_side(); stopping = 1; v_hint(); pad_taps(); cutkeys = K_B; busy = 1; v_msg("RATING THE TURNS.", MS_GOOD);
  for (i = 0; i < G.n; i++) if (ours(i)) { if (taps & K_B) break; if (!judge_make(i)) break; done++; letters_back(); tally(); v_side(); }
  cutkeys = 0; busy = 0; simcut = 0; stopping = 0; phase = 2; rounds = 1; more = 0; pad_taps(); sum_show();
  for (;;) { k = idle(); n = sum.nworst; if ((k & K_U) && msel) msel--; if ((k & K_D) && msel < n) msel++; if (G.watched && (k & (K_L | K_R))) { whom ^= 1; msel = 0; tally(); } if ((k & K_C) && more) { rounds++; more = 0; } if (k & K_B) more = 1; if (k & (K_U | K_D | K_L | K_R)) v_side();
    if ((k & K_A) && G.n) { i = rounds; review(msel ? sum.worst[msel - 1] : 0); rounds = i; tally(); if (msel > sum.nworst) msel = 0; sum_show(); } if (k & K_S) { mitem[0] = "NEW GAME"; mitem[1] = "OPTIONS"; mitem[2] = "BACK"; i = msel; k = menu("REVIEW", 3, 0); if (!k && sure("NEW GAME?")) return; msel = i; if (k == 1) options(); v_side(); } } }
/* ---- */
static u8 turn_(u8 v) { return v == 4 ? 0 : v + 1; }
/* the game of the backup RAM: played again from its seed, MAGPIE drawing its seeds as it did then. What does not fit ends it there, and it is played on from that turn */
static u8 last_there(void) { static Play p; u16 l; u8 f; return keeps == 2 && sv_game_get(head) && head[4] == DICTNO && sv_turn_get(0, &p, &l, &f); }
/* a play looked at again: its points and its static equity. 0: it cannot be made */
static u8 again(Play *p) { u8 k, q = p->sq; if (p->dir > DOWN) { p->score = 0; p->eq = p->dir == EXCHANGE ? leave_after(p) : 0; return 1; } np = 0; for (k = 0; k < p->len && np < 7; k++, q += p->dir ? 16 : 1) if (p->t[k]) { psq[np] = q; ptile[np++] = p->t[k]; } k = check_play(psq, ptile, np, &pv); np = 0; if (k != OK) return 0; *p = pv; return 1; }
static void overtime(void); static void game_begin(void) { game_new(head[0] | (u16)head[1] << 8, head[2] & 1); judge_clear(); G.watched = watch; G.timed = minutes[clk]; G.left[0] = G.left[1] = (s16)G.timed * 60; G.frac[0] = G.frac[1] = 0; }
static void game_again(void) { static Play p; u16 l; u8 f, i, k; watch = head[2] >> 1 & 1; level = head[2] >> 2 & 7; lev1 = head[2] >> 5; clk = head[3] & 3; if (level > 4) level = 0; if (lev1 > 4) lev1 = 0; game_begin();
  for (i = 0; !G.over && sv_turn_get(i, &p, &l, &f); i++) { if (G.watched || G.turn != you) { rnd(256); rnd(256); } game_ready();
    if (!again(&p)) break;
    k = G.turn; if (G.timed) { G.left[k] = l; G.frac[k] = f; } game_commit(&p); if (G.over && G.timed) overtime(); } }
static u8 title(void) { static const Play name = {0, 0, 0x73, ACROSS, 6, 6, {13, 1, 7, 16, 9, 5}}; u8 i, k, saved, raw; G.over = 1; G.n = 0; running = 0; board_clear(); np = 0; phase = 0; focus = F_NONE; hl = &name; for (i = 0; i < 7; i++) { slot[i] = 255; used[i] = 0; } v_init(0); side = P_TITLE; msel = 0; v_board(); v_rack();
#ifdef DICT_CSW24
  v_msg("WORDS: CSW24", MS_QUIET);
#else
  v_msg("WORDS: NWL23", MS_QUIET);
#endif
  k = bram_state(); if (!keeps && k == B_OK) v_msg("NO ROOM TO SAVE", MS_BAD); saved = last_there(); raw = k == B_RAW;
  for (;;) { mitem[6] = saved ? "LAST GAME" : "SET UP SAVING"; mitem[0] = "NEW GAME"; mitem[1] = watch ? "MAGPIE VS MAGPIE" : "YOU VS MAGPIE"; mitem[2] = watch ? sides[0][lev1] : levels[level]; mitem[3] = watch ? sides[1][level] : firsts[first]; mitem[4] = cnames[clk]; mitem[5] = "OPTIONS"; k = menu("MAGPIE", 6 + (saved || raw), msel == 255 ? 0 : msel); if (!k) break; if (k == 6) { if (saved) break; if (sure("ERASE MEMORY?")) { bram_format(); keeps = sv_begin(); raw = 0; } msel = 0; } if (k == 1) watch ^= 1; if (k == 2) { if (watch) lev1 = turn_(lev1); else level = turn_(level); } if (k == 3) { if (watch) level = turn_(level); else first = first == 2 ? 0 : first + 1; } if (k == 4) clk = (clk + 1) & 3; if (k == 5) options(); } hl = 0; sets_put(); return k; }
void app(void) { u8 r, p; u16 t; static Play last; opt.plies = 2; pace = 1;
#ifdef MINE
  opt.vowels = opt.styled = 1;
#endif
  keeps = sv_begin(); sets_get(); v_theme(); for (;;) { r = title(); t = v_ticks() * 31 + tick;
#ifdef SEED                     /* test/emus.sh: three emulators count their pictures a little differently */
  t = SEED;
#endif
  if (r) { v_msg("ONE MOMENT.", MS_GOOD); game_again(); } else { head[0] = t; head[1] = t >> 8; head[2] = (watch || !first ? (u8)((t >> 3 ^ t) & 1) : first - 1) | watch << 1 | level << 2 | lev1 << 5; head[3] = clk; head[4] = DICTNO; game_begin(); } phase = 0; cur = 0x77; down = 0; side = P_HIST; focus = F_NONE; r = 0; halt = pace == 3; hl = 0; if (G.n) { last = turn_of(G.n - 1)->p; hl = &last; } shownat = v_ticks(); v_msg("", MS_QUIET); rack_now(); v_board();
    while (!G.over) { game_ready(); running = 0; v_side(); before = v_ticks(); running = G.timed != 0; p = G.turn; if (!G.watched && G.turn == you) { r = person(); clock_run(); if (r > 1) break; running = 0; last = pv; focus = F_NONE; np = 0; game_commit(&last); } else { if ((r = magpie()) != 0) break; last = turn_of(G.n - 1)->p; } running = 0; turn_save(p); if (G.over && G.timed) overtime(); hl = &last; rack_now(); v_board(); shownat = v_ticks(); }
    running = 0; ckon = 0; if (r == 3) continue; G.over = 1; after(r != 2); } }
