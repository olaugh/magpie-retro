/* The test's player at the heat map, in the review after a simulation: every choice of its menu and every play, by keys or by mouse, in and out while samples go on; each time the board is compared with the counts.
   Called with side, best and so on as decide() finds them; returns 0 when it is through */
#include "heat.h"
#include "heatlog.h"
static FILE *hf; static int hstep, hgo, hwhere; static u32 hchecks, hsquares, undrawn; extern Heat *heat_room(u8 turn);
/* only a map that is this game's: one of the game before may still lie there, if the turn has not been simulated in this one */
static void heatwrite(u8 t) { static HeatLog r; const Heat *h; int i, in = 0; u32 n = 0; if (whose(t) != you && t != sim.turn) return; h = heat_room(t); if (!h || h->turn != t || !h->arms) return; for (i = 0; i < h->arms; i++) { n += h->from[i] + h->cnt[i]; if (same_play(&h->p[i], &G.t[t].p)) in = 1; } if (!in || !n || n != (sim.n && sim.turn == t ? sim.n : G.j[t].n)) return; if (!hf) { hf = fopen("HEAT.LOG", "wb"); if (!hf) return; } r.magic = HLOG; r.size = sizeof r; r.lex = opt.lex; r.map = wmp_on; r.you = you; r.turn = t; r.g = G; r.h = *h; fwrite(&r, sizeof r, 1, hf); fflush(hf); }
/* the pointer hides what is under it */
static int hidden_by(int x, int y, int w, int h) { return in_mouse && mx < x + w && mx + 17 > x && my < y + h && my + 18 > y; }
/* the two scores as they stand on the screen */
static u32 scoresum(void) { u32 s = 1; int x, y; for (y = 0; y < 2 * vid.l->scoreh; y++) for (x = vid.l->panx; x < vid.l->w; x++) if (!hidden_by(x, y, 1, 1)) s = s * 31 + (vid.bpp == 8 ? vid_ram[(u32)y * vid.l->w + x] : g_get(x, y)); else s *= 31; return s; }
/* is the board what the counts say? Only with the simulation at rest, since it is not drawn again after every sample */
extern u8 ipat[][4], iidx[32];
/* the pixel a color of the board has at a place on this screen */
static u8 inkat(int c, int x, int y) { return vid.bpp == 1 ? ipat[c][y & 3] >> (7 - (x & 7)) & 1 : vid.bpp == 2 ? ipat[c][y & 3] >> (6 - 2 * (x & 3)) & 3 : iidx[c]; }
static void heatsee(const char *when) { static const u8 kinds[8][8] = {{4,0,0,1,0,0,0,4}, {0,3,0,0,0,2,0,0}, {0,0,3,0,0,0,1,0}, {1,0,0,3,0,0,0,1}, {0,0,0,0,3,0,0,0}, {0,2,0,0,0,2,0,0}, {0,0,1,0,0,0,1,0}, {4,0,0,1,0,0,0,3}}; const Heat *h; int i, a, k = -1, hot = 0, n = 0, bad0 = bad, any; const u16 *c = 0;
  if (simming) return; show(); h = heat_room(at); if (!h) { for (a = 0; a < sim.arms; a++) if (sim.n && sim.turn == at && same_play(hl, &arm[a]) && sim.cnt[a]) k = a; if (heat_state != (k >= 0 && !opt.noheat ? 2 : 0)) BAD("%s: heat_state %d with no room for maps", when, heat_state) hchecks++; return; } for (a = 0; a < sim.arms; a++) if (k < 0 && same_play(hl, &arm[a])) k = a; any = sim.n && sim.turn == at && k >= 0 && sim.cnt[k] && h && h->turn == at && h->cnt[k] && h->from[k] + h->cnt[k] == sim.cnt[k]; if (sim.n && sim.turn == at && k >= 0 && sim.cnt[k] && !any) { if (env("RESUME", 0) && !h->cnt[k] && (h->turn != at || !h->arms || h->from[k] == sim.cnt[k])) any = 2; /* from another day */ else BAD("%s: turn %d has a simulation and no map", when, at) } if (opt.noheat) any = 0;
  if (heat_state != any) BAD("%s: heat_state %d, should be %d", when, heat_state, any) if (any == 2) { any = 0; undrawn++; } if (any) { int p = opt.heatply < sim.plies ? opt.heatply : sim.plies - 1; c = h->c[k][p][opt.heatseven]; for (i = 0; i < 240; i++) if (c[i] > hot) hot = c[i]; if (heat_hot != (h->turns[k][p] ? (hot * 1000 + h->turns[k][p] / 2) / h->turns[k][p] : 0)) BAD("%s: the legend says %d", when, heat_hot) if (heat_ply != p) BAD("%s: turn %d shown", when, heat_ply) }
  hchecks++;
  if (vid.bpp != 8) { for (i = 0; i < 240; i++) if ((i & 15) != 15 && !view[i] && !(hl && hl->dir <= DOWN && i >= hl->sq && (hl->dir ? !((i ^ hl->sq) & 15) && (i - hl->sq) / 16 < hl->len : i - hl->sq < hl->len))) {       /* the dots of every empty square; where there is a label, of the rows above it */
      static const u8 ground[5] = {C_EMPTY, C_DL, C_TL, C_DW, C_TW}; int r = i >> 4, q = i & 15, x = vid.l->bx + q * vid.l->sw, y = vid.l->by + r * vid.l->sh, kind = kinds[r > 7 ? 14 - r : r][q > 7 ? 14 - q : q], low = vid.bpp < 4, w = 0, u, v, rows, wrong = 0;
      if (any && c[i] && c[i] * 25 >= hot) { w = 1 + (int)(((double)c[i] / hot - .04) / .96 * 10 + .5 + 1e-9); n++; }
      rows = kind && !(d_opt & D_NOLABELS) ? (vid.l->th - vid.l->text->h) / 2 - 1 : w ? vid.l->th : 1; if (rows < 1) rows = 1;
      for (v = 0; v < rows; v++) for (u = 0; u < vid.l->tw; u++) { int e = (u ^ v) & 1, f = v & 1, g = (u ^ v) >> 1 & 1, m = v >> 1 & 1, o = e * 8 + f * 4 + g * 2 + m, ink = low && w ? C_BG : low && any ? C_BG : ground[kind];       /* o: the pixel's place among the 16 */
          if (w && vid.bpp == 1) { if (o < 1 + w * 14 / 11) ink = C_IVORY; } else if (w) { int red = w < 4 ? 0 : 2 * w - 6, all_ = w < 4 ? 2 + 2 * w : red > 8 ? red : 8; if (o < red) ink = C_RED; else if (o < all_) ink = C_AMBER; }
          if (g_get(x + u, y + v) != inkat(ink, x + u, y + v)) wrong++; }
      if (wrong && !hidden_by(x, y, vid.l->tw, vid.l->th)) { BAD("%s: turn %d square %02x: %d pixels are not those of heat %d", when, at, i, wrong, w) if (bad > bad0 + 3) return; } } hsquares += n; return; }
  for (i = 0; i < 240; i++) if ((i & 15) != 15) { int r = i >> 4, q = i & 15, x = vid.l->bx + q * vid.l->sw + vid.l->tw / 2, y = vid.l->by + r * vid.l->sh + 2, v = vid_ram[(u32)y * vid.l->w + x], tile = view[i] != 0, j, w = 0; if (hl && hl->dir <= DOWN) for (j = 0; j < hl->len; j++) if (hl->sq + j * (hl->dir ? 16 : 1) == i) tile = 1;
    if (!tile && any && c[i] && c[i] * 25 >= hot) { int kind = opt.plain ? 0 : kinds[r > 7 ? 14 - r : r][q > 7 ? 14 - q : q]; w = DX_HEATFIRST + kind * DX_HEATS + (int)(((double)c[i] / hot - .04) / .96 * 10 + .5 + 1e-9); n++; } if (w ? v != w : v >= DX_HEATFIRST) { BAD("%s: turn %d square %02x is %d, should be %d (%d of %d)", when, at, i, v, w, c ? c[i] : 0, hot) if (bad > bad0 + 3) return; } } hsquares += n; }
static int inmenu(void) { return side == P_MENU && mtitle == heat_title; }
static void pick(int item) { if (!inmenu()) { BAD("the heat map's menu is not there: panel %d, step %d", side, hstep) return; } if (style == 2) { if (!hit(REG_ITEM, item, 0)) BAD("no line %d to click", item) } else { while (msel != item && item < 4) { int m = msel; key(m < item ? KEY_DOWN : KEY_UP, 0); if (m < item ? item - m > 1 : m - item > 1) { int n = m < item ? item - m - 1 : m - item - 1; while (n--) key(m < item ? KEY_DOWN : KEY_UP, 0); } break; } key(KEY_ENTER, 0); } }
static int play(int i) { if (style == 2) return hit(REG_ITEM, i, 0); if (i == best) return 1; key(i > best ? KEY_DOWN : KEY_UP, 0); return 1; }
static int heatplay(void) { static int left_, p0, s0, back, mx0, my0; static u32 n0, sc0; static u32 t0;

  switch (hstep) {
  case 0: heatsee("at first"); p0 = opt.heatply < sim.plies ? opt.heatply : sim.plies - 1; s0 = opt.heatseven; hstep = 1; left_ = 0; return 1;
  case 1: heatsee("a play"); if (left_ >= best_of(at)->n || !hit(REG_ITEM, 0, 0)) { hstep = 2; return 1; } qh = qt; if (style == 2) { if (!hit(REG_ITEM, ++left_, 0)) left_ = 99; } else { left_++; key(KEY_DOWN, 0); } return 1;      /* every play, one after the other */
  case 2: if (best != 1) { if (style == 2 ? !hit(REG_ITEM, 1, 0) : 0) { left_ = 0; hstep = 3; return 1; } if (style != 2) key(KEY_UP, 0); return 1; } hstep = 3;
  case 3: heatsee("best"); sc0 = scoresum(); mx0 = mx; my0 = my; does('h', MOD_CTRL); left_ = 0; hstep = 4; return 1;
  case 4: heatsee("the menu"); if (left_ == 0) { if (mx == mx0 && my == my0 && scoresum() != sc0) BAD("other scores over the heat map's page") shot("HMENU"); heatwrite(at); } if (left_ == 1) shot("PLY2"); if (left_++ < sim.plies) { pick(1); return 1; } if ((opt.heatply < sim.plies ? opt.heatply : sim.plies - 1) != p0) BAD("PLY does not come round: %d", opt.heatply) hstep = 5; pick(2); return 1;
  case 5: heatsee("bingos"); if (opt.heatseven == s0) BAD("bingos did not change") shot("BINGO"); hstep = 6; pick(0); return 1;
  case 6: heatsee("off"); if (!opt.noheat || heat_state) BAD("the heat map is not off") hstep = 7; pick(2); return 1;          /* a choice shows it again */
  case 7: heatsee("on again"); if (opt.noheat || opt.heatseven != s0) BAD("not on again") hstep = 8; if (rn(2)) pick(3); else does(KEY_ESC, 0); return 1;
  case 8: if (side != P_MOVES) { BAD("not back in the review") return 0; } heatsee("back"); hgo = 0; n0 = sim.n; does('m', MOD_CTRL); hstep = 9; t0 = now_ms(); return 1;                    /* on with the samples, and the keys go into the middle of them */
  case 9: if (hgo++ < 24) { u32 r = rn(5); if (inmenu()) { if (r < 3) pick(r); else does(KEY_ESC, 0); return 1; } if (r == 0) does('h', MOD_CTRL); else play(rn(best_of(at)->n + 1)); return 1; } if (inmenu()) { does(KEY_ESC, 0); return 1; } if (simming && sim.n < n0 + 40 && now_ms() - t0 < 200000UL) return 1; if (simming) does('m', MOD_CTRL); hstep = 10; return 1;
  case 10: heatsee("stopped"); snap('S'); heatwrite(at); back = at; hwhere = at ? at - 1 : at + 1; does(hwhere < at ? KEY_LEFT : KEY_RIGHT, 0); hstep = 11; return 1;
  case 11: heatsee("another turn"); if (at != hwhere) BAD("not at the other turn") if (!G.t[at].rank) does(KEY_ENTER, 0); hstep = 20; return 1;
  case 20: heatsee("rated only"); does('h', MOD_CTRL); hstep = 21; return 1;                 /* the page where there is nothing to show yet */
  case 21: if (!inmenu() || (heat_state != 0) != (!opt.noheat && sim.n && sim.turn == at && sim.cnt[sim.judged])) BAD("the page at another turn: panel %d, state %d", side, heat_state) if (!heat_state && !opt.noheat) shot("HNONE"); does(KEY_ESC, 0); hstep = 22; return 1;
  case 22: does(hwhere < back ? KEY_RIGHT : KEY_LEFT, 0); hstep = 12; return 1;
  case 12: heatsee("the turn again"); if (whose(at) == you && !opt.noheat && heat_room(at) && !heat_state) BAD("the turn's map did not come back") does('h', MOD_CTRL); hstep = 13; return 1;
  case 13: if (opt.heatply != p0) { pick(1); return 1; } if (opt.heatseven != s0) { pick(2); return 1; } if (opt.noheat) { pick(0); return 1; } does(KEY_ESC, 0); hstep = 14; return 1;
  default: hstep = 0; return 0; } }
static void heatend(void) { SAY("heat map: %lu pictures compared with the counts, %lu squares with heat\n", (unsigned long)hchecks, (unsigned long)hsquares) if (undrawn) SAY("%lu of a simulation whose samples are from another day, without a map\n", (unsigned long)undrawn) if (hf) fclose(hf); }
