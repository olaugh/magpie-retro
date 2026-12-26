# ports.py DIR: moves the ports in DIR/st and DIR/amiga from engine/ to engine2/ (DESIGN.md, "For the ports"). Stops at the first text that is not there exactly once: the ports have changed since then,
# and that step must be done by hand. Try it on a copy first: files before that step are already written. Made for the ports as they were on 24 December 2026, 21:05
import sys
R=sys.argv[1].rstrip('/')+'/'
def ed(p,rs):
    s=open(R+p).read()
    for a,b in rs:
        if s.count(a)!=1: sys.exit('%s: %d times: %s'%(p,s.count(a),a[:120]))
        s=s.replace(a,b)
    open(R+p,'w').write(s)
ed('st/Makefile',[('ENG = ../engine\n','ENG = ../engine2\n'),('setup68.o leaves4.o','setup68.o load68.o leaves4.o')])
ed('st/src/mach.h',[('void m_release(void *p);','void m_release(void *p); s32 m_openp(const char *name), m_readp(s32 h, void *to, u32 n); void m_closep(s32 h);')])
ed('st/src/st.c',[('u8 m_hard(void)','s32 m_openp(const char *name) { return opened_(name); } s32 m_readp(s32 h, void *to, u32 n) { return GEMDOS(0x3F, (u16)h, L(n), L(to)); } void m_closep(s32 h) { GEMDOS(0x3E, (u16)h); }\nu8 m_hard(void)')])
s=open(R+'st/src/store.c').read(); i=s.find('u8 lex_load(u8 l) {'); j=s.find("/* ---- the review's room ---- */")
s=s[:i]+'''/* the words come in through the engine (m68_load), which wants them in pieces and puts them where they stay */
static s32 wh; static u32 wgot; static s32 wread(void *to, u32 n) { u32 k = 0; s32 r; while (k < n) { r = m_readp(wh, (u8 *)to + k, n - k > 16384 ? 16384 : n - k); if (r <= 0) break; k += r; wgot += r; stepped(wgot); } return k; }
u8 lex_load(u8 l) { s32 w = m_size(fname(l, "D68")), v = m_size(fname(l, "LVS")), k = m_size(fname(l, "WK\\0")); u32 n = 0; Plan68 p; u8 ok; m_release(tab.mem[0]); tab.mem[0] = 0; drop(&tab.leaves); drop(&tab.know); m_release(tab.room); tab.room = 0; rated = 255; if (w <= 0) return 0;
  wh = m_openp(fname(l, "D68")); if (wh < 0) return 0; m_readp(wh, &n, 4); m68_plan(&p, n, m_free(), 0, v == 402750, k > 0 ? k : 0, 8192, 0); if (!p.form) { m_closep(wh); return 0; }
  tab.memsize[0] = p.mem[0]; tab.mem[0] = m_alloc(tab.memsize[0], 0); tab.leavesize = p.leaves; tab.leaves = m_alloc(p.leaves, 0); tab.roomsize = p.room; tab.room = m_alloc(p.room, 0); exact = p.leaves == 402750;
  toload = (u16)((w + p.leaves) >> 10); base_ = 0; wgot = 4; ok = tab.mem[0] && tab.leaves && tab.room && m68_load(&tab, n, wread); m_closep(wh); if (!ok) return 0;
  base_ = w; if (m_loadp(fname(l, exact ? "LVS" : "LV4"), (void *)tab.leaves, p.leaves, stepped) != (s32)p.leaves || !m68_open(&tab)) return 0; if (lex != l) havegame = 0; lex = l; lex_numbers(l); t_str(lexname[l]); t_str(exact ? " read, whole leaves, free " : " read, free "); t_num(m_free()); t_str(" form "); t_num(p.form); t_str(" room "); t_num(p.room); t_nl(); return 1; }
'''+s[j:]
open(R+'st/src/store.c','w').write(s)
ed('amiga/Makefile',[('ENG = ../engine\n','ENG = ../engine2\n'),('search68.o setup68.o leaves4.o leaves68.o)\nH =','search68.o setup68.o load68.o leaves4.o leaves68.o)\nH ='),('$(addprefix $B/,search68.o setup68.o leaves4.o','$(addprefix $B/,search68.o setup68.o load68.o leaves4.o'),('$B/open68.o: $(ENG)/src/open68.c ; m68k-elf-gcc $(ENGC) -c','$B/open68.o: $(ENG)/src/open68.c $(ENG)/src/magpie68.h ; m68k-elf-gcc $(ENGC) -Os -c')])
s=open(R+'amiga/src/main.c').read(); i=s.find('u8 tables(u8 l) {'); j=s.find('u8 want_know(void) {')
s=s[:i]+'''extern void *am_exec; s32 lib(void *, s32, const s32 *); static u32 largest(u32 kind) { s32 r[8] = {0}; r[1] = kind | 0x20000; return lib(am_exec, -216, r) & ~3UL; }       /* AvailMem: 2 chip, 4 the rest */
static void *w0, *w1; static s32 wh; static s32 wread(void *to, u32 n) { return m_read(wh, to, n); }
/* the words go through the engine (m68_load), at 4 bytes an arc or 3, in one block or in one of each kind; m68_plan says what goes where, and the work space gets what is left */
u8 tables(u8 l) { char f[24]; static const u8 kind[2] = {4, 2}; s32 h, nw, nl; u32 n, keep, c; u8 whole; void *kn = 0; Plan68 p; u32 t0 = m_frames; lex = l; drop(&w0); drop(&w1); drop(&leaf); drop(&know); drop(&room); m_quiet(1); probad = 0;
  name(f, l, ".wk"); keep = m_size(f) > 0 || m_total() > 1400000UL ? (l ? 262144UL : 131072UL) + 8192 : 0; name(f, l, ".d68"); nw = m_size(f); h = nw > 0 ? m_openfile(f) : 0; if (!h || m_read(h, &n, 4) != 4) { m_closefile(h); return fail("THE FILE OF WORDS IS NOT THERE"); }
  if (!play_room()) { m_closefile(h); return fail("NOT ENOUGH MEMORY. 1 MB IS NEEDED"); }
  /* all of the leaves, where memory is plenty and the file is there or on MAGPIE2 in another drive; else the short table */
  name(f, l, ".lvs"); nl = m_size(f); if (nl != 402750 && m_total() > 402750 + 300000UL) { cat(f, "MAGPIE2:", l, ".lvs"); nl = m_size(f); } whole = nl == 402750;
  /* 16384 bytes are left alone. keep: a place for the rated players' table, held while the work space is taken */
  m68_plan(&p, n, largest(4), largest(2), whole, keep, 16384, 0); prog = 1; loaded = 0; toload = nw + p.leaves; say("", 0); t.mem[1] = 0; t.memsize[0] = p.mem[0]; t.memsize[1] = p.mem[1];
  if (p.form) { t.mem[0] = w0 = m_take(p.mem[0], kind[p.wordsb]); if (p.mem[1]) t.mem[1] = w1 = m_take(p.mem[1], kind[p.wordsb ^ 1]); leaf = m_take(p.leaves, kind[p.leavesb]); if (p.know) kn = m_take(keep, kind[p.knowb]); room = m_take(p.room, kind[p.roomb]); m_give(kn); }
  if (!w0 || (p.mem[1] && !w1) || !leaf || !room) { m_closefile(h); return fail("NOT ENOUGH MEMORY. 1 MB IS NEEDED"); }
  t.leaves = leaf; t.leavesize = nl = p.leaves; t.know = 0; t.room = room; t.roomsize = p.room; wh = h; m_piece = piece; c = m68_load(&t, n, wread); m_closefile(h); if (!c) { m_piece = 0; return fail("THE FILE OF WORDS CANNOT BE READ"); }
  if (nl != 402750) name(f, l, ".lv4"); c = m_load(f, leaf, nl); m_piece = 0; if (c != nl) return fail("THE FILE OF LEAVES CANNOT BE READ"); toload = loaded = 0; prog = 0;
  if (!m68_open(&t)) return fail("THE FILE OF WORDS IS DAMAGED"); log2("form ", t.form); log2(" room ", t.roomsize); log2(" loaded in ", m_ms(m_frames - t0)); log2(" ms, free ", m_total()); log2(" largest ", m_free()); t_str(nl == 402750 ? ", all leaves\\n" : "\\n"); return 1; }
'''+s[j:]
for a,b in (('drop(&words); drop(&kids); drop(&leaf); drop(&room); lace = 0;','drop(&w0); drop(&w1); drop(&leaf); drop(&room); lace = 0;'),):
    if s.count(a)!=1: sys.exit('amiga/src/main.c: %d times: %s'%(s.count(a),a))
    s=s.replace(a,b)
s=s.replace('static void *words, *kids, *leaf, *know, *room;','static void *leaf, *know, *room;')
a='extern void *am_exec; s32 lib(void *, s32, const s32 *); static u32 avail'; assert s.count(a)==1; s=s.replace(a,'static u32 avail')
open(R+'amiga/src/main.c','w').write(s)
ed('amiga/test/build.sh',[('E=../engine\n','E=../engine2\n')]) if open(R+'amiga/test/build.sh').read().count('E=../engine\n')==1 else print('build.sh')

# the two referees and tests: engine2, and a dictionary in memory that is no longer the file
ed('st/test/build.sh',[('E=$H/../../engine;','E=$H/../../engine2;')]); ed('st/test/games.sh',[('T=$H/../../engine/build','T=$H/../../engine2/build')]); ed('amiga/test/ref.sh',[('/../engine/build','/../engine2/build')])
ed('st/test/referee.c',[('u32 a = l32(S("tab") + (k ? 8 : 0)); for (x = 0;',"""u32 a = l32(S("tab") + (k ? 8 : 0)); if (!k) { u32 n = b[1] << 16 | b[2] << 8 | b[3], i, o = 4 + n + (n & 1), f4 = V("form68") == 4; u8 *e = calloc(1, z + 4 * n); if (f4) a = l32(S("tab") + 28);
#define NEW_(v) (((v) & 31) | ((v) & 0x60) << 1 | ((v) & 0x80) >> 2)
      if (f4) { for (i = 0; i < n; i++) { u32 c = b[o + 2 * i] << 8 | b[o + 2 * i + 1], g = i & 0xFFFF0000u, at = 0; u8 h = NEW_(b[4 + i]) & ~0x20; if (!c) h |= 0x20; else { if (b[4 + i] & 0x80) g = g + 0x10000 >= n ? 0 : g + 0x10000; at = a + 4 * (g + c); } e[4 * i] = h; e[4 * i + 1] = at >> 16; e[4 * i + 2] = at >> 8; e[4 * i + 3] = at; } z = 4 * n; }
      else { memcpy(e, b, z); e[0] |= 0x80; for (i = 0; i < n; i++) e[4 + i] = NEW_(b[4 + i]); }
      printf("the words are in form %d, %ld bytes compared, work space %u\\n", f4 ? 4 : 3, z, l32(S("tab") + 24)); b = e; } for (x = 0;""")])
