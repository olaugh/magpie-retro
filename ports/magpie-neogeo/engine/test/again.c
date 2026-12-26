/* On tools/r68 with 2 MB: the lexicon changed in a running program, as the ports do it, in every form and way of loading; m68_open again with other tables; and what must be refused.
   Files: NWL23.d68, NWL23.lv4, CSW24.d68, CSW24.lv4. Every way must give the same sum of equities for its lexicon, and know its words */
#include "magpie68.h"
#define PORT(a) (*(volatile u32 *)(a))
void put_s(const char *), put_n(s32); static u32 dpos, at; static u8 dnum; static s32 rd(void *to, u32 n) { PORT(0xFF0010) = (u32)to; PORT(0xFF0014) = (u32)dnum << 24 | dpos; PORT(0xFF0018) = n; n = PORT(0xFF0018); dpos += n; return n; }
static s32 shortrd(void *to, u32 n) { return rd(to, n) - (dpos > 200000 ? 2 : 0); }
static Tables68 t; static u8 lv[2][62948] __attribute__((aligned(4))); static u32 room[25000]; static u32 bad; extern u8 form68;
static u32 sum(void) { u32 s = 0; u8 g, i; for (g = 0; g < 2; g++) { game_new(g + 5, 0); for (i = 0; i < 12 && !G.over; i++) { static Play p; game_ready(); wanted = 1; generate(); p = top[0]; s = s * 31 + (u16)p.eq; game_commit(&p); } } return s; }
static u8 word(const char *w) { u8 b[16], n = 0; for (; *w; w++) b[n++] = *w - 64; return word_ok(b, n); }
static void look(const char *how, u8 l, u8 form) { static u32 first[2]; u32 s; s = sum(); if (!first[l]) first[l] = s; put_s(how); put_s(l ? "CSW24 " : "NWL23 "); put_n(form68); put_n(s >> 1); if (s != first[l] || form68 != form || !word("QUIZ") || word("QUIZX") || word("CH") != l || !word("CWM")) { bad++; put_s("WRONG"); } put_s("\n"); }
static u32 begin(u8 l) { u32 n; dnum = l * 2; dpos = 0; rd(&n, 4); return n; }
static void refused(const char *how, u8 r) { put_s(how); put_s(r ? "taken: WRONG\n" : "refused\n"); bad += r != 0; }
int main(void) { u8 l, k; u32 n; u8 *A = (u8 *)MEMA, *B = (u8 *)MEMB; for (l = 0; l < 2; l++) { dnum = l * 2 + 1; dpos = 0; rd(lv[l], 62948); }
  for (k = 0; k < 2; k++) for (l = 0; l < 2; l++) {
    /* as engine/ wants it: the file whole, or in two blocks */
    { static Tables68 o; n = begin(l); dpos = 0; o.words = A; o.leaves = lv[l]; o.leavesize = 62948; o.room = room; o.know = 0; if (k) { o.children = B; rd(A, M68_SPLIT(n)); rd(B, 2 * n); } else { o.children = 0; rd(A, M68_SMALL(n)); } if (!m68_open(&o)) bad++; look(k ? "m68_open, two blocks " : "m68_open ", l, 3); o.know = A; if (!m68_open(&o)) bad++; look("  again ", l, 3); }
    t.leaves = lv[l]; t.leavesize = 62948; t.room = room; t.roomsize = sizeof room; t.know = 0; t.mem[0] = A; t.mem[1] = B;
    n = begin(l); t.memsize[0] = M68_FAST(n); t.memsize[1] = 0; if (!m68_load(&t, n, rd) || !m68_open(&t)) bad++; look("m68_load ", l, 4); t.know = A; if (!m68_open(&t)) bad++; look("  again ", l, 4);
    n = begin(l); t.memsize[0] = 300000 + 65536 * k; t.memsize[1] = M68_FAST(n) - t.memsize[0]; if (!m68_load(&t, n, rd) || !m68_open(&t)) bad++; look("m68_load, two blocks ", l, 4);
    n = begin(l); t.memsize[0] = M68_SMALL(n); t.memsize[1] = 0; if (!m68_load(&t, n, rd) || !m68_open(&t)) bad++; look("m68_load, small ", l, 3); t.know = A; if (!m68_open(&t)) bad++; look("  again ", l, 3);
    n = begin(l); t.memsize[k] = 2 * n; t.memsize[1 - k] = M68_SPLIT(n); if (!m68_load(&t, n, rd) || !m68_open(&t)) bad++; look("m68_load, small, two blocks ", l, 3);
    n = begin(l); t.memsize[0] = M68_SMALL(n) - 2; t.memsize[1] = 0; refused("too little memory ", m68_load(&t, n, rd)); refused("m68_open after that ", m68_open(&t));
    n = begin(l); t.memsize[0] = M68_FAST(n); refused("a file that ends early, 4 bytes ", m68_load(&t, n, shortrd)); n = begin(l); t.memsize[0] = M68_SMALL(n); refused("and 3 ", m68_load(&t, n, shortrd)); }
  put_n(bad); put_s("wrong\n"); return bad != 0; }
