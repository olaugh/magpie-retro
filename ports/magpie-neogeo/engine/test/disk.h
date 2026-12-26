/* The tests' part of a port, on tools/r68: files (r68 -d, in this order: words, leaves, rated players, and one of the test's own), memory, and the tables taken in as a port does.
   ONLY24: Tables68.only24. MEMA, SIZEA, MEMB, SIZEB: free memory, one block or two. FORM 3 or 4: that form or stop; 0: what the engine chooses. ROOM: the work space, 0: what m68_plan says; LV: the size of the leaves, 0: what it says */
#include "magpie68.h"
#define PORT(a) (*(volatile u32 *)(a))
#define CLK PORT(0xFF0008)
void put_s(const char *), put_n(s32), put_c(char);
static u32 dpos; static u8 dnum; static s32 rd(void *to, u32 n) { PORT(0xFF0010) = (u32)to; PORT(0xFF0014) = (u32)dnum << 24 | dpos; PORT(0xFF0018) = n; n = PORT(0xFF0018); dpos += n; return n; }
static void dopen(u8 f) { dnum = f; dpos = 0; }
static u8 *fr[2] = {(u8 *)MEMA, (u8 *)MEMB}; static u32 left[2] = {SIZEA, SIZEB};
static void *get(u32 n) { u8 b = left[1] >= n && left[1] < left[0] ? 1 : 0; u8 *p; if (left[b] < n) b ^= 1; if (left[b] < n) return 0; n = (n + 1) & ~1UL; p = fr[b]; fr[b] += n; left[b] -= n; return p; }       /* from the smaller block that has it */
static void die(const char *s) { put_s(s); put_s("\n"); PORT(0xFF0004) = 9; }
#ifndef ONLY24
#define ONLY24 0
#endif
#ifndef ROOM
#define ROOM 0
#endif
#ifndef LV
#define LV 0
#endif
#ifndef FORM
#define FORM 0
#endif
#ifndef KNOW
#define KNOW 0
#endif
#ifndef WHOLE
#define WHOLE 0
#endif
static Tables68 tab;
static void load(void) { u32 n, a, b; Plan68 p; dopen(0); rd(&n, 4); m68_plan(&p, n, left[0], left[1], WHOLE, KNOW, 8192, ONLY24); if (FORM) p.form = FORM; if (ROOM) p.room = ROOM; if (LV) p.leaves = LV;
  if (!p.form) die("too little memory");
  if (!FORM && !ROOM && !LV) { u32 k = KNOW && p.know ? KNOW : 0;    /* as a port does it: every part where the plan has it */
#define PUT(p_, b_, n_) { p_ = (void *)fr[b_]; fr[b_] += (n_) + 7 & ~7UL; if (left[b_] < ((n_) + 7 & ~7UL)) die("the plan does not fit"); left[b_] -= (n_) + 7 & ~7UL; }
    PUT(tab.mem[0], p.wordsb, p.mem[0]) tab.memsize[0] = p.mem[0]; if (p.mem[1]) PUT(tab.mem[1], p.wordsb ^ 1, p.mem[1]) tab.memsize[1] = p.mem[1]; PUT(tab.leaves, p.leavesb, p.leaves) tab.leavesize = p.leaves; if (k) PUT(tab.know, p.knowb, k) PUT(tab.room, p.roomb, p.room) tab.roomsize = p.room; }
  else {
  /* the words first, where they need it; the work space last */
  if (p.form == 4) { b = left[1] > left[0]; tab.mem[0] = fr[b]; a = left[b] > M68_FAST(n) ? M68_FAST(n) : left[b] & ~3UL; tab.memsize[0] = a; fr[b] += a; left[b] -= a; if (a < M68_FAST(n)) { a = M68_FAST(n) - a; b ^= 1; if (left[b] < a) die("no room for the words"); tab.mem[1] = fr[b]; tab.memsize[1] = a; fr[b] += a; left[b] -= a; } }
  else if (left[0] >= M68_SMALL(n) || left[1] >= M68_SMALL(n)) { tab.memsize[0] = M68_SMALL(n); tab.mem[0] = get(M68_SMALL(n)); } else { tab.memsize[0] = 2 * n; tab.mem[0] = get(2 * n); tab.memsize[1] = M68_SPLIT(n); tab.mem[1] = get(M68_SPLIT(n)); }
  tab.leavesize = p.leaves; tab.leaves = get(p.leaves); if (KNOW) tab.know = get(KNOW); a = left[0] > left[1] ? left[0] : left[1]; if (p.room > a) p.room = a & ~1UL; tab.roomsize = p.room; tab.room = get(p.room); if (!tab.room || !tab.leaves || (KNOW && !tab.know)) die("no room");
  }
  tab.only24 = ONLY24;
  a = CLK; if (!m68_load(&tab, n, rd)) die("words?"); a = CLK - a; if (FORM && tab.form != FORM) die("not that form"); dopen(1); if (rd((void *)tab.leaves, p.leaves) != p.leaves) die("leaves?"); if (KNOW && tab.know) { dopen(2); if (rd((void *)tab.know, KNOW) != KNOW) die("know?"); }
  b = CLK; if (!m68_open(&tab)) die("tables?"); b = CLK - b; put_s("L form "); put_n(tab.form); put_s("room "); put_n(p.room); put_s("leaves "); put_n(p.leaves); put_s("left "); put_n(left[0]); put_n(left[1]); put_s("clocks to load, to open "); put_n(a); put_n(b); put_c('\n'); }
