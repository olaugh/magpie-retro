/* Files: the words, the leaves, the rated players' table, the game and the settings. And the room for the review, which the game asks for (common/app.h) */
#include "desk.h"
#include "magpie68.h"
u8 lex, havegame, gamelex, exact, words_ok, lexbad, savedn = 255; const char *const lexname[NLEX] = {"NWL23", "CSW24"}; static Tables68 tab; static u8 rated = 255;
void v_load(u32 n); static u32 base_;
static const char *fname(u8 l, const char *ext) { static char b[12]; u8 i, j; for (i = 0; i < 5; i++) b[i] = lexname[l][i]; b[5] = '.'; for (j = 0; j < 3; j++) b[6 + j] = ext[j]; b[9] = 0; return b; }
static void stepped(u32 n) { v_load(base_ + n); }
u8 lex_there(u8 l) { return m_size(fname(l, "D68")) > 0; }
u8 rated_ready(void) { return rated == lex; }
static void drop(const void **p) { m_release((void *)*p); *p = 0; }
/* 1 done, 0 its file is not on this disk, 2 no room: found out before another disk is asked for, from the size the file has (NLEX of them) */
static const u32 ratedsize[NLEX] = {131072, 262144};
u8 rated_load(void) { s32 n = ratedsize[lex]; void *p; if (rated_ready()) return 1; p = m_alloc(n, 0); if (!p) return 2; if (m_size(fname(lex, "WK\0")) != n) { m_release(p); return 0; } if (m_loadp(fname(lex, "WK\0"), p, n, 0) != n) { m_release(p); return 0; } drop(&tab.know); tab.know = p; rated = lex; m68_open(&tab); return 1; }
void lex_numbers(u8 l);
/* the words come in through the engine (m68_load), which wants them in pieces and puts them where they stay */
static s32 wh; static u32 wgot; static s32 wread(void *to, u32 n) { u32 k = 0; s32 r; while (k < n) { r = m_readp(wh, (u8 *)to + k, n - k > 16384 ? 16384 : n - k); if (r <= 0) break; k += r; wgot += r; stepped(wgot); } return k; }
u8 lex_load(u8 l) { s32 w = m_size(fname(l, "D68")), v = m_size(fname(l, "LVS")), k = m_size(fname(l, "WK\0")); u32 n = 0; Plan68 p; u8 ok; lexbad = LEX_BAD; if (w <= 0) return 0;
  /* what can be seen of a file that is not whole is seen before the words there are now are given up */
  wh = m_openp(fname(l, "D68")); if (wh < 0) return 0; if (m_readp(wh, &n, 4) != 4 || n > 0x100000 || (u32)w != M68_SMALL(n) || (v != 402750 && m_size(fname(l, "LV4")) != 62948)) { m_closep(wh); return 0; }
  words_ok = 0; m_release(tab.mem[0]); tab.mem[0] = 0; drop(&tab.leaves); drop(&tab.know); m_release(tab.room); tab.room = 0; rated = 255; lexbad = LEX_ROOM;
  m68_plan(&p, n, m_free(), 0, v == 402750, k > 0 ? k : 0, 8192, 0); if (!p.form) { m_closep(wh); return 0; }
  tab.memsize[0] = p.mem[0]; tab.mem[0] = m_alloc(tab.memsize[0], 0); tab.leavesize = p.leaves; tab.leaves = m_alloc(p.leaves, 0); tab.roomsize = p.room; tab.room = m_alloc(p.room, 0); exact = p.leaves == 402750;
  toload = (u16)((w + p.leaves) >> 10); base_ = 0; wgot = 4; ok = tab.mem[0] && tab.leaves && tab.room; if (ok) { lexbad = LEX_BAD; ok = m68_load(&tab, n, wread); } m_closep(wh); if (!ok) return 0;
  base_ = w; if (m_loadp(fname(l, exact ? "LVS" : "LV4"), (void *)tab.leaves, p.leaves, stepped) != (s32)p.leaves || !m68_open(&tab)) return 0; lex = l; words_ok = 1; lex_numbers(l); t_str(lexname[l]); t_str(exact ? " read, whole leaves, free " : " read, free "); t_num(m_free()); t_str(" form "); t_num(p.form); t_str(" room "); t_num(p.room); t_nl(); return 1; }
/* ---- the review's room ---- */
/* the file as it is saved, which holds the review itself: nothing to copy but the game, and no memory to ask for */
typedef struct { char magic[8]; u16 size; u8 lex, light, nolabels, nopoints, vowels, plies, smallblanks, level, first, clk, mode, over, some, more; } Head;
/* more, a byte that was 0 before there were these settings: 1 plays styled, 2 MAGPIE against itself, 4 and 8 its pace, 16 to 64 MAGPIE 2's level; how long to simulate is in plies, over its low four bits.
   some: 1 there is a game, 2 the title is set to the other lexicon than the game's, which is lex (or without a game the title's).
   The other side's simulations came last, so a file of before is a shorter one; size in the head is what it was then, and says that it is ours */
static struct { Head h; Game g; Best b[MAXTURNS]; Kept k[MAXTURNS / 2], k2[MAXTURNS / 2]; } sv;
#define OLDSIZE ((u16)(sizeof sv - sizeof sv.k2))
#define bests sv.b
Best *best_of(u8 t) { return bests + (t < MAXTURNS ? t : 0); }
void best_keep(u8 t) { (void)t; }
void v_keep(void) { }          /* the consoles' battery save; here a game is saved when it is asked for, at its end and on leaving */
void v_kept(Kept *k, u8 i, u8 save) { Kept *t = (you ? sv.k2 : sv.k) + i; if (save) *t = *k; else *k = *t; }       /* i: half of the turn's number; whose it is review.c does not say, but it asks only for the turns of you */
u16 kept_n(u8 i) { const Kept *t = (mover(i) ? sv.k2 : sv.k) + (i >> 1); return t->plies == plies ? t->n : 0; }
/* ---- MAGPIE.SAV: a head, the game; and the review of a game that is over ---- */
static const char SAV[] = "MAGPIE.SAV";
#define MAGIC "MAGPIE01"
static void settings(Head *h) { u8 i; for (i = 0; i < 8; i++) h->magic[i] = MAGIC[i]; h->size = OLDSIZE; h->light = light; h->nolabels = nolabels; h->nopoints = nopoints; h->vowels = vowels; h->plies = plies | simeach << 4; h->more = d_styled | watch << 1 | pace << 2 | level2 << 4; h->smallblanks = smallblanks; h->level = level; h->first = first; h->clk = clk; h->mode = screenmode; }
u8 save_write(void) { u32 n; Head *h = &sv.h; settings(h); h->lex = gamelex; h->over = G.over; h->some = havegame | (gamelex != lex) << 1; sv.g = G; n = sizeof(Head) + sizeof(Game); if (G.over) n = sizeof sv;
  if (m_save(SAV, &sv, n) != (s32)n) return 0; savedn = G.n; return 1; }
static u8 valid(s32 n) { u8 i; const Head *h = &sv.h; if (n < (s32)(sizeof(Head) + sizeof(Game)) || h->size != OLDSIZE) return 0; for (i = 0; i < 8; i++) if (h->magic[i] != MAGIC[i]) return 0; if (h->lex >= NLEX || (h->plies & 15) < 1 || (h->plies & 15) > 4 || h->plies >> 4 > 4 || h->more >> 4 > 4 || h->level > 4 || h->first > 2 || h->clk > 3 || h->some > 3 || sv.g.n > MAXTURNS || (h->over && n != (s32)OLDSIZE && n != (s32)sizeof sv)) return 0; return 1; }
/* On leaving without a game of this lexicon: the settings alone, if they are not what they were at the start (first: they are now). A game that is on this disk stays there. sv is lost: only for leaving */
u8 set_write(u8 first) { static Head had; static u8 hadlex; Head h; s32 n; u16 i; u8 *p; for (i = 0; i < sizeof h; i++) ((u8 *)&h)[i] = 0; settings(&h); if (first) { had = h; hadlex = lex; return 1; } if (hadlex == lex) { for (i = 0; i < sizeof h && ((u8 *)&h)[i] == ((u8 *)&had)[i]; i++) ; if (i == sizeof h) return 1; }
  n = m_load(SAV, &sv, sizeof sv); if (!valid(n)) { n = sizeof(Head) + sizeof(Game); for (p = (u8 *)&sv, i = 0; i < (u16)n; i++) p[i] = 0; } settings(&sv.h); if (sv.h.some & 1) sv.h.some = 1 | (sv.h.lex != lex) << 1; else { sv.h.some = 0; sv.h.lex = lex; } return m_save(SAV, &sv, n) == n; }
/* at the start: the settings, and a game to go on with */
u8 save_read(void) { const Head *h = &sv.h; if (!valid(m_load(SAV, &sv, sizeof sv))) return 0;
  gamelex = h->lex; lex = h->some & 2 ? 1 - h->lex : h->lex; light = h->light; nolabels = h->nolabels; nopoints = h->nopoints; vowels = h->vowels; plies = h->plies & 15; simeach = h->plies >> 4; d_styled = h->more & 1; watch = h->more >> 1 & 1; pace = h->more >> 2 & 3; level2 = h->more >> 4; smallblanks = h->smallblanks; level = h->level; first = h->first; clk = h->clk; screenmode = h->mode; havegame = h->some & 1; return 1; }
/* the game itself, once the title is up: the title draws on its own board, not on G's */
u8 save_game(void) { if (!havegame) return 0; G = sv.g; savedn = G.n; return 1; }
