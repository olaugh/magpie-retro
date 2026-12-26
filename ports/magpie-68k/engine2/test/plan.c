/* On the host: m68_plan with every size of one block and of two, in steps of STEP KB. What it accepts must fit where it says, with the rated players' table in one piece and keep bytes over; what it refuses or
   leaves out must not be possible for a plain way of laying things (the larger block first). Prints how often each form came, and the least memory taken */
#include <stdio.h>
#include <stdlib.h>
#include "magpie68.h"
u8 *d68, form68, *host4; u16 *k68; u32 wrap68, root68, pres68; void *pre68;
#define UP(x) (((x) + 7) & ~7UL)
static u32 x[2]; static int take(int i, u32 n) { n = UP(n); if (x[i] < n) return 0; x[i] -= n; return 1; }
static int any(u32 n) { int i = x[0] < x[1] ? 0 : 1; return take(i, n) || take(i ^ 1, n); }
/* the plain way: 1 if it finds a place for all with r bytes of work space */
static int plain(u32 n, u32 a, u32 b, int form, u32 leaves, u32 know, u32 keep, u32 r) { u32 z = form == 4 ? M68_FAST(n) : M68_SMALL(n); int i = b > a; x[0] = a & ~7UL; x[1] = b & ~7UL;
  if (!take(i, z)) { if (form == 4) { z = UP(z) - x[i]; if (x[i] < n + 2) return 0; x[i] = 0; if (!take(i ^ 1, z)) return 0; } else if (!take(i, 2 * n) || !take(i ^ 1, M68_SPLIT(n))) return 0; }
  return any(leaves) && any(know) && any(r) && x[0] + x[1] >= keep + 16; }
int main(int c, char **v) { static const u32 N[2] = {124573, 177115}, kn[2] = {131072, 262144}, keeps[2] = {8192, 16384}; int l, w, k, m; u32 step = (c > 1 ? atoi(v[1]) : 4) * 1024, bad = 0;
  for (l = 0; l < 2; l++) for (w = 0; w < 2; w++) for (k = 0; k < 3; k++) { u32 A, B, n = N[l], know = k ? kn[l] + (k > 1 ? 8192 : 0) : 0, keep = keeps[k > 1], cnt[5] = {0}, no = 0, whole = 0, low = 0, left = 0;
    for (A = 250000; A <= 2000000; A += step) for (B = 0; B <= 1100000; B += step) { Plan68 p; int g; m68_plan(&p, n, A, B, w, know, keep, 0);
      if (!p.form) { no++; if (plain(n, A, B, 3, 62948, 0, keep, M68_ROOM_MIN)) bad++, printf("refused: %u %u\n", A, B); continue; }
      cnt[p.form]++; whole += p.leaves == 402750; low += p.room < M68_ROOM; left += know && !p.know; x[0] = A & ~7UL; x[1] = B & ~7UL;
      m = p.mem[0] + p.mem[1]; if (p.form == 4 ? m < M68_FAST(n) || p.mem[0] < n + 2 : p.mem[1] ? p.mem[0] < 2 * n || p.mem[1] < M68_SPLIT(n) : p.mem[0] < M68_SMALL(n)) bad++, printf("words: %u %u\n", A, B);
      g = take(p.wordsb, p.mem[0]) && take(p.wordsb ^ 1, p.mem[1]) && take(p.leavesb, p.leaves) && take(p.knowb, p.know ? know : 0) && p.room >= M68_ROOM_MIN && p.room <= M68_ROOM_MAX && !(p.room & 1) && take(p.roomb, p.room) && x[0] + x[1] >= keep;
      if (!g) bad++, printf("does not fit: %u %u form %d\n", A, B, p.form);
      if (know && !p.know && plain(n, A, B, 3, 62948, know, keep, M68_ROOM)) bad++, printf("the table left out: %u %u\n", A, B);
      if (p.form == 3 && plain(n, A, B, 4, 62948, know, keep, M68_ROOM)) bad++, printf("form 4 fits: %u %u\n", A, B); }
    printf("%s, whole leaves %d, table %6u, keep %5u: refused %u, form 3 %u, form 4 %u; whole leaves %u, no place for the table %u, work space under %lu %u\n", l ? "CSW24" : "NWL23", w, know, keep, no, cnt[3], cnt[4], whole, left, M68_ROOM, low); }
  for (l = 0; l < 2; l++) { Plan68 p; u32 f; for (f = 300000; m68_plan(&p, N[l], f, 0, 0, 0, 8192, 0), !p.form; f += 8) ; printf("%s, one block, keep 8192: from %u bytes on\n", l ? "CSW24" : "NWL23", f); }
  printf("%u wrong\n", bad); return bad != 0; }
