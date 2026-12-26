/* Putting text together, as the consoles' app.c does it; and reading the board and the bag */
#include "app.h"
char line[40]; u8 ln, hidden, whole[240];
void s_start(void) { ln = 0; line[0] = 0; }
void s_ch(char c) { if (ln < 39) line[ln++] = c; line[ln] = 0; }
void s_str(const char *s) { while (*s) s_ch(*s++); }
void s_to(u8 col) { while (ln < col) s_ch(' '); }
void s_count(u16 a) { if (a > 9) s_count(a / 10); s_ch('0' + (u8)(a % 10)); }         /* what may pass 32767 */
void s_num(s16 v, u8 w) { char b[7]; u8 n = 0, neg = v < 0; u16 a = neg ? (u16)-v : (u16)v; do { b[n++] = '0' + (u8)(a % 10); a /= 10; } while (a); if (neg) b[n++] = '-'; while (w > n) { s_ch(' '); w--; } while (n) s_ch(b[--n]); }
void s_eq(s16 e, u8 w) { static const char t[8] = {'0','1','3','4','5','6','8','9'}; s16 a = e < 0 ? -e : e; u8 n = (e < 0) + (a >= 8000 ? 6 : a >= 800 ? 5 : a >= 80 ? 4 : 3); while (w > n) { s_ch(' '); w--; } if (e < 0) s_ch('-'); s_num(a >> 3, 0); s_ch('.'); s_ch(t[a & 7]); }
/* a play as MAGPIE writes it: 8D TR(AY)NEs. Rows 10 to 15 are one character, [ to `; a tab stands between the coordinate and the word, for the lists' columns (panel.c) */
void s_play(const Play *p) { u8 i, q, t, r = p->sq >> 4, c = p->sq & 15, in = 0; const u8 *b = side == P_MOVES ? view : whole; if (p->dir == PASS) { s_str("PASS"); return; }
  if (p->dir == EXCHANGE) { s_str("ex\t"); if (hidden) { s_num(p->n, 0); return; } for (i = 0; i < p->n; i++) s_ch(p->t[i] ? '@' + p->t[i] : '?'); return; }
  if (p->dir == DOWN) s_ch('A' + c); s_ch(r >= 9 ? '[' + (r - 9) : '1' + r); if (p->dir == ACROSS) s_ch('A' + c); s_ch('\t');
  q = p->sq; for (i = 0; i < p->len; i++) { t = p->t[i]; if (!t) { if (!in) { s_ch('('); in = 1; } t = b[q]; } else if (in) { s_ch(')'); in = 0; } s_ch((t & BLANK ? '`' : '@') + (t & 31)); q += p->dir ? 16 : 1; } if (in) s_ch(')'); }
u8 unseen(u8 *c) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 i, n = 0, t; for (i = 0; i < 27; i++) c[i] = dist[i] - G.rack[you][i]; for (i = 0; i < 240; i++) if ((t = whole[i]) != 0) c[t & BLANK ? 0 : t]--; for (i = 0; i < 27; i++) n += c[i]; return n; }
const char *who_is(u8 p) { static const char *const n[2] = {"MAGPIE 1", "MAGPIE 2"}; return watching ? n[p] : p == you ? "YOU" : "MAGPIE"; }
u8 whose(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
