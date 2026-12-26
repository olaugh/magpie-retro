/* The program: what it needs of the machine, the tables, and out again. Any Kickstart from 1.2; with 1 MB both lexica */
#include "play.h"
#include "magpie68.h"
#include "tables.h"
/* two sets of numbers for the rated players, from common/nerf.c compiled twice (Makefile) */
void nerf_start_n(void), nerf_finish_n(void), nerf_start_c(void), nerf_finish_c(void); s16 nerf_place_n(const Play *), nerf_place_c(const Play *);
void nerf_start(void) { if (lex) nerf_start_c(); else nerf_start_n(); } void nerf_finish(void) { if (lex) nerf_finish_c(); else nerf_finish_n(); } s16 nerf_place(const Play *p) { return lex ? nerf_place_c(p) : nerf_place_n(p); }
static void *leaf, *know, *room; static Tables68 t; static const char *const files[3] = {"NWL23.d68", "CSW24.d68", 0};
static void piece(u32 n) { loaded += n; ui(U_PANEL); }
static void name(char *b, u8 l, const char *ext) { const char *s = lexname[l]; while (*s) *b++ = *s++; while ((*b++ = *ext++) != 0) ; }
static void cat(char *b, const char *d, u8 l, const char *ext) { while (*d) *b++ = *d++; name(b, l, ext); }
static void drop(void **p) { m_give(*p); *p = 0; }
static void log2(const char *s, u32 n) { t_str(s); t_num(n); }
u8 knows(void) { return know != 0; }
static u8 fail(const char *s) { log2("no: free ", m_total()); log2(" largest ", m_free()); t_str("\n"); say(s, 2); prog = 0; toload = loaded = 0; return 0; }
extern void *am_exec; s32 lib(void *, s32, const s32 *); static u32 largest(u32 kind) { s32 r[8] = {0}; r[1] = kind | 0x20000; return lib(am_exec, -216, r) & ~3UL; }       /* AvailMem: 2 chip, 4 the rest */
static void *w0, *w1; static s32 wh; static s32 wread(void *to, u32 n) { return m_read(wh, to, n); }
/* the words go through the engine (m68_load), at 4 bytes an arc or 3, in one block or in one of each kind; m68_plan says what goes where, and the work space gets what is left */
u8 tables(u8 l) { char f[24]; static const u8 kind[2] = {4, 2}; s32 h, nw, nl; u32 n, keep, c; u8 whole; void *kn = 0; Plan68 p; u32 t0 = m_frames; lex = l; tables_out(); m_quiet(1); probad = 0;
  name(f, l, ".wk"); keep = m_size(f) > 0 || m_total() > 1400000UL ? (l ? 262144UL : 131072UL) + 8192 : 0; name(f, l, ".d68"); nw = m_size(f); h = nw > 0 ? m_openfile(f) : 0; if (!h || m_read(h, &n, 4) != 4) { m_closefile(h); return fail("THE FILE OF WORDS IS NOT THERE"); }
  if (!play_room()) { m_closefile(h); return fail("NOT ENOUGH MEMORY. 1 MB IS NEEDED"); }
  /* all of the leaves, where memory is plenty and the file is there or on MAGPIE2 in another drive; else the short table */
  name(f, l, ".lvs"); nl = m_size(f); if (nl != 402750 && m_total() > 402750 + 300000UL) { cat(f, "MAGPIE2:", l, ".lvs"); nl = m_size(f); } whole = nl == 402750;
  /* 16384 bytes are left alone. keep: a place for the rated players' table, held while the work space is taken */
  { u32 b = largest(2); m68_plan(&p, n, largest(4), b > 2048 ? b - 2048 : 0, whole, keep, 16384, 0); /* a little chip memory for the system, which shows the dragged tile */ if (!p.form) m68_plan(&p, n, largest(4), b, whole, keep, 16384, 0); }
  /* and chip memory for a larger screen or more colors, if the tables lose nothing by it */
  { Plan68 q; u32 b = largest(2), s = 320L * (m_hz == 60 ? 400 : 512) - 80L * scr.h * scr.planes, i; for (i = 0; i < 2; i++, s /= 3) if ((s32)s > 0 && b > s) { m68_plan(&q, n, largest(4), b - s, whole, keep, 16384, 0); if (q.form && q.form == p.form && q.leaves == p.leaves && q.know >= p.know && q.room >= p.room) { p = q; break; } } }
  prog = 1; loaded = 0; toload = nw + p.leaves; say("", 0); t.mem[1] = 0; t.memsize[0] = p.mem[0]; t.memsize[1] = p.mem[1];
  if (p.form) { t.mem[0] = w0 = m_take(p.mem[0], kind[p.wordsb]); if (p.mem[1]) t.mem[1] = w1 = m_take(p.mem[1], kind[p.wordsb ^ 1]); leaf = m_take(p.leaves, kind[p.leavesb]); if (p.know) kn = m_take(keep, kind[p.knowb]); room = m_take(p.room, kind[p.roomb]); m_give(kn); }
  if (!w0 || (p.mem[1] && !w1) || !leaf || !room) { m_closefile(h); return fail("NOT ENOUGH MEMORY. 1 MB IS NEEDED"); }
  t.leaves = leaf; t.leavesize = nl = p.leaves; t.know = 0; t.room = room; t.roomsize = p.room; wh = h; m_piece = piece; c = m68_load(&t, n, wread); m_closefile(h); if (!c) { m_piece = 0; return fail("THE FILE OF WORDS CANNOT BE READ"); }
  if (nl != 402750) name(f, l, ".lv4"); c = m_load(f, leaf, nl); m_piece = 0; if (c != (u32)nl) return fail("THE FILE OF LEAVES CANNOT BE READ"); toload = loaded = 0; prog = 0;
  if (!m68_open(&t)) return fail("THE FILE OF WORDS IS DAMAGED"); log2("form ", t.form); log2(" room ", t.roomsize); log2(" loaded in ", m_ms(m_frames - t0)); log2(" ms, free ", m_total()); log2(" largest ", m_free()); t_str(nl == 402750 ? ", all leaves\n" : "\n"); return 1; }
u8 want_know(void) { char f[24]; s32 n = lex ? 262144 : 131072; const char *from = 0; static char far_[32]; if (know) return 1; name(f, lex, ".wk"); m_quiet(1); if (m_free() < (u32)n + 8192) { say(lace || planes == 4 ? "NO MEMORY FOR RATED PLAYERS ON THIS SCREEN" : lex ? "RATED PLAYERS NEED 2 MB WITH CSW24" : "TOO LITTLE MEMORY FOR RATED PLAYERS", 2); return 0; }
  if (m_size(f) == n) from = f; else { cat(far_, "MAGPIE2:", lex, ".wk"); for (;;) { if (m_size(far_) == n) { from = far_; break; } if (m_size(f) == n) { from = f; break; } if (!ask_disk(1)) { say("", 0); return 0; } } }
  know = m_alloc(n, 0); if (!know) return 0; prog = 1; toload = n; loaded = 0; say("", 0); m_piece = piece; n = m_load(from, know, n); m_piece = 0; prog = 0; if (n != (s32)toload) { drop(&know); toload = loaded = 0; say("ITS FILE CANNOT BE READ", 2); return 0; } toload = loaded = 0; t.know = know; return m68_open(&t); }
void tables_out(void) { drop(&w0); drop(&w1); drop(&leaf); drop(&know); drop(&room); }
/* 40000: what may be lost to pieces */
static u8 fits(u32 mem, u8 la, u8 pl) { static u32 is[2]; s32 n = m_size(files[lex]); if (n > 0) is[lex] = n; /* the disk may be out of the drive */ return mem >= is[lex] + 62948UL + M68_ROOM + 16000 + 80UL * (u32)(m_hz == 60 ? 200 : 256) * (la ? 2 : 1) * pl + 40000; }
u8 room_for(u8 la, u8 pl) { return fits(m_total() + m_had(w0) + m_had(w1) + m_had(leaf) + m_had(know) + m_had(room) + 80UL * scr.h * scr.planes, la, pl); }
/* a message that begins with N is about memory (tables) */
static u8 short_(u8 l) { static char m[] = "NO MEMORY FOR NWL23. END OTHER PROGRAMS"; u8 i; if (msg[0] != 'N') return 0; for (i = 0; i < 5; i++) m[14 + i] = lexname[l][i]; say(m, 2); return 1; }
u8 words_in(u8 l) { if (tables(l)) return 1; if (!short_(l)) return 0; if (m_nowb() && tables(l)) return 1;
  if (short_(l) && (lace || planes == 4)) { drop(&w0); drop(&w1); drop(&leaf); drop(&room); lace = 0; planes = 2; m_open(S_HIRES, 2); ui_full(); if (tables(l)) { say("NOT ENOUGH MEMORY FOR THAT SCREEN", 2); return 1; } } short_(l); return 0; }
/* for tests: KEEP c s in the shell takes memory away until c KB of chip and s KB of other memory are left, each in one piece as on a machine just started: the scraps elsewhere are taken too */
static s32 number(const char **a, const char *e) { s32 n = 0; while (*a < e && **a == ' ') ++*a; while (*a < e && **a >= '0' && **a <= '9') n = n * 10 + *(*a)++ - '0'; return n; }
static u32 avail(u32 kind) { s32 r[8] = {0}; r[1] = kind; return lib(am_exec, -216, r); }
static void hold(u32 kind, u32 n) { u32 k, b = avail(kind | 0x20000); void *p; u8 i; if (b < n) return; p = m_take(b, kind); for (i = 0; i < 6 && (k = avail(kind | 0x20000)) > 1024; i++) m_take(k, kind); m_give(p); if (b > n + 8) m_take(b - n, kind); }
static void keep(void) { const char *a = (const char *)am_args[0], *e = a + am_args[1]; s32 c, s; if (m_wb || am_args[1] < 6 || a[0] != 'K' || a[1] != 'E' || a[2] != 'E' || a[3] != 'P') return; a += 4; c = number(&a, e) << 10; s = number(&a, e) << 10;
  hold(4, s); hold(2, c); log2("kept chip ", avail(2)); log2(" other ", avail(4)); t_str("\n"); }
int main(void) { u8 ok = 0, less = 0; t_init(); if (!m_init()) return 20; log2("magpie, free ", m_total()); log2(" largest ", m_free()); t_str("\n"); keep();
  if (m_home(files)) { u8 i; for (i = 0; i < 2; i++) have[i] = m_size(files[i]) > 0; lex = have[0] ? 0 : 1; sets_first(); if (!have[lex]) lex ^= 1; }
  /* a saved wish for a larger screen that would leave too little for the words: known now, for a screen given up later leaves memory in pieces */
  if ((lace || planes == 4) && have[lex] && !fits(m_total(), lace, planes)) { lace = 0; planes = 2; less = 1; }
  if (!m_open(lace ? S_LACE : S_HIRES, planes) && !m_open(S_HIRES, planes = 2)) { m_exit(); return 20; } if (scr.h < 300) lace = 0; hz = m_hz; board_clear(); { u8 i; for (i = 0; i < 7; i++) slot[i] = 255; } side = P_TITLE; mn = 0; prog = 1; ui_full();
  if (have[0] | have[1]) ok = words_in(lex); else say("NO WORDS HERE: NWL23.d68 OR CSW24.d68", 2);
  if (ok && less) say("NOT ENOUGH MEMORY FOR THAT SCREEN", 2);
  if (ok) { const char *a = (const char *)am_args[0]; if (!m_wb && am_args[1] > 3 && a[0] == 'T' && a[1] == 'E' && a[2] == 'S' && a[3] == 'T') selftest(); else run(); } else { Event e; prog = probad = 1; ui(U_ALL); t_str("failed\n"); for (;;) { if (!m_event(&e)) { m_vsync(); continue; } if ((e.type == E_KEY && e.ch == 27) || (e.type == E_DOWN && !e.b)) break; } }
  m_exit(); t_str("bye\n"); t_end(); return 0; }
