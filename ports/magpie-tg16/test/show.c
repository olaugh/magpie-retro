/* build/show.pce: positions of a real game (../samplepos) on the machine, and the engine at work on them: it finds the plays with the whole dictionary and simulates them while the picture stands.
   The board: I next position, II light or dark, SELECT the other layout, RUN the review. The review: I MORE, when every play has had its ten samples; II; SELECT next position; RUN back.
   A simulation that is left goes on where it was (store.c) */
#include "video.h"
#include "sim.h"
#include "store.h"
#include "tg_engine.h"
#include "samplepos.h"
extern const u8 txb[], txbw[]; static u8 scene, wide, table; static char s[24]; static u8 n, yy;
static void ch(char c) { s[n++] = c; s[n] = 0; }
static void num(s16 v) { static char d[6]; u8 k = 0; if (v < 0) { ch('-'); v = -v; } do { d[k++] = '0' + (u8)((u16)v % 10); v = (u16)v / 10; } while (v); while (k) ch(d[--k]); }
static u16 X(u8 x) { return L->panx + x; }
static u8 across_(void) { return L->px1 - L->px0; }
#define COORDW (L->w == 320 ? 21 : 15)  /* the widest coordinate and a gap: words begin in one column */
/* "11F": figures with their strong strokes, the letter as in words */
static void coord(u8 y, const char *p, u8 c) { u16 x = X(L->px0); static char o[2]; while (*p && *p != ' ') { o[0] = *p; if (*p >= '0' && *p <= '9') { if (*p == '1' && p[1] >= '0' && p[1] <= '9') o[0] = ';'; x = v_fig(x, y, o, c); } else x = L->w == 320 ? v_fig(x, y, o, c) : v_text(x, y, o, c); p++; } }
static Layout nl;
/* the coordinate at the left, the word in its column; set closer if it does not fit in room. Returns whether it fits */
static u8 play(u8 y, const char *p, u8 c, u8 room, u8 draw) { const Layout *was = L; u8 ok; if (p[0] == 'e' && p[1] == 'x') { if (draw) v_text(X(L->px0), y, "ex", c); } else if (draw) coord(y, p, c); while (*p != ' ') p++; p++;
  if (v_wid(p) + COORDW > room) { nl = *L; nl.tx = txb; nl.txw = txbw; L = &nl; } ok = v_wid(p) + COORDW <= room; if (draw) v_text(X(L->px0) + COORDW, y, p, c); L = was; return ok; }
static void bar(u8 x, u8 y, u8 h, u8 c) { g_fill(X(x), y, L->w - X(x) - 2, h, c); }
static void rule(void) { g_fill(X(L->px0), yy + 1, across_() + 1, 1, P_LINE); yy += 5; }
static void hint(u16 x, u8 y, const char *t) { u8 c = P_AMBER; static char o[2]; for (; *t; t++) { if (*t == ' ') c = P_QUIET; o[0] = *t; x = v_text(x, y, o, c); } }
static const u8 gc[5] = {P_GOOD, P_TEXT, P_AMBER, P_ORANGE, P_BAD}; static const char *const gn[5] = {"BEST", "GOOD", "INACCURACY", "MISTAKE", "BLUNDER"};
static void scores(const SamplePos *p) { u8 k, thin = L->w == 256, y = thin ? 5 : 2, h = thin ? 20 : 15; for (k = 0; k < 2; k++, y += h + 2) { const char *t = k ? "8:15" : "9:41"; if (!k) bar(0, y, h, P_SEL); g_fill(X(0), y, 2, h, k ? P_IT : P_ME); v_text(X(L->px0), y + (thin ? 2 : 4), k ? "MAGPIE" : "YOU", P_TEXT);
    v_fig(X(thin ? L->px0 : table ? 60 : 37), y + (thin ? 11 : 4), t, k ? P_QUIET : P_TEXT); v_figr(X(L->px1), y + (thin ? 2 : 4), k ? p->theirs : p->mine, P_TEXT); } yy = y; }
static void history(const SamplePos *p) { u8 k; v_text(X(L->px0), yy, p->bag, P_QUIET); yy += 9; rule(); for (k = 0; k < 7; k++) { u8 it = p->second >> k & 1, c = it ? P_QUIET : P_TEXT, h = L->rowh, w = v_figw(p->sc[k]) + 4, two = !play(0, p->play[k], 0, across_() - w, 0); if (two) h += L->rowh; if (k == p->sel) bar(0, yy - 1, h, P_SEL); g_fill(X(0), yy - 1, 2, h - 1, it ? P_IT : P_ME);
    if (two && !play(0, p->play[k], 0, across_(), 0)) { const char *q = p->play[k]; coord(yy, q, c); v_figr(X(L->px1), yy, p->sc[k], c); while (*q != ' ') q++; nl = *L; nl.tx = txb; nl.txw = txbw; { const Layout *was = L; L = &nl; v_text(X(L->px0), yy + L->rowh, q + 1, c); L = was; } yy += h; continue; }        /* so long that it needs a line from the edge on */
    play(yy, p->play[k], c, two ? across_() : across_() - w, 1); yy += h; v_figr(X(L->px1), yy - L->rowh, p->sc[k], c); } }
/* a square as the position has it */
static void square(const SamplePos *p, u8 r, u8 c) { u8 k, kd = Q_PLAIN; char h = p->bd[r][c]; u8 t = h == '.' ? 0 : h >= 'a' ? (h - 'a' + 1) | BLANK : h - '@'; for (k = 0; k < p->nlast; k++) if (p->last[k][0] == r && p->last[k][1] == c) kd = Q_LASTP; for (k = 0; k < p->npend; k++) if (p->pend[k][0] == r && p->pend[k][1] == c) { kd = Q_PENDP; t = p->pend[k][2]; } v_square(r, c, t, kd, r == p->crow && c == p->ccol ? 1 + p->cdown : 0); }
static void board(const SamplePos *p) { u8 r, c, k; v_coords(); for (r = 0; r < 15; r++) for (c = 0; c < 15; c++) square(p, r, c); for (k = 0; k < 7; k++) v_racktile(k, p->rack[k], p->marks >> k & 1); }
/* the plays of a sample on the board, only what changes: the play looked at stays while it is tried again, the replies go with the next sample */
static u8 on[24], ont[24], non, stay;
static void take_off(u8 from) { while (non > from) { non--; square(&samplepos[scene], on[non] >> 4, on[non] & 15); } }
void sim_show(u8 p, const Play *q) { u8 i, sq = q->sq, k; if (!SHOWPLAYS) return; if (!p) { if (non && stay && q->dir <= DOWN && on[0] == q->sq && ont[0] == (q->t[0] ? q->t[0] : ont[0])) { for (i = k = 0; i < q->len; i++, sq += q->dir ? 16 : 1) if (q->t[i]) { if (k >= stay || on[k] != sq || ont[k] != q->t[i]) break; k++; } if (i == q->len && k == stay) { take_off(stay); return; } } take_off(0); stay = 0; }
  sq = q->sq; if (q->dir <= DOWN) for (i = 0; i < q->len; i++, sq += q->dir ? 16 : 1) if (q->t[i] && non < 24) { on[non] = sq; ont[non++] = q->t[i]; v_square(sq >> 4, sq & 15, q->t[i], Q_SIMP, 0); } if (!p) stay = non; }
/* the position for the engine: the tiles one by one */
static void setup(const SamplePos *p) { static Play q; static u8 r[27]; u8 i, c, k; const char *b; board_clear(); q.len = q.n = 1; q.dir = ACROSS; for (i = 0; i < 15; i++) for (c = 0; c < 15; c++) { char h = p->bd[i][c]; if (h == '.') continue; q.sq = i << 4 | c; q.t[0] = h >= 'a' ? (h - 'a' + 1) | BLANK : h - '@'; board_play(&q); }
  for (i = 0; i < 27; i++) r[i] = orack[i] = 0; for (i = 0; i < 7; i++) if (p->rack[i] != 255) r[p->rack[i]]++; for (k = 0; k < p->npend; k++) { c = p->pend[k][2]; r[c & BLANK ? 0 : c]++; }
  inbag = 0; for (b = p->bag; *b >= '0' && *b <= '9'; b++) inbag = inbag * 10 + *b - '0'; if (!inbag) for (b = p->unseen; *b; b++) orack[*b == '?' ? 0 : *b - '@']++; rack_set(r); }
static void name(const Play *p) { u8 i, sq = p->sq, c = sq & 15, r = sq >> 4, in = 0; n = 0; s[0] = 0; if (p->dir >= EXCHANGE) { ch('e'); ch('x'); ch(' '); for (i = 0; i < p->n; i++) ch(p->t[i] ? '@' + p->t[i] : '?'); return; } if (p->dir == DOWN) { ch('A' + c); num(r + 1); } else { num(r + 1); ch('A' + c); } ch(' ');
  for (i = 0; i < p->len; i++) { u8 t = p->t[i]; if (!t) { if (!in) ch('('); in = 1; t = let[0][sq]; } else if (in) { ch(')'); in = 0; } ch(t & BLANK ? 'a' - 1 + (t & 31) : '@' + t); sq += p->dir == DOWN ? 16 : 1; } if (in) ch(')'); }
static void tenths(s16 v, u8 sign) { if (v < 0) { ch('-'); v = -v; } else if (sign) ch('+'); num(v / 10); if (v < 1000) { ch('.'); ch('0' + (u8)(v % 10)); } }
static s16 eighth10(s16 v) { return v < 0 ? -(s16)(((s32)-v * 10 + 4) >> 3) : (s16)(((s32)v * 10 + 4) >> 3); }
static u8 top0; static u16 goal_;
static struct { u8 arm; s16 a, b; } was_[9]; static u8 whole;
#define WINX (L->px1 - (L->w == 320 ? 38 : 28))
/* the plays, sorted by winning chances: before the simulation points and equity. Only lines that have changed are drawn again: this goes on after every sample */
static void list(void) { static u8 ord[9]; u8 i, k, y = top0, c, two = L->w == 256; if (whole) { bar(0, y, 9, P_PAGE); if (!two) v_text(X(L->px0), y, "PLAY", P_QUIET); v_right(X(WINX), y, sim.n ? "WIN%" : "PTS", P_QUIET); v_right(X(L->px1), y, "EQ", P_QUIET); for (i = 0; i < 9; i++) was_[i].arm = 255; whole = !sim.n; } y += 11;
  for (i = 0; i < sim.arms; i++) ord[i] = i; if (sim.n) for (i = 1; i < sim.arms; i++) { u8 a = ord[i]; for (k = i; k; k--) { u8 b = ord[k - 1]; u32 x = sim.win[a] * sim.cnt[b], z = sim.win[b] * sim.cnt[a]; if (x < z || (x == z && sim.eq[a] * (s32)sim.cnt[b] <= sim.eq[b] * (s32)sim.cnt[a])) break; ord[k] = b; } ord[k] = a; }
  { static s16 lw, le; for (i = 0; i < sim.arms; i++) { u8 a = ord[i], long_; s16 w, e = eighth10(sim.cnt[a] ? (s16)(sim.eq[a] / (s32)sim.cnt[a]) : arm[a].eq); w = sim.cnt[a] ? (s16)((sim.win[a] * 4 + (sim.cnt[a] >> 1)) / sim.cnt[a]) : arm[a].score; if (!i) lw = w, le = e;
      name(&arm[a]); long_ = two || !play(0, s, 0, across_() - 66, 0); if (y + (long_ ? 18 : 9) > (table ? 180 : L->racky - 2)) break; c = a == sim.judged ? P_AMBER : i ? P_TEXT : P_GOOD;
      if (was_[i].arm != a || was_[i].a != w || was_[i].b != e) { was_[i].arm = a; was_[i].a = w; was_[i].b = e; bar(0, y - 1, long_ ? 18 : 9, a == sim.judged ? P_SEL : P_PAGE); play(y, s, c, long_ ? across_() : across_() - 66, 1); if (long_) y += 9; n = 0; tenths(e, 1); v_figr(X(L->px1), y, s, c); n = 0; if (sim.cnt[a]) tenths(w, 0); else num(w); v_figr(X(WINX), y, s, c); } else if (long_) y += 9;
      y += L->rowh + (two ? 1 : 0); }
    /* the play made less the first, from the figures shown */
    if (sim.judged < sim.arms && sim.cnt[sim.judged] && table) { u8 g; s16 w, e; for (i = 0; ord[i] != sim.judged; i++) ; w = was_[i].a - lw; e = was_[i].b - le; g = !i || w > -3 ? 0 : w > -10 ? 1 : w >= -30 ? 2 : w >= -70 ? 3 : 4; bar(0, 183, 13, P_PAGE); g_fill(X(L->px0), 184, across_() + 1, 1, P_LINE); v_text(X(L->px0), 188, gn[g], gc[g]); n = 0; tenths(e, 1); v_figr(X(L->px1), 188, s, e < 0 ? gc[g] : P_TEXT); n = 0; tenths(w, 1); v_figr(X(WINX), 188, s, w < 0 ? gc[g] : P_TEXT); } } }
static void message(const char *t) { g_fill(L->msgx, L->msgy, L->panx - L->msgx, 8, C_PAGE); v_text(L->msgx, L->msgy, t, C_GOOD); }
/* how far it is: figures, and a line that fills up */
static void iters(void) { u16 w, d; n = 0; num(sim.n); if (table) { bar(0, top0 - 14, 8, P_PAGE); w = v_fig(X(L->px0), top0 - 14, s, P_TEXT); v_text(w, top0 - 14, " ITERS, 2 PLIES", P_QUIET); w = across_() + 1; d = sim.n >= goal_ ? w : (u16)((u32)sim.n * w / goal_); g_fill(X(L->px0), top0 - 5, w, 2, P_LINE); if (d) g_fill(X(L->px0), top0 - 5, d, 2, P_GOOD); }
  else { g_fill(L->msgx, L->msgy + 9, L->panx - L->msgx, 8, C_PAGE); v_text(v_text(L->msgx, L->msgy + 9, s, C_COORD), L->msgy + 9, " ITERS", C_COORD); } }
static void hints(u8 more) { u8 y = L->racky; const char *t = light ? "II DARK" : "II LIGHT"; bar(0, y, 17, P_PAGE); if (table) { if (more) hint(X(L->px0), y, "I MORE"); hint(X(L->px0), y + 9, t); hint(X(50), y, "SELECT POSITION"); hint(X(50), y + 9, "RUN BOARD"); }
  else { hint(X(L->px0), y, "I NEXT"); if (L->w == 320) hint(X(44), y, t); hint(X(L->px0), y + 9, "RUN REVIEW"); } }
static void all(void) { const SamplePos *p = &samplepos[scene]; busy = 0; non = stay = 0; v_init(table ? 2 : wide ? 0 : 1); board(p); g_fill(X(0), 0, L->w - L->panx, 224, P_PAGE); scores(p); if (!table) history(p); rule(); top0 = yy + (table ? 12 : 0); hints(0); whole = 1; message("THINKING."); busy = 1; }
static u8 made(const SamplePos *p) { static Play q; u8 i; if (scene != 2) return 255; q.dir = EXCHANGE; q.n = 0; for (i = 0; i < 7; i++) if (p->marks >> i & 1) q.t[q.n++] = p->rack[i]; q.eq = leave_after(&q); for (i = 0; i < sim.arms; i++) if (same_play(&arm[i], &q)) return i; sim_add(&q); return sim.arms - 1; }
u8 same_play(const Play *a, const Play *b) { u8 i; if (a->dir != b->dir || (a->dir <= DOWN && a->sq != b->sq) || a->n != b->n) return 0; for (i = 0; i < 16 && (a->dir <= DOWN || i < a->n); i++) if (a->t[i] != b->t[i]) return 0; return 1; }
u8 pad_taps(void);
int main(void) { u8 i, k, fresh = 1; scene = SCENE; light = LIGHT; wide = WIDE; table = TABLE; cutkeys = 0xFF; for (i = 0; i < SAMPLES; i++) st_sim_clear(i);
  for (;;) { const SamplePos *p; all(); p = &samplepos[scene]; setup(p); sim.plies = 2; sim_start(0, 0); goal_ = 0;
    if (!st_sim_get(scene)) { wanted = 5; blanks = 0; nerf = 0; generate(); sim.arms = 0; if (!simcut) { for (i = 0; i < ntop; i++) sim_add(&top[i]); sim.judged = made(p); } }
    if (sim.arms) { while (goal_ < sim.n || !goal_) goal_ += (u16)10 * sim.arms; if (table || !wide) list(); message(inbag ? "SIMMING." : "BAG EMPTY"); if (!inbag) busy = 0; else iters(); if (inbag && sim.n >= goal_) { busy = 0; message("DONE."); hints(1); } }
    for (;;) { k = pad_taps(); if (k & 1 && table) { k &= ~1; if (inbag && !busy) { goal_ += (u16)10 * sim.arms; busy = 1; message("SIMMING."); hints(0); } simcut = 0; } if (k) break; if (simcut) { simcut = 0; if (!sim.arms) break; continue; }
      if (inbag && sim.arms && sim.n < goal_ && sim_step()) { iters(); if (table || !wide) list(); if (sim.n >= goal_) { take_off(0); busy = 0; message("DONE."); hints(1); } } }
    simcut = 0; if (sim.arms) st_sim_put(scene); board_stash(0); if (k & (table ? 4 : 1)) scene = scene == SAMPLES - 1 ? 0 : scene + 1; if (k & 2) light ^= 1; if (!table && k & 4) wide ^= 1; if (k & 8) table ^= 1; } }
