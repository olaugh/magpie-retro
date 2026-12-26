#define GY u16
#define GROWS const u8
#include "grid.h"
#include "draw.h"
#include "big.h"
#define FILL 1
#define TAKEN 9                 /* the second line of a play in two */
typedef struct { u8 ground, strip, rule, part, bar, all, play, rw, pc, pf, pe, car; char t[GCOLS]; u8 c[GCOLS]; } Row;
static Row now[GROWS_], old[GROWS_]; static u8 stale, low_; static u16 yy[GROWS_]; u8 gr, gc; u16 grid_cut; char grid_what[32]; static void cut(const char *s) { u8 i; for (i = 0; i < 31 && s[i]; i++) grid_what[i] = s[i]; grid_what[i] = 0; grid_cut++; }
static struct { u8 r, c0, c1; u16 code; } hot[48]; static u8 nhot;
/* lines from the top, and the last six from the bottom: what is over lies between, but for a little at the edges, so that the scores have two rows free over them */
void grid_layout(void) { u8 i, dy = (lay->rowh - lay->text->h + 1) / 2, t = dy < 2 ? 2 - dy : 0, b = !dy; gr = (u8)((lay->h - t - b) / lay->rowh); gc = lay->cols; if (gc > GCOLS) gc = GCOLS; for (i = 0; i < gr; i++) yy[i] = i < gr - 6 ? t + (u16)i * lay->rowh : lay->h - b - (u16)(gr - i) * lay->rowh; low_ = gr - 6; g_clear(0, gr, 0); grid_reset(); }
void grid_reset(void) { stale = 1; }
void g_clear(u8 r0, u8 r1, u8 ground) { u8 i, k, n; for (i = r0; i < r1; i++) { Row *r = now + i; r->ground = ground; r->strip = r->rule = r->part = r->bar = r->all = r->play = r->rw = r->pc = r->pf = r->pe = r->car = 0; for (k = 0; k < GCOLS; k++) { r->t[k] = ' '; r->c[k] = 0; } } for (i = n = 0; i < nhot; i++) if (hot[i].r < r0 || hot[i].r >= r1) hot[n++] = hot[i]; nhot = n; }
u8 g_put(u8 r, u8 c, const char *s, u8 color) { Row *q = now + r; const char *all = s; if (r >= gr) { cut(s); return c; } for (; *s; s++, c++) { if (c >= gc) { if (*s != ' ') cut(all); continue; } q->t[c] = *s; q->c[c] = *s == ' ' ? 0 : color; if (IS_PAIR(*s)) { if (++c >= gc) { cut(all); break; } q->t[c] = FILL; q->c[c] = color; } } return c; }
void g_right(u8 r, const char *s, u8 color) { u8 n = 0, i; for (i = 0; s[i]; i++) n += 1 + IS_PAIR(s[i]); if (n > gc) { cut(s); return; } g_put(r, gc - n, s, color); }
void g_line(u8 r, u8 ground, u8 strip) { now[r].ground = ground; now[r].strip = strip; }
void g_rule(u8 r) { now[r].rule = 1; }
void g_part(u8 r, u8 part) { now[r].part = part; }
void g_caret(u8 r, u8 c) { if (c < gc) now[r].car = c + 1; }
void g_eqcolor(u8 r, u8 c) { now[r].pe = c; }
/* the line under row r at y, h rows high, free of them without letters; the part that is done is thicker where there is room */
static void rule(u16 y, u8 h, u8 free, u8 part, const Ink *g) { u16 w = lay->panw - 4, p = (u16)((u32)w * part / 255); if (free > 1) pix_fill(lay->panx + 2, y + h - 2, w, 1, g); pix_fill(lay->panx + 2, y + h - 1, w, 1, &inks[16 + T_LINE]); if (p) pix_fill(lay->panx + 2, y + h - (free > 1 ? 2 : 1), p, free > 1 ? 2 : 1, &inks[16 + T_P1]); }
void g_bar(u8 r, u8 part, u8 all) { now[r].bar = part; now[r].all = all; }
void g_hot(u8 r, u8 c0, u8 c1, u16 code) { if (nhot < 48) { hot[nhot].r = r; hot[nhot].c0 = c0; hot[nhot].c1 = c1; hot[nhot++].code = code; } }
u16 grid_hit(s16 x, s16 y) { u8 i, r, c; s16 v = x - (s16)lay->panx - lay->pad; if (x < (s16)lay->panx) return 0; if (v < 0) v = 0; c = (u8)(v / lay->adv); for (r = gr; r--; ) if (y >= (s16)yy[r]) break; if (r >= gr || y >= (s16)(yy[r] + lay->rowh)) return 0; for (i = 0; i < nhot; i++) if (hot[i].r == r && c >= hot[i].c0 && c <= hot[i].c1) return hot[i].code; return 0; }
static u8 groundc(u8 g) { return g == B_SEL ? T_SEL : g == B_BG ? T_BG : T_PANEL; }
/* with 2 or 4 colors text on a selected line has colors of its own */
static const Ink *ink(u8 ground, u8 c) { return &inks[(ground == B_SEL && vid.bpp < 4 ? 32 : 16) + c]; }
/* a number from 10 to 15 is one character two columns wide: its place, and a FILL after it */
static u8 same(const char *a, const char *b, u8 n) { while (n--) if (*a++ != *b++) return 0; return 1; }
/* a play and its figures (draw.h, g_play) in line r and, if lines is 2, the next: rank, play and fig lie one after the other where else the letters and their colors are */
u8 g_prow(u8 r, const char *rank, u8 rw, const char *play, const char *fig, u8 color, u8 cf, u8 lines) { Row *q = now + r; char *t = q->t; const char *s[3]; u8 i, n = 0; if (r + lines > gr) { cut(play); return lines; } s[0] = rank; s[1] = play; s[2] = fig;
  for (i = 0; i < 3; i++) { const char *z = s[i]; do if (n >= 2 * GCOLS) { t[n - 1] = 0; cut(play); return lines; } while ((t[n++] = *z++) != 0); } while (n < 2 * GCOLS) t[n++] = 0; q->play = lines; q->rw = rw; q->pc = color; q->pf = q->pe = cf; if (lines == 2) q[1].play = TAKEN; return lines; }
void grid_show(void) { u8 i, k, drawn = 0; const Font *f = lay->text; u8 a = lay->adv, h = lay->rowh, dy = (h - f->h + 1) / 2, free = h - f->h - dy; u16 x0 = lay->panx + lay->pad;
  if (stale) { u16 y0 = yy[low_ - 1] + h; if (yy[low_] > y0) pix_fill(lay->panx, y0, lay->panw, yy[low_] - y0, &inks[16 + T_PANEL]); y0 = yy[gr - 1] + h; if (lay->h > y0) pix_fill(lay->panx, y0, lay->panw, lay->h - y0, &inks[16 + T_BG]); }
  for (i = 0; i < gr; i++) { Row *n = now + i, *o = old + i; u16 y = yy[i], x = x0; u8 all = stale || n->ground != o->ground || n->all != o->all || n->rule != o->rule || n->play != o->play, some; const Ink *g = &inks[16 + groundc(n->ground)];
    if (n->play && n->play != TAKEN) { u16 hh = n->play == 2 ? yy[i + 1] + h - y : h; const char *p = n->t, *q; if (n->play == 2 && (n[1].rule != o[1].rule || o[1].play != TAKEN)) all = 1; if (n->strip != o->strip || n->rw != o->rw || n->pc != o->pc || n->pf != o->pf || n->pe != o->pe || !same(n->t, o->t, 2 * GCOLS)) all = 1;
      if (all) { g_fill(lay->panx, y, lay->panw, hh, groundc(n->ground)); /* not pix_fill: g_play asks text.c for its colors, which knows a selected line by this */ if (n->strip) pix_fill(lay->panx, y, a / 5 + 1, hh, &inks[16 + n->strip]); q = p; while (*q++) ; { const char *e = q; while (*e++) ; if (n->pe == n->pf) g_play(y + dy, p, n->rw, q, e, n->pc, n->pf, 0, n->play); else { char b[12]; u8 j = 0; while (e[j] && e[j] != '\t' && j < 10) { b[j] = e[j]; j++; } b[j] = '\t'; b[j + 1] = 0; g_play(y + dy, p, n->rw, q, b, n->pc, n->pf, 0, n->play); if (e[j]) g_play(y + dy, "", 0, "", e + j, n->pc, n->pe, 0, 1); } if (cuts) { cuts = 0; cut(q); } } if (n->rule) rule(y, h, free, n->part, g); } drawn = all; *o = *n; continue; }
    if (n->play) { if (n->rule && drawn) rule(y, h, free, n->part, g); *o = *n; continue; }
    some = all;
    if (all) pix_fill(lay->panx, y, lay->panw, h, g);
    if (all || n->strip != o->strip) { pix_fill(lay->panx, y, a / 5 + 1, h, n->strip ? &inks[16 + n->strip] : g); o->strip = n->strip; }
    if (n->all) { if (all || n->bar != o->bar) { u16 w = lay->cols * a, p = (u16)((u32)w * n->bar / n->all); pix_fill(x0, y + h / 4, w, h / 2, &inks[16 + T_LINE]); if (p) pix_fill(x0, y + h / 4, p, h / 2, &inks[16 + T_P1]); } }
    else for (k = 0; k < gc; k++, x += a) { char t = n->t[k]; u8 car = n->car != o->car && (k + 1 == n->car || k + 1 == o->car); if (t == FILL || (!all && !car && t == o->t[k] && n->c[k] == o->c[k])) continue; if (IS_PAIR(t)) { const Font *p = lay->pair; if (!all) { pix_fill(x, y, 2 * a, h, g); some = 1; } pix_glyph(x, y + dy, p->bits + (u16)(u8)(t - '[') * p->size, p->stride, p->w, p->h, ink(n->ground, n->c[k]), g); continue; }
      if (!all && (car || o->t[k] != ' ')) { pix_fill(x, y, a, h, g); some = 1; } if (k + 1 == n->car) { u8 z = h > 12 ? 2 : 1; pix_fill(x, y + h - z, a - 1, z, ink(n->ground, T_TEXT)); } if (t != ' ') { u8 q = (u8)(t - f->first); if (q < f->n) pix_glyph(x, y + dy, f->bits + (u16)q * f->size, f->stride, f->w, f->h, ink(n->ground, n->c[k]), g); } }
    if (n->rule && (some || n->part != o->part)) rule(y, h, free, n->part, g);
    *o = *n; }
  stale = 0; }
