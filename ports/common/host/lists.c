/* Are the plays in the lists whole? tools/lists.sh builds this with each console's own measures. Plays of 2 to 15 letters, with every kind of brackets and blanks and scores
   to 4 figures, are put into the history, the review, the simulation and the biggest mistakes; what panel.c draws is read back letter by letter from the pictures of the
   letters, and has to be the play's name and its figures, inside the panel, nothing on top of anything else, the newest play and the chosen line in sight */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../panel.c"
u8 *lexmem, *lvsmem, *wkmem; static u32 rs = 1; static u32 R(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
typedef struct { int x, y, h, c, used; u8 f[8]; } Ink; static Ink ink[4000]; static int nink, over, out; static u8 px[256][400]; typedef struct { int x, y, w, h; } Box; static Box box[50]; static int nbox;
static int bottom = PANH;       /* where the panel ends; with the message under it, the screen */
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { if (x + w > SCRW || y + h > bottom) out++; if (c == T_SEL && w == PANW && nbox < 50) box[nbox++] = (Box){x, y, w, h}; for (int j = y; j < y + h && j < 256; j++) for (int i = x; i < x + w && i < 400; i++) px[j][i] = 0; }
void g_bits(u16 x, u8 y, const u8 *f, u8 h, u8 c) { Ink *k = &ink[nink++]; k->x = x; k->y = y; k->h = h; k->c = c; k->used = 0; memset(k->f, 0, 8); memcpy(k->f, f, h); for (int j = 0; j < h; j++) for (int i = 0; i < 8; i++) if (f[j] << i & 0x80) { if (x + i >= SCRW || y + j >= bottom) out++; else over += px[y + j][x + i]++; } }
static Best B; Best *best_of(u8 n) { return &B; } u8 v_pad(void) { return 0; } u8 v_held(void) { return 0; } void v_kept(Kept *k, u8 a, u8 s) {} void best_keep(u8 n) {} u8 v_saved(void) { return 0; } void v_keep(void) {} void v_theme(void) {} void v_busy(u8 o) {} void v_work(void) {} u16 v_ticks(void) { return 0; }
#ifndef BIG     /* the Game Boy: its message is one line of 160 pixels, 4 a letter (view.c) */
void v_all(void) {} void v_sq(u8 i) {} void v_board(void) {} void v_rack(void) {} static int gbout; void v_msg(const char *s, u8 c) { int x = 1; while (*s) { if (*s != ' ' && x >= 156) gbout++; x += 4 + EXTRA(s); s++; } }
#endif
/* is this ink the letter ch in one of the three ways? */
extern const u8 font58[];
#define F2(ch) (font46 + (ch - 32) * 6)
static const u8 slim[8][6] = {{0x80,0x80,0x80,0x80,0x80,0},{0xC0,0x80,0x80,0x80,0xC0,0},{0xC0,0x80,0xC0,0x80,0xC0,0},{0xC0,0x80,0xC0,0x80,0x80,0},{0x80,0x80,0x80,0x80,0x80,0},{0x40,0x40,0x40,0x40,0x80,0},{0x80,0x80,0x80,0x80,0xC0,0},{0xE0,0x40,0x40,0x40,0x40,0}};
static int same(const u8 *a, const u8 *f, int h) { u8 m = 0; int s = 0; for (int i = 0; i < h; i++) m |= f[i]; if (!memcmp(a, f, h)) return 1; while (m && !(m & 0x80)) { m <<= 1; s++; } for (int i = 0; i < h; i++) if (a[i] != (u8)(f[i] << s)) return 0; return 1; }
/* exch before an exchange's tiles, as two signs */
#ifdef EXCHANGED
static const u8 ex8[2][8] = {{0x00, 0x00, 0x4A, 0xAA, 0xE4, 0x8A, 0x6A, 0x00}, {0x10, 0x10, 0xD8, 0x94, 0x94, 0x94, 0xD4, 0x00}}, ex6[2][6] = {{0x00, 0x4A, 0xA4, 0xC4, 0x6A, 0x00}, {0x10, 0xD8, 0x94, 0x94, 0xD4, 0x00}};
#else
#define EXCHANGED "ex "
#endif
static int is(const Ink *k, char ch) {
#ifdef EXSIGNS
  if (ch < 3) return !memcmp(k->f, k->h == 6 ? ex6[ch - 1] : ex8[ch - 1], k->h);
#endif
  if (k->h == FONTH && same(k->f, FONT + GLYPH(ch - 32), FONTH)) return 1; if (k->h != 6) return 0; if (same(k->f, F2(ch), 6)) return 1; const char *p = strchr("1CEFIJLT", ch); return ch && p && !memcmp(k->f, slim[p - "1CEFIJLT"], 6); }
static int cmp(const void *a, const void *b) { const Ink *p = a, *q = b; int d = (p->y + (p->h == 6 && FONTH == 8 ? 0 : 1)) - (q->y + (q->h == 6 && FONTH == 8 ? 0 : 1)); return d ? d : p->x - q->x; }
/* the name as it should be, not made by app.c. br: with its brackets */
static void name(char *o, const Play *p, int word, int br) { int in = 0; char *o0 = o; if (p->dir == EXCHANGE) { o += sprintf(o, EXCHANGED); if (word & 2) o += sprintf(o, "%d", p->n); else for (int i = 0; i < p->n; i++) *o++ = p->t[i] ? 64 + p->t[i] : '?'; *o = 0; return; } if (p->dir == PASS) { strcpy(o, "PASS"); return; }
  int r = p->sq >> 4, c = p->sq & 15; char rr = r < 9 ? '1' + r : '[' + r - 9; if (!(word & 1)) { *o++ = p->dir ? 'A' + c : rr; *o++ = p->dir ? rr : 'A' + c; *o++ = ' '; } for (int i = 0; i < p->len; i++) { int q = p->sq + (p->dir ? 16 * i : i), t = p->t[i], on = !t; if (on) t = let[0][q]; if (br && !(word & 1) && on != in) { *o++ = on ? '(' : ')'; in = on; } *o++ = (t & BLANK ? 96 : 64) + (t & 31); } if (in) *o++ = ')'; *o = 0; }
static long tried, wrong, rows2, bare; static const char *where; static char shown_[200];
static void bad(const char *what, const char *want) { if (++wrong <= 12) printf("%s, %s: %s, should be %s\n", where, what, shown_, want); }
/* the next ink in reading order has to be text; returns the row it began on. Spaces are not drawn */
static int at_, began, lastrow, firstx; static int reads(const char *t) { int k = at_, y0 = -99; for (; *t; t++) { if (*t == ' ') continue; if (k >= nink || !is(&ink[k], *t)) return 0; if (y0 == -99) { firstx = ink[k].x; y0 = ink[k].y; } lastrow = ink[k].y; k++; } began = at_; at_ = k; return 1; }
static void see(void) { int n = 0; for (int i = 0; i < nink && n < 190; i++) { char ch = '#'; for (int c = 33; c < 127; c++) if (is(&ink[i], c)) { ch = c; break; } if (i && ink[i].y > ink[i - 1].y + 2) shown_[n++] = '/'; shown_[n++] = ch; } shown_[n] = 0; }
static int either(const char *with, const char *without) { if (reads(with)) return 1; if (!reads(without)) return 0; if (strcmp(with, without)) bare++; return 1; }
/* the squares of one list, all in one column: the ink they start with. n: figures of the number before it */
static int colx; static void column(int k, int n) { if (colx < 0) colx = ink[k + n].x; else if (ink[k + n].x != colx) { char w[40]; sprintf(w, "%d, not %d pixels in", ink[k + n].x - PANX, colx - PANX); bad("the square is not in the column", w); } }
static void draw(void) { nink = over = out = nbox = 0; memset(px, 0, sizeof px); v_side(); qsort(ink, nink, sizeof *ink, cmp); see(); if (over) bad("one over another", ""); if (out) bad("outside the panel", ""); }
static void upto(const char *t) { while (at_ < nink && !reads(t)) at_++; }
/* a play of len letters, k of them laid */
static void make(Play *p, int len, int laid, int blanks, int score) { memset(p, 0, sizeof *p); if (laid > len) laid = len; if (laid > 7) laid = 7; if (!laid) laid = 1; p->dir = R() & 1; p->len = len; p->n = laid; p->score = score; p->eq = score * 8 - (R() % 200); int a = R() % 15, b = R() % (16 - len); p->sq = p->dir ? b << 4 | a : a << 4 | b; int on[15] = {0}; for (int i = 0; i < laid; ) { int j = R() % len; if (!on[j]) { on[j] = 1; i++; } }
  if (R() % 3 == 0 && len >= 2 * laid - 1) { memset(on, 0, sizeof on); for (int i = 0; i < laid; i++) on[(2 * i + 1) % len] = 1; int c = 0; for (int i = 0; i < len; i++) c += on[i]; p->n = c; } /* a bracket at every letter */
  for (int i = 0; i < len; i++) { int q = p->sq + (p->dir ? 16 * i : i), l = 1 + R() % 26; if (R() % 4 == 0) l = "MWQGOBH"[R() % 7] - 64; if (blanks && R() % 4 == 0) { l |= BLANK; blanks--; } if (on[i]) p->t[i] = l; else if (!let[0][q]) let[0][q] = l; } }
static void any(Play *p, int sc) { int k = R() % 12; if (k == 0) { memset(p, 0, sizeof *p); p->dir = EXCHANGE; p->n = p->len = 1 + R() % 7; for (int i = 0; i < p->n; i++) p->t[i] = R() % 27; return; } if (k == 1) { memset(p, 0, sizeof *p); p->dir = PASS; return; } static const int m[5] = {9, 99, 999, 400, 30}; make(p, 2 + R() % 14, 1 + R() % 7, R() % 3, sc ? sc : 1 + R() % m[R() % 5]); }
static void trim(char *s) { char *o = s; for (; *s; s++) if (*s != ' ') *o++ = *s; *o = 0; }
/* the messages: every letter of them there. The longest are the end of a game and a play being laid */
static void message(const char *m) { static char all[80]; strcpy(all, m); trim(all); where = "message"; tried++; nink = over = out = 0; memset(px, 0, sizeof px);
#ifdef BIG
  bottom = 224; v_msg(m, 1); bottom = PANH; see(); if (over) bad("one over another", m); if (out) bad("outside", m); at_ = 0; if (!reads(all) || at_ != nink) bad("cut", m); else { /* a word that would go into a line of its own is not broken over two */ int k = 0; for (const char *q = m; *q; ) { if (*q == ' ') { q++; continue; } char wd[80]; int n = strcspn(q, " "), y = ink[k].y, br_ = 0; memcpy(wd, q, n); wd[n] = 0; for (int i = 0; i < n; i++) if (abs(ink[k + i].y - y) > 2) br_ = 1; if (br_ && w_fit(wd, 2, PANW - 4) >= n) bad("a word broken", m); k += n; q += n; } }
#else
  gbout = 0; v_msg(m, 1); if (gbout || strlen(m) >= LINEN) { *shown_ = 0; bad("too long", m); }
#endif
}
int main(int c, char **v) { long rounds = c > 1 ? atol(v[1]) : 20000; hidden = 0;
  static const char *const m[] = {"YOU WIN! PRESS ANY BUTTON TO REVIEW", "MAGPIE WINS. PRESS ANY BUTTON TO REVIEW", "A TIE. PRESS ANY BUTTON TO REVIEW", "TOO FEW TILES IN THE BAG", "MARK TILES TO EXCHANGE, THEN START", "MUST COVER THE CENTRE", "ABCDEFGHIJKLMNO IS NOT A WORD", "WWWWWWWWWWWWWWW IS NOT A WORD", "SIMMING TURN 12 TO 3200 ITERS", "ANALYZING. HOLD B TO STOP", "SIMMING. HOLD B TO STOP"}; for (int i = 0; i < 11; i++) message(m[i]);
  for (long q = 0; q < rounds; q++) { memset(let, 0, 512); G.n = 3 + R() % 40; G.turn = R() & 1; G.nbag = 50; G.over = R() & 1; G.timed = R() & 1 ? 25 : 0; G.left[0] = 1500; G.left[1] = -3000; phase = 0; focus = F_NONE; memset(G.rack, 0, sizeof G.rack); G.score[0] = 301; G.score[1] = 1002;
    for (int i = 0; i < G.n; i++) { any(&G.t[i].p, 0); G.t[i].rank = 1 + R() % 9; G.j[i].w = R() % 4 ? R() % 300 : R() % 1001; G.j[i].p = R() % 900; G.j[i].how = R() % 3 ? J_MIX : J_MIX | J_DECIDED; } int whole = R() % (12);  Play *last = &G.t[G.n - 1].p; if (whole > 2) make(last, 2 + q % 14, 1 + R() % 7, R() % 3, (int[]){7, 84, 176, 1782}[R() % 4]);
    { u8 u[27]; while (unseen(u) < 40) G.rack[0][0] -= 41; }      /* no rack in the panel */
    { char w[80]; name(w, last, 0, 1); s_start(); if (last->dir <= DOWN) { extern u8 *lexmem; s_play(last, 60); s_ch(' '); s_num(last->score, 0); sprintf(w + strlen(w), " %d", last->score); if (strcmp(w, line)) { strcpy(shown_, line); where = "s_play"; bad("cut", w); } message(w); } }
    for (int s = 0; s < 4; s++) { char f[60]; where = (const char *[]){"history", "review", "simulation", "mistakes"}[s]; if (s == 0) { side = P_HIST; draw(); at_ = 0; upto("INBAG"); int a = G.n; char w[80];      /* read from the newest back: whatever is there must end with it */
          int k0 = at_, okn = 0, first = G.n; for (int from = G.n > 16 ? G.n - 16 : 0; from < G.n; from++) { at_ = k0; int all = 1; for (int i = from; all && i < G.n; i++) { const Play *p = &G.t[i].p; int hid = ((G.turn ^ (G.n - i)) & 1) != you && !G.over ? 2 : 0; char x[80], y[80]; name(x, p, (WIDE ? 0 : 1) | hid, 1); name(y, p, (WIDE ? 0 : 1) | hid, 0); sprintf(w, "%d", p->score); strcat(x, w); strcat(y, w); all = either(x, y); } if (all && at_ == nink) { okn = 1; first = from; at_ = k0; colx = PANX + PAD; for (int i = from; i < G.n; i++) { const Play *p = &G.t[i].p; int hid = ((G.turn ^ (G.n - i)) & 1) != you && !G.over ? 2 : 0; char x[80], y[80]; name(x, p, (WIDE ? 0 : 1) | hid, 1); name(y, p, (WIDE ? 0 : 1) | hid, 0); sprintf(w, "%d", p->score); strcat(x, w); strcat(y, w); if (!reads(x)) reads(y); column(began, 0); } break; } }
          tried++; (void)a; if (!okn) { char x[80]; name(x, last, WIDE ? 0 : 1, 1); sprintf(x + strlen(x), " %d", last->score); bad("a play cut, or not the newest ones; the last", x); } else { /* and no more room: one more would not have fitted */ int bottom = nink ? ink[nink - 1].y + FONTH : 0; if (first && PANH - bottom > 3 * ROWH + 3) bad("plays left out though there is room", ""); if (lastrow != ink[at_ - 1].y) bad("?", ""); } }
      else if (s < 3) { side = P_MOVES; phase = 2; at = R() % G.n; B.n = 1 + R() % 5; for (int i = 0; i < B.n; i++) make(&B.p[i], i ? 2 + R() % 14 : 2 + q % 14, 1 + R() % 7, R() % 3, 1 + R() % 220); best = R() % (B.n + 1); memset(&sim, 0, sizeof sim); if (s == 2) { sim.turn = at; sim.arms = B.n + 1; sim.n = 9000; sim.judged = B.n; for (int i = 0; i <= B.n; i++) { arm[i] = i < B.n ? B.p[i] : G.t[at].p; sim.cnt[i] = 20; sim.win[i] = R() % 9 ? 20 * (R() % 250) : 5000; sim.eq[i] = 20 * ((int)(R() % 3400) - 1700); } }
          draw(); tried++; at_ = 0; int sel = 0; static int listx = -1; for (int i = 0; i <= B.n; i++) { const Play *p = i ? &B.p[i - 1] : &G.t[at].p; char pre[8] = ""; if (WIDE && i) sprintf(pre, "%d", i); char x[80], y[80]; strcpy(x, pre); strcpy(y, pre); name(x + strlen(x), p, 0, 1); name(y + strlen(y), p, 0, 0); int save = at_, ok = 0, n; while (at_ < nink && !(ok = either(x, y))) at_++; if (!ok) { at_ = save; if (i == best || !i) bad("the chosen line is not there, or cut", x); continue; }
            colx = i ? listx : PANX + PAD; column(began, strlen(pre)); if (i) listx = colx;
            /* the box behind the chosen one reaches over all its rows */ if (i == best) { sel = 1; int y1 = lastrow, y0 = 999; for (int j = save; j < at_; j++) ; y0 = ink[at_ - 1].y; if (!nbox) bad("no box", x); else { Box b = box[nbox - 1]; int need = (WIDE && s == 2) ? y1 + FONTH - 1 : y1 + ROWH + FONTH - 1; if (b.y + b.h < need || b.y > y0) bad("the box is too small", x); } } (void)n; } if (!sel) bad("no chosen line", ""); }
      else if (WIDE) { side = P_SUM; phase = 2; sum.nworst = R() % 6; if (sum.nworst > G.n) sum.nworst = G.n; for (int i = 0; i < sum.nworst; i++) sum.worst[i] = (G.n - 1 - i * 2 + 2 * G.n) % G.n; msel = R() % (sum.nworst + 1); if (sum.nworst && R() & 1) msel = 1; draw(); tried++; if (!msel) continue; int t = sum.worst[msel - 1]; char x[90], y[90], w[40]; sprintf(x, "%d", t + 1); strcpy(y, x); name(x + strlen(x), &G.t[t].p, 0, 1); name(y + strlen(y), &G.t[t].p, 0, 0); s_start(); s_loss(t); strcpy(w, line); trim(w); strcat(x, w); strcat(y, w); at_ = 0; int ok = 0; while (at_ < nink && !(ok = either(x, y))) at_++; if (!ok) bad("the chosen mistake is not there, or cut", x); else { static int listx = -1; char d[9]; sprintf(d, "%d", t + 1); colx = listx; column(began, strlen(d)); listx = colx; } } } }
  printf("%s, panel %d wide: %ld lists and messages, %ld names without their brackets, %ld wrong\n", v[0] + (strrchr(v[0], '/') ? strrchr(v[0], '/') - v[0] + 1 : 0), PANW, tried, bare, wrong); return wrong != 0; }
