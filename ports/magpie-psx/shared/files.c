/* The settings and the game in files beside the program, and the command line. Plain open and read: small, and the same in both compilers. */
#ifndef N64UI
#include <fcntl.h>
#include <stdio.h>
#endif
#include <string.h>
#if defined(__WATCOMC__)
#include <dos.h>
#elif !defined N64UI
#include <unistd.h>
#include <sys/stat.h>
#define MODE 0644
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif
#include "app.h"
#ifdef __WATCOMC__
/* DOS called straight: the library's open and its kin take 4 KB */
extern u8 __far crithit;        /* pc5150/src/crit86.asm: the disk failed. Before DOS 3 the call then says that all is well */
static int dosfn(u8 f, u16 b, u16 c, const void *d) { union REGS r; r.h.ah = f; r.h.al = 0; r.x.bx = b; r.x.cx = c; r.x.dx = (u16)(unsigned)d; crithit = 0; intdos(&r, &r); if (crithit) { crithit = 0; return -1; } return r.x.cflag ? -1 : (int)r.x.ax; }
#define open(n, how, mode) dosfn((how) & O_WRONLY ? 0x3C : 0x3D, 0, 0, n)
#define read(h, p, n) dosfn(0x3F, h, n, p)
#define write(h, p, n) dosfn(0x40, h, n, p)
#define close(h) (dosfn(0x3E, h, 0, 0) < 0)
#define unlink(n) dosfn(0x41, 0, 0, n)
#define rename(a, b) (renamed(a, b) < 0)
static int renamed(const char *a, const char *b) { union REGS r; struct SREGS g; segread(&g); g.es = g.ds; r.h.ah = 0x56; r.x.dx = (u16)(unsigned)a; r.x.di = (u16)(unsigned)b; crithit = 0; intdosx(&r, &r, &g); if (crithit) { crithit = 0; return -1; } return r.x.cflag ? -1 : 0; }
#endif
Opt opt; char dir[72]; u8 arg_mode = 255, arg_banked, arg_nomap, arg_nomouse, arg_help; u8 slow_disk;       /* a floppy: nothing is written unasked while a game goes on */ static u8 a_light = 255, a_lex = 255, a_sharp = 255;
void files_dir(const char *a) { u8 i, n = 0; for (i = 0; a[i] && i < 60; i++) { dir[i] = a[i]; if (a[i] == '\\' || a[i] == '/' || a[i] == ':') n = i + 1; } dir[n] = 0; }
static const char *path(const char *f) { static char p[90]; strcpy(p, dir); strcat(p, f); return p; }
#ifndef N64UI
/* a file: 8 letters with a version, the size of what follows, the thing, and a sum over it. Written under another name first. DOS cannot put it in the old one's place in one step, so if the power
   goes between the two there is only MAGPIE.TMP, whole: get() then gives it its name */
typedef struct { char id[8]; u16 size, sum; } Head;
static u16 sumof(const u8 *p, u16 n) { u16 s = 1; while (n--) s = (u16)(s * 31 + *p++); return s; }
static u8 named(const char *f) { char from[90]; unlink(path(f)); strcpy(from, path("MAGPIE.TMP")); return rename(from, path(f)) == 0; }
static u8 put(const char *f, const char *id, const void *p, u16 n) { Head h; int d; u8 ok; memcpy(h.id, id, 8); h.size = n; h.sum = sumof((const u8 *)p, n); d = open(path("MAGPIE.TMP"), O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, MODE); if (d < 0) return 0;
  ok = write(d, (const void *)&h, sizeof h) == (int)sizeof h && write(d, p, n) == (int)n; if (close(d)) ok = 0; return ok && named(f); }
static u8 get(const char *f, const char *id, void *p, u16 n) { Head h; int d = open(path(f), O_RDONLY | O_BINARY, 0); u8 ok, tmp = d < 0; if (tmp && (d = open(path("MAGPIE.TMP"), O_RDONLY | O_BINARY, 0)) < 0) return 0; ok = read(d, (void *)&h, sizeof h) == (int)sizeof h && !memcmp(h.id, id, 8) && h.size == n && read(d, p, n) == (int)n && h.sum == sumof((u8 *)p, n); close(d); if (ok && tmp) named(f); return ok; }
#else
/* The memory card instead of files: one file of three blocks there (psx/card.c), of which 21 KB are used here. Each thing has two places, and the older one is written, so that if the power goes meanwhile the other still holds. A place: 8 letters with a
   version, the size, a number that counts up, a sum over what follows and the number, then the thing. What was written is read back */
#include "../psx/hw.h"
#include "../psx/card.h"
typedef struct { char id[8]; u16 size, count; u32 sum; } Head; static const struct { char id[9]; u16 at, room; } places[3] = {{"MAGOPT1", 0, 128}, {"MAGSAV1", 0x200, 3072}, {"MAGSIM1", 0x1A00, 7168}};
static u8 sbuf[7168] __attribute__((aligned(4)));
static u32 sumof(const u8 *p, u16 n, u16 c) { u32 s = 0x4D47 + c; while (n--) s = s * 31 + *p++; return s; }
/* place i of f into sbuf: does it hold? */
static u8 good(u8 f, u8 i, u16 n) { Head *h = (Head *)sbuf; if (!store_read(sbuf, places[f].at + i * places[f].room, sizeof(Head) + n)) return 0; return !memcmp(h->id, places[f].id, 8) && h->size == n && h->sum == sumof(sbuf + sizeof(Head), n, h->count); }
/* the newer one that holds is in sbuf after this: its number, 0 or 1, and what it counts; 2 if neither does */
static u8 newest(u8 f, u16 n, u16 *count) { Head *h = (Head *)sbuf; u8 a = good(f, 0, n), b; u16 c = h->count; b = good(f, 1, n); if (!a && !b) return 2; if (b && (!a || (s16)(h->count - c) > 0)) { *count = h->count; return 1; } good(f, 0, n); *count = c; return 0; }
/* a card is slow, some 12 thousandths of a second for 128 bytes: which place is the newer one is found out once for each card. Every piece is read back after it is written (card.c) */
static struct { u16 card, count; u8 k; } know[3];
static u8 put(u8 f, const void *p, u16 n) { u16 c = 0; Head h; u8 k, ok; if (n + sizeof h > places[f].room || !store_open(1)) return 0; if (know[f].card == store_card) { c = know[f].count; k = know[f].k; } else k = newest(f, n, &c);
  k = k == 0; memcpy(h.id, places[f].id, 8); h.size = n; h.count = c + 1; h.sum = sumof(p, n, h.count); memcpy(sbuf, &h, sizeof h); memcpy(sbuf + sizeof h, p, n); ok = store_write(sbuf, places[f].at + k * places[f].room, sizeof h + n); if (!ok) { know[f].card = 0; return 0; } know[f].card = store_card; know[f].count = c + 1; know[f].k = k; return 1; }
static u8 get(u8 f, void *p, u16 n) { u16 c = 0; if (n + sizeof(Head) > places[f].room || !store_open(0) || newest(f, n, &c) == 2) return 0; memcpy(p, sbuf + sizeof(Head), n); return 1; }
#endif
#ifdef N64UI
#define GET_(i, f, id, p, n) get(i, p, n)
#define PUT_(i, f, id, p, n) put(i, p, n)
#else
#define GET_(i, f, id, p, n) get(f, id, p, n)
#define PUT_(i, f, id, p, n) put(f, id, p, n)
#endif
u8 opt_load(void) { static Opt o; u8 ok = GET_(0, "MAGPIE.CFG", "MAGOPT1", &o, sizeof o); if (ok) opt = o; else { memset(&opt, 0, sizeof opt); opt.plies = 2; opt.mode = 255;
#ifdef N64UI
    opt.mark = 2;               /* a blank: a letter in another color, with a zero */
#ifdef JOHN                     /* the owner's own image */
    opt.vowels = opt.upper = opt.styled = 1; opt.mark = 0;
#endif
#endif
  }
  /* a file may be damaged or from another version: nothing out of its range */
#define MAX1(f, m) if (opt.f > (m)) opt.f = 0;
  MAX1(nolabels, 1) MAX1(light, 1) MAX1(nopoints, 1) MAX1(vowels, 1) MAX1(clk, 3) MAX1(level, 4) MAX1(first, 2) MAX1(lower, 1) MAX1(upper, 1)
#ifdef SIMSHOW
  if (opt.sharp & 0x7E) opt.sharp = 0;
#else
  MAX1(sharp, 1)
#endif
#ifdef N64UI
  MAX1(flat, 1) MAX1(steady, 1)
#endif
  MAX1(raised, 1) MAX1(mark, 4) MAX1(line, 4) MAX1(plain, 1) MAX1(styled, 1) MAX1(watch, 7) MAX1(level2, 4)
#ifdef HEATMAP
  MAX1(noheat, 1) MAX1(heatply, MAXPLIES - 1) MAX1(heatseven, 1)
#endif
  if (opt.plies < 1 || opt.plies > MAXPLIES) opt.plies = 2; if (opt.lex >= nlex) opt.lex = 0; MAX1(simtime, 4)
  if (a_light != 255) opt.light = a_light; if (a_lex != 255) opt.lex = a_lex;
#ifdef SIMSHOW
  if (a_sharp != 255) opt.sharp = (opt.sharp & O_NOSHOW) | a_sharp;
#else
  if (a_sharp != 255) opt.sharp = a_sharp;
#endif
  if (arg_mode != 255) opt.mode = arg_mode; plies = opt.plies; return ok; }
void opt_save(void) { if (slow_disk) return; opt.plies = plies; PUT_(0, "MAGPIE.CFG", "MAGOPT1", &opt, sizeof opt); }
/* the game, and which words it is played with */
typedef struct { Game g; u8 you, lex; } Saved;          /* you: 2 if MAGPIE plays itself */
#ifdef SCRATCH
extern u32 scratch32[];     /* room that the simulation uses too: sim.c */
#define sv (*(Saved *)scratch32)
#else
static Saved sv;
#endif
u8 game_save(void) { sv.g = G; sv.you = watching ? 2 : you; sv.lex = opt.lex; return PUT_(1, "MAGPIE.SAV", "MAGSAV1", &sv, sizeof sv); }
/* the simulations of the review, so that another day they go on where they were: which game and words, what each turn has had, then the records as v_kept has them */
typedef struct { u8 lex, hp; u16 size, had[(MAXTURNS + 1) / 2]; u8 key[2][16]; } Sims; static Sims sh; static Kept sk;
static void sims_head(void) { u8 i, k; memset(&sh, 0, sizeof sh); sh.lex = opt.lex; sh.hp = hadplies; sh.size = sizeof(Kept); memcpy(sh.had, had, sizeof had); for (i = 0; i < 2 && i < G.n; i++) { const Turn *t = &G.t[i]; u8 *a = sh.key[i]; for (k = 0; k < 7; k++) a[k] = t->rack[k]; a[7] = t->p.dir; a[8] = t->p.sq; a[9] = t->p.len; a[10] = t->p.n; a[11] = (u8)t->p.score; a[12] = 1 + you; } }
#ifdef N64UI
static struct { Sims h; Kept k[(MAXTURNS + 1) / 2]; } sims_;
u8 sims_save(void) { u8 i; if (watching) return 0; sims_head(); sims_.h = sh; for (i = 0; i < (MAXTURNS + 1) / 2; i++) { v_kept(&sk, i, 0); sims_.k[i] = sk; } return put(2, &sims_, sizeof sims_); }
u8 sims_load(void) { u8 i; if (watching || !get(2, &sims_, sizeof sims_)) return 0; sims_head(); if (G.n < 2 || sims_.h.lex != sh.lex || sims_.h.size != sh.size || memcmp(sims_.h.key, sh.key, sizeof sh.key)) return 0; for (i = 0; i < (MAXTURNS + 1) / 2; i++) { sk = sims_.k[i]; v_kept(&sk, i, 1); } memcpy(had, sims_.h.had, sizeof had); hadplies = sims_.h.hp; return 1; }
#else
static u16 sum2(u16 s, const u8 *p, u16 n) { while (n--) s = (u16)(s * 31 + *p++); return s; }
/* not when MAGPIE plays itself: there is room in the file for one side */
u8 sims_save(void) { int d; u8 i, ok; u16 s; char from[90]; if (watching) return 0; sims_head(); d = open(path("MAGPIE.TMP"), O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, MODE); if (d < 0) return 0; ok = write(d, (const void *)&sh, sizeof sh) == (int)sizeof sh; s = sum2(1, (const u8 *)&sh, sizeof sh);
  for (i = 0; ok && i < (MAXTURNS + 1) / 2; i++) { v_kept(&sk, i, 0); s = sum2(s, (const u8 *)&sk, sizeof sk); ok = write(d, (const void *)&sk, sizeof sk) == (int)sizeof sk; } if (ok) ok = write(d, (const void *)&s, 2) == 2; if (close(d)) ok = 0; if (!ok) return 0;
  unlink(path("MAGPIE.SIM")); strcpy(from, path("MAGPIE.TMP")); return rename(from, path("MAGPIE.SIM")) == 0; }
/* of the game in G, or nothing: twice through the file, first only looking */
u8 sims_load(void) { static Sims f; u8 i, go, ok = 1; u16 s, t; int d; if (watching) return 0; for (go = 0; go < 2 && ok; go++) { d = open(path("MAGPIE.SIM"), O_RDONLY | O_BINARY, 0); if (d < 0) return 0; ok = read(d, (void *)&f, sizeof f) == (int)sizeof f; sims_head(); if (ok) { s = sum2(1, (const u8 *)&f, sizeof f); ok = G.n > 1 && f.lex == sh.lex && f.size == sh.size && !memcmp(f.key, sh.key, sizeof f.key); }
    for (i = 0; ok && i < (MAXTURNS + 1) / 2; i++) { ok = read(d, (void *)&sk, sizeof sk) == (int)sizeof sk; if (ok) { s = sum2(s, (const u8 *)&sk, sizeof sk); if (go) v_kept(&sk, i, 1); } } if (ok && !go) ok = read(d, (void *)&t, 2) == 2 && t == s; close(d); }
  if (ok) { memcpy(had, f.had, sizeof had); hadplies = f.hp; } return ok; }
#endif
u8 game_load(void) { u8 i, k; u16 n; if (!GET_(1, "MAGPIE.SAV", "MAGSAV1", &sv, sizeof sv)) return 0; if (sv.g.n > MAXTURNS || sv.g.nbag > 100 || sv.g.turn > 1 || sv.you > 2 || sv.lex >= nlex) return 0;
  n = sv.g.nbag; for (k = 0; k < 2; k++) for (i = 0; i < 27; i++) n += sv.g.rack[k][i]; for (i = 0; i < sv.g.n; i++) if (sv.g.t[i].p.dir <= DOWN) n += sv.g.t[i].p.n; if (n != 100) return 0;
  G = sv.g; watching = sv.you == 2; you = watching ? G.turn : sv.you; opt.lex = sv.lex; return 1; }
const char *const modeword[8] = {"CGA320", "CGA640", "HERC", "EGA", "VGA", "S640", "S800", "S1024"};
#ifdef BIGMODES
const char *const arg_text = "MAGPIE [/MODE:CGA320|CGA640|HERC|EGA|VGA|S640|S800|S1024] [/LIGHT|/DARK]\r\n       [/LEX:NWL23|CSW24] [/SHARP|/SMOOTH] [/BANKED] [/NOMAP] [/NOMOUSE]\r\n";
#else
const char *const arg_text = "MAGPIE [/MODE:CGA320|CGA640|HERC|EGA|VGA] [/LIGHT|/DARK] [/LEX:NWL23|CSW24] [/NOMOUSE]\r\n";
#endif
static u8 same(const char *a, const char *b) { for (; *a && *b; a++, b++) if ((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != *b) return 0; return !*a && !*b; }
static const char *after(const char *a, const char *b) { for (; *b; a++, b++) if ((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != *b) return 0; return a; }
void args_read(int c, char **v) { int i; u8 k, ok; const char *a, *b; for (i = 1; i < c; i++) { a = v[i]; if (*a == '/' || *a == '-') a++; ok = 1; if (same(a, "LIGHT")) a_light = 1; else if (same(a, "DARK")) a_light = 0; else if (same(a, "SHARP")) a_sharp = 1; else if (same(a, "SMOOTH")) a_sharp = 0; else if (same(a, "BANKED")) arg_banked = 1; else if (same(a, "NOMAP")) arg_nomap = 1; else if (same(a, "NOMOUSE")) arg_nomouse = 1;
    else { ok = 0; if ((b = after(a, "MODE:")) != 0) { for (k = 0; k < 8; k++) if (same(b, modeword[k])) { arg_mode = k; ok = 1; } } else if ((b = after(a, "LEX:")) != 0) for (k = 0; k < nlex; k++) if (same(b, lexlist[k])) { a_lex = k; ok = 1; } } if (!ok) arg_help = 1; } }
