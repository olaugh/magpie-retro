/* Loads the engine's tables into memory of their own (load86.h) */
#include "load86.h"
u16 delta, npop, popo[256], dirb[6]; u8 popr[256];
static const char *const *part; static Ask asker; static u8 wrong;
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
u8 *LP, *midp, *topp, *lv8; u16 *dirp; static FILE *h;
typedef u8 *Mem; static Mem room(u32 n) { return (Mem)calloc(n + 65536, 1); }
static u16 some(void *p, u16 n) { return h ? (u16)fread(p, 1, n, h) : 0; }
static void shut(void) { if (h) fclose(h); h = 0; } static u8 open1(const char *n) { h = fopen(n, "rb"); return h != 0; }
#define ON(p, k) ((p) + (k))
#else
#include <dos.h>
#include <fcntl.h>
void __cdecl __far setdelta(u16 n); u16 LS[6], dirseg, midseg, topseg, preseg, lseg, prelim; signed char __far *lvt; static int h = -1;
typedef u16 Mem; static u16 got[12]; static u8 ngot; static Mem room(u32 n) { unsigned s; if (_dos_allocmem((unsigned)((n + 15) >> 4), &s)) return 0; got[ngot++] = s; return s; }
/* all of it back to DOS, before other words are loaded */
void tables_free(void) { while (ngot) _dos_freemem(got[--ngot]); preseg = 0; }
/* the table of beginnings: as much as there is, most bytes at the most. Returns what it got; under 2000 bytes is no use */
u16 tables_work(u16 most) { unsigned free; if (_dos_allocmem(0xFFFF, &free) && free < (most >> 4)) most = (u16)free << 4; if (most < 2000 || !(preseg = room(most))) return 0; prelim = most - 200; return most; }
void (*tables_tell)(u16 kb);   /* called for each piece read */
static u16 kbs;
/* a sum over all that is read in pieces of up to 16 KB: a bad floppy must not give a game with bad words. tables_sum: what it came to; the game compares it (sums86.h) */
u16 tables_sum; 
#ifdef GAME
u16 sum86(const void __far *p, u16 paras, u16 sum); extern u8 __far crithit;
#endif
static void shut(void) { if (h >= 0) _dos_close(h); h = -1; } 
#ifdef GAME
/* 1 if it is there. An empty drive calls INT 24h, which must not be held against the next disk that is read well; before DOS 3 it may also say that all is well */
u8 opened(const char *n, int *to) { u8 ok; crithit = 0; ok = !_dos_open(n, O_RDONLY, to); if (crithit && ok) { _dos_close(*to); ok = 0; } crithit = 0; return ok; }
static u8 open1(const char *n) { if (opened(n, &h)) return 1; h = -1; return 0; }
#else
static u8 open1(const char *n) { return !_dos_open(n, O_RDONLY, &h); }
#endif
#define ON(s, k) ((s) + (u16)((k) >> 4))
#endif
/* the next n bytes, going on to the next part where one ends */
#ifdef HOST
static void rd(void *p, u16 n) { u16 k; for (;;) { k = some(p, n); n -= k; p = (u8 *)p + k; if (!n) return; shut(); if (!*part) { wrong = 3; return; } if (!open1(*part++)) { wrong = 2; return; } } }
#define rdf rd
#else
static void rdf(void __far *p, u16 n) { unsigned k; for (;;) { k = 0; if (h >= 0) _dos_read(h, p, n, &k); n -= k; p = (u8 __far *)p + k; if (!n) return; shut(); if (!*part) { wrong = 3; return; } while (!open1(*part)) if (!asker || !asker(*part)) { wrong = 2; return; } part++; } }
static void rd(void *p, u16 n) { rdf(p, n); }
#endif
static Mem big(u32 n) { Mem s = room(n), at = s; u16 w; if (!s) { if (!wrong) wrong = 1; return 0; } while (n && !wrong) { w = n > 16384 ? 16384 : (u16)n;
#ifdef HOST
    rdf(at, w);
#else
    rdf(MK_FP(at, 0), w);
#ifdef GAME
    if (crithit) { crithit = 0; if (!wrong) wrong = 2; } tables_sum = sum86(MK_FP(at, 0), w >> 4, tables_sum);
#endif
#endif
    n -= w; at = ON(at, (u32)w);
#ifndef HOST
    kbs += w >> 10; if (tables_tell) (*tables_tell)(kbs);
#endif
  } return s; }
static u32 word32(void) { u8 b[4]; rd(b, 4); return (u32)b[3] << 24 | (u32)b[2] << 16 | (u16)(b[1] << 8 | b[0]); }
static u16 word16(void) { u8 b[2]; rd(b, 2); return (u16)(b[1] << 8 | b[0]); }
u8 tables_words(const char *const *parts, Ask ask, u16 work) { u32 m, nf, x; u16 i; u8 r, n; Mem l; part = parts; asker = ask; wrong = 0; shut();
#ifndef HOST
  kbs = 0;
#endif
  m = word32(); nf = word32(); npop = word16(); word16(); delta = word16(); n = delta ? (u8)(m / delta) : 9; if (word16() != 1 || n > 6 || npop > 255 || delta & 31 || delta > 32768U) { shut(); return wrong ? wrong : 3; }
  for (i = 0; i < npop; i++) { x = word32(); popo[i] = (u16)x & 0x7FFF; popr[i] = (u8)((u8)(x >> 15) << 1); }
  l = big(m * 2); for (r = 0; r < n; r++) { dirb[r] = (u16)r * (delta >> 4);
#ifndef HOST
    LS[r] = l + (u16)r * (delta >> 3);
#endif
  } i = (u16)(m >> 4);  /* the counts, two bytes for 32 arcs, and one more at the end: gen86.asm counts back from the next */
#ifdef HOST
  LP = l; if (!wrong) dirp = (u16 *)big(i); if (!wrong) midp = big(nf); if (!wrong) topp = big((nf + 3) / 4); (void)work;
#else
  setdelta(delta); if (!wrong) { if (!(dirseg = room((u32)i + 2))) wrong = 1; else { rdf(MK_FP(dirseg, 0), i); *(u16 __far *)MK_FP(dirseg, i) = (u16)nf;
#ifdef GAME
    tables_sum = sum86(MK_FP(dirseg, 0), i >> 4, tables_sum);
#endif
  } }
  if (!wrong) midseg = big(nf); if (!wrong) topseg = big((nf + 3) / 4);
  if (work && !wrong) { if (!(preseg = room(work))) wrong = 1; prelim = work - 200; }
#endif
  shut(); return wrong; }
u8 tables_leaves(const char *name, Ask ask) { const char *n[2]; n[0] = name; n[1] = 0; part = n; asker = ask; wrong = 0; shut();
#ifdef HOST
  lv8 = big(31464);
#else
  lseg = big(31464); lvt = MK_FP(lseg, 0);
#endif
  shut(); return wrong; }
