/* Putting text together */
#include "app.h"
char line[LINEN]; u8 ln; char word[34]; char coor[5]; static u8 wn;
void s_start(void) { ln = 0; line[0] = 0; }
void s_ch(char c) { if (ln < LINEN - 1) line[ln++] = c; else cuts++; line[ln] = 0; }
void s_str(const char *s) { while (*s) s_ch(*s++); }
void s_num(s16 v) { static char d[6]; u8 k = 0; u16 a, q; if (v < 0) { s_ch('-'); v = -v; } a = v; do { q = a / 10; d[k++] = '0' + (u8)(a - q * 10); a = q; } while (a); while (k) s_ch(d[--k]); }
/* tenths; from 100 on none are shown */
void s_tenth(s16 v, u8 sign) { s16 q; if (v < 0) { s_ch('-'); v = -v; } else if (sign) s_ch('+'); q = v / 10; s_num(q); if (v < 1000) { s_ch('.'); s_ch('0' + (u8)(v - q * 10)); } }
static void w_ch(char c) { word[wn++] = c; word[wn] = 0; }
void s_word(const Play *p, u8 hide) { u8 i, q, t, in = 0; const char *s; wn = 0; word[0] = 0;
  if (p->dir == PASS) { for (s = "PASS"; *s; s++) w_ch(*s); return; }
  if (p->dir == EXCHANGE) { if (hide) { w_ch('0' + p->n); return; } for (i = 0; i < p->n; i++) w_ch(p->t[i] ? '@' + p->t[i] : '?'); return; }
  q = p->sq; for (i = 0; i < p->len; i++) { t = p->t[i]; if (!t) { if (!in) { w_ch('('); in = 1; } t = let[0][q]; } else if (in) { w_ch(')'); in = 0; } w_ch((t & BLANK ? '`' : '@') + (t & 31)); q += p->dir ? 16 : 1; } if (in) w_ch(')'); }
void s_coord(const Play *p) { u8 k = 0, r = (p->sq >> 4) + 1, c = 'A' + (p->sq & 15); if (p->dir > DOWN) { if (p->dir == EXCHANGE) { for (; k < 4; k++) coor[k] = "exch"[k]; } coor[k] = 0; return; } if (p->dir == DOWN) coor[k++] = c; if (r > 9) { coor[k++] = '1'; r -= 10; } coor[k++] = '0' + r; if (p->dir == ACROSS) coor[k++] = c; coor[k] = 0; }
/* what the person has not seen, by letter: the bag and the other rack */
u8 unseen(u8 *c) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 i, n = 0, t; for (i = 0; i < 27; i++) c[i] = dist[i] - G.rack[G.watched ? G.turn : you][i]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) c[t & BLANK ? 0 : t]--; for (i = 0; i < 27; i++) n += c[i]; return n; }
