/* The machine: see nspemu.h and README.md. Every instruction is decoded once into an Op, a handler and its fields; handlers tail call one another with the cycle
   count and the flags in host registers. Cycles: pipeline costs and interlocks are worked out when an instruction is decoded (they depend on the
   instructions before it), cache misses while running. */
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "nspemu.h"
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
#define unlikely(x) __builtin_expect(!!(x), 0)
#define likely(x) __builtin_expect(!!(x), 1)
#define INL static inline __attribute__((always_inline))
typedef struct Op Op;
/* nz: N is its sign, Z that nothing below the sign is set. c, v: 0 or 1 */
#define ARGS M *m, Op *o, u64 cyc, s64 nz, u32 c, u32 v
#define PASS m, o, cyc, nz, c, v
#define FN(name) static __attribute__((preserve_none)) void name(ARGS)
typedef __attribute__((preserve_none)) void (*Fn)(ARGS);
#define TAIL __attribute__((musttail)) return
#define GO TAIL o->fn(PASS)
#define NEXT { o++; GO; }
struct Op { Fn fn; Fn body; union { Op *t; s64 gain; }; u32 lr, insn; u32 imm, x; u8 rd, rn, rm, rs, sh, cyc, fcyc, cond; };      /* cyc: all it costs here; fcyc: if its condition fails, 1 + the interlock */
#define PGBYTES 0x20000
typedef struct { u32 addr; int thumb; Op op[]; } Page;          /* each cache line is one Op that looks at the I cache, and its instructions; then one that goes to the next page */
typedef struct { u32 a; const char *name; int fn; } Sym;
typedef struct { u32 *tag; u8 *next, *st; u32 sets, ways; } Cache;      /* st: for every line of the RAM, what the cache has of it */
enum { ABSENT, FILLING, CLEAN, DIRTY };
struct M {
  u32 r[16]; u8 *mem, *dst, *ist; u32 base, size; u64 limit;
  u64 cyc; s64 nz; u32 c, v, q; Op *at; int thumb_at;
  Cache d, i; u64 bus; u32 fline; u64 ffirst; u32 fword;        /* when the RAM is free again; the line being filled: when its first word came, and which that was */
  u64 wq[4]; int wqi; u32 tlbtag[32][2]; u8 tlbmru[32];
  Page **pages[2]; EmuCfg f; u64 cpf; int stop, state, code; char why[200];
  u64 keys, idle; u32 brk; u16 fb[320 * 240]; u32 blits;
  Sym *sym; int nsym; char *strs; u32 entry;
  u64 dmiss, imiss, wmiss, wback, tmiss, dstall, istall; u32 *prof; long nprof, aprof; char out[256]; int nout;
};
static u32 pcof(const Op *o, int *th) { Page *p = (Page *)((uintptr_t)o & ~(uintptr_t)(PGBYTES - 1)); u32 i = (u32)(o - p->op), w; int n = p->thumb ? 17 : 9; w = i - i / n - 1; if (i % n == 0) w++; if (th) *th = p->thumb; return p->addr + (w << (p->thumb ? 1 : 2)); }
/* ---- the memory's time ---- */
static __attribute__((noinline)) u64 tlb(M *m, u32 off, u64 cyc) { u32 pg = off / m->f.tlb + 1, s = pg & 31; if (m->tlbtag[s][0] == pg) { m->tlbmru[s] = 0; return cyc; } if (m->tlbtag[s][1] == pg) { m->tlbmru[s] = 1; return cyc; }
  int w = m->tlbmru[s] ^= 1; m->tlbtag[s][w] = pg; m->tmiss++; u64 t = cyc > m->bus ? cyc : m->bus; t += m->f.lat * (m->f.tlb < 0x100000 ? 2 : 1); m->bus = t; return t; }
static int cinit(Cache *c, u32 kb, u32 ways, u32 lines) { c->ways = ways; c->sets = kb * 32 / ways; c->tag = calloc(kb ? kb * 32 : 1, 4); c->next = calloc(c->sets + 1, 1); c->st = mmap(0, lines, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (!kb) memset(c->st, DIRTY, lines); return kb == 0 || (c->sets && !(c->sets & (c->sets - 1))); }
/* makes room for a line, round robin; returns what was there + 1, 0 nothing */
static u32 put(Cache *c, u32 line) { u32 s = line & (c->sets - 1), w = c->next[s]; u32 *t = c->tag + s * c->ways + w, old = *t; c->next[s] = w + 1 == c->ways ? 0 : w + 1; *t = line + 1; return old; }
static __attribute__((noinline)) u64 imiss(M *m, u32 pc, u64 cyc) { u32 off = pc - m->base, line = off >> 5, old, left; u64 t; if (off >= m->size) return cyc; if (m->f.tlb) cyc = tlb(m, off, cyc); m->imiss++; if ((old = put(&m->i, line))) m->ist[old - 1] = 0; m->ist[line] = 1; t = (cyc > m->bus ? cyc : m->bus) + m->f.lat; m->bus = t + 7 * m->f.word;
  left = 7 - (off >> 2 & 7); t += left * (m->f.word - 1); m->istall += t - cyc; return t; }     /* the rest of the line runs no faster than its words come */
static __attribute__((noinline)) u64 dread(M *m, u32 off, u64 cyc) { u32 line = off >> 5, old, dirty = 0; u64 t;
  if (m->dst[line] == FILLING) { t = m->ffirst + ((off >> 2) - m->fword & 7) * m->f.word; if (cyc >= m->ffirst + 7 * m->f.word) m->dst[line] = CLEAN; else if (t > cyc) { m->dstall += t - cyc; return t; } return cyc; }
  if (m->f.tlb) cyc = tlb(m, off, cyc); if (m->fline != ~0u && m->dst[m->fline] == FILLING) m->dst[m->fline] = CLEAN; m->dmiss++; if ((old = put(&m->d, line))) { dirty = m->dst[old - 1] == DIRTY; m->dst[old - 1] = ABSENT; }
  t = (cyc > m->bus ? cyc : m->bus) + m->f.lat; m->dst[line] = FILLING; m->fline = line; m->ffirst = t; m->fword = off >> 2; m->bus = t + 7 * m->f.word; if (dirty) { m->wback++; m->bus += m->f.wr + 7 * m->f.word; } m->dstall += t - cyc; return t; }
/* a store that does not hit a dirty line; one that misses goes to the write buffer, four deep, and takes no line (read allocate) */
static __attribute__((noinline)) u64 dwrite(M *m, u32 off, u64 cyc, u32 more) { u32 line = off >> 5; u64 t; if (m->dst[line] == CLEAN) { m->dst[line] = DIRTY; return cyc; }
  if (m->dst[line] == FILLING) { t = m->ffirst + 7 * m->f.word; if (cyc < t) { m->dstall += t - cyc; cyc = t; } m->dst[line] = DIRTY; return cyc; }
  if (m->f.tlb) cyc = tlb(m, off, cyc); m->wmiss++; if (m->wq[m->wqi] > cyc) { m->dstall += m->wq[m->wqi] - cyc; cyc = m->wq[m->wqi]; } if (m->bus < cyc) m->bus = cyc; m->bus += m->f.wr + more * m->f.word; m->wq[m->wqi] = m->bus; m->wqi = (m->wqi + 1) & 3; return cyc; }
/* ---- leaving and going on ---- */
FN(leave) { m->at = o; m->cyc = cyc; m->nz = nz; m->c = c; m->v = v; }
static void bad(M *m, Op *o, const char *what, u32 a) { int th; u32 pc = pcof(o, &th), off; const char *n = emu_near(m, pc, &off); if (m->state == EMU_RUNNING) snprintf(m->why, sizeof m->why, "%s %08x at %08x (%s+%x%s)", what, a, pc, n ? n : "?", off, th ? ", Thumb" : ""); m->state = EMU_FAULT; }
FN(undef) { int th; u32 pc = pcof(o, &th); bad(m, o, "cannot run the instruction", th ? *(u16 *)(m->mem + pc - m->base) : *(u32 *)(m->mem + pc - m->base)); TAIL leave(PASS); }
static void fill(M *m, Op *o);
FN(decode) { fill(m, o); GO; }
FN(pgend);
FN(lineslow) { cyc = imiss(m, o->imm, cyc); NEXT; }
FN(lineop) { if (unlikely(!m->ist[o->x])) TAIL lineslow(PASS); NEXT; }
static Op *find(M *m, u32 pc) { int th = pc & 1; u32 off = (pc & ~1u) - m->base, i, w, n; Page **pp; if (off >= m->size || (!th && pc & 2)) return 0; pp = &m->pages[th][off >> 12];
  if (unlikely(!*pp)) { char *raw = mmap(0, 2 * PGBYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); uintptr_t a = ((uintptr_t)raw + PGBYTES - 1) & ~(uintptr_t)(PGBYTES - 1); Page *p; if (a > (uintptr_t)raw) munmap(raw, a - (uintptr_t)raw); { char *e = (char *)a + PGBYTES; if (raw + 2 * PGBYTES > e) munmap(e, raw + 2 * PGBYTES - e); }
    p = (Page *)a; p->addr = m->base + (off & ~4095u); p->thumb = th; for (i = 0, w = 0; w < 128; w++) { p->op[i].fn = lineop; p->op[i].x = ((off & ~4095u) >> 5) + w; p->op[i++].imm = p->addr + w * 32; for (n = 0; n < (th ? 16 : 8); n++) p->op[i++].fn = decode; } p->op[i].fn = pgend; p->op[i].imm = p->addr + 4096 + th; *pp = p; }
  w = (off & 4095) >> (th ? 1 : 2); return (*pp)->op + w + (w >> (th ? 4 : 3)) + 1; }
FN(pgend) { if (!o->t) { Op *t = find(m, o->imm); if (!t) { bad(m, o - 1, "ran off the end of the RAM", o->imm); TAIL leave(PASS); } o->t = t - 1; } o = o->t; GO; }
#define RETADDR 0xFFFFFFF0u     /* lr at the start: going there is exit(r0) */
static __attribute__((noinline)) Op *findj(M *m, Op *o, u32 pc) { Op *t = find(m, pc); if (t) return t; if ((pc & ~1u) == RETADDR && m->state == EMU_RUNNING) { m->state = EMU_EXIT; m->code = m->r[0]; } else bad(m, o, "jump to", pc); return 0; }
/* to a place known only now, in r[15]; the interlock counted in the target is taken back: the pipeline has refilled */
FN(ijumpslow) { u32 pc = m->r[15]; Op *t = findj(m, o, pc); if (unlikely(!t)) TAIL leave(PASS); if (unlikely(!t->cyc)) fill(m, t); cyc -= t->fcyc - 1; if (unlikely(!m->ist[(pc - m->base) >> 5])) cyc = imiss(m, pc, cyc); o = t; if (unlikely(cyc >= m->limit)) TAIL leave(PASS); GO; }
FN(ijump) { u32 pc = m->r[15], off = pc - m->base, w; Page *p; Op *t; if (unlikely(pc & 3 || off >= m->size || !(p = m->pages[0][off >> 12]) || !m->ist[off >> 5])) TAIL ijumpslow(PASS); w = (off & 4095) >> 2; t = p->op + w + (w >> 3) + 1; if (unlikely(!t->cyc)) TAIL ijumpslow(PASS); cyc -= t->fcyc - 1; o = t; if (unlikely(cyc >= m->limit)) TAIL leave(PASS); GO; }
/* to a fixed place: rs = cycles when taken, less the target's interlock */
static __attribute__((noinline)) int link_(M *m, Op *o) { Op *t = findj(m, o, o->imm); if (!t) return 0; if (!t->cyc) fill(m, t); o->t = t; o->x = (o->imm - m->base) >> 5; o->rs = o->fcyc + 2 - (t->fcyc - 1); return 1; }
FN(takeslow) { if (!o->t && !link_(m, o)) TAIL leave(PASS); cyc += o->rs; if (!m->ist[o->x]) cyc = imiss(m, o->imm, cyc); o = o->t; if (cyc >= m->limit) TAIL leave(PASS); GO; }
#define TAKE { if (unlikely(!o->t || !m->ist[o->x])) TAIL takeslow(PASS); cyc += o->rs; o = o->t; if (unlikely(cyc >= m->limit)) TAIL leave(PASS); GO; }
/* ---- conditions ---- */
#define Z_ (!((u64)nz << 1))
#define N_ (nz < 0)
#define CONDS(X) X(0, Z_) X(1, !Z_) X(2, c) X(3, !c) X(4, N_) X(5, !N_) X(6, v) X(7, !v) X(8, c && !Z_) X(9, !c || Z_) X(10, N_ == v) X(11, N_ != v) X(12, !Z_ && N_ == v) X(13, Z_ || N_ != v)
#define X(n, e) FN(if##n) { if (e) TAIL o->body(PASS); cyc += o->fcyc; NEXT; } FN(b##n) { if (e) TAKE; cyc += o->fcyc; NEXT; }
CONDS(X)
#undef X
#define X(n, e) if##n,
static const Fn iff[14] = {CONDS(X)};
#undef X
#define X(n, e) b##n,
static const Fn bcc[14] = {CONDS(X)};
#undef X
FN(b14) { TAKE; } 
/* BL, and BLX to a fixed place: the link in lr */
FN(bl) { m->r[14] = o->lr; TAKE; }
INL int holds(u32 cond, s64 nz, u32 c, u32 v) { switch (cond) {
#define X(n, e) case n: return e;
CONDS(X)
#undef X
  } return cond == 14; }
/* before an instruction that reads the pc */
FN(withpc) { int th; u32 pc = pcof(o, &th); m->r[15] = pc + (th ? 4 : 8); if (holds(o->cond, nz, c, v)) TAIL o->body(PASS); cyc += o->fcyc; NEXT; }
/* ---- data processing ---- */
enum { K_I, K_IC, K_R, K_LSL, K_LSR, K_ASR, K_ROR, K_RRX, K_RLSL, K_RLSR, K_RASR, K_RROR };
INL u32 op2(M *m, const Op *o, int k, u32 *sc) { u32 x, n; switch (k) {
  case K_I: return o->imm; case K_IC: *sc = o->imm >> 31; return o->imm; case K_R: return m->r[o->rm];
  case K_LSL: x = m->r[o->rm]; *sc = x >> (32 - o->sh) & 1; return x << o->sh;
  case K_LSR: x = m->r[o->rm]; *sc = x >> (o->sh - 1) & 1; return (u64)x >> o->sh;
  case K_ASR: x = m->r[o->rm]; *sc = x >> (o->sh - 1) & 1; return (s64)(s32)x >> o->sh;
  case K_ROR: x = m->r[o->rm]; *sc = x >> (o->sh - 1) & 1; return __builtin_rotateright32(x, o->sh);
  case K_RRX: x = m->r[o->rm]; n = *sc; *sc = x & 1; return x >> 1 | n << 31;
  case K_RLSL: x = m->r[o->rm]; n = m->r[o->rs] & 255; if (!n) return x; if (n > 32) { *sc = 0; return 0; } *sc = (u64)x << n >> 32 & 1; return (u64)x << n;
  case K_RLSR: x = m->r[o->rm]; n = m->r[o->rs] & 255; if (!n) return x; if (n > 32) { *sc = 0; return 0; } *sc = (u64)x >> (n - 1) & 1; return (u64)x >> n;
  case K_RASR: x = m->r[o->rm]; n = m->r[o->rs] & 255; if (!n) return x; if (n > 32) n = 32; *sc = (s64)(s32)x >> (n - 1) & 1; return (s64)(s32)x >> n;
  default: x = m->r[o->rm]; n = m->r[o->rs] & 255; if (!n) return x; n &= 31; x = __builtin_rotateright32(x, n); *sc = x >> 31; return x; } }
enum { AND, EOR, SUB, RSB, ADD, ADC, SBC, RSC, TST, TEQ, CMP, CMN, ORR, MOV, BIC, MVN };
INL u32 alu(int op, int s, u32 a, u32 b, u32 sc, s64 *nz, u32 *c, u32 *v) { u32 r, x; u64 t; int ar = 1;
  switch (op) { case RSB: case RSC: x = a; a = b; b = x; }
  switch (op) {
  case AND: case TST: r = a & b; ar = 0; break; case EOR: case TEQ: r = a ^ b; ar = 0; break; case ORR: r = a | b; ar = 0; break; case MOV: r = b; ar = 0; break; case BIC: r = a & ~b; ar = 0; break; case MVN: r = ~b; ar = 0; break;
  case SUB: case CMP: case RSB: r = a - b; if (s) { *c = a >= b; *v = ((a ^ b) & (a ^ r)) >> 31; } break;
  case ADD: case CMN: r = a + b; if (s) { *c = r < a; *v = ((a ^ r) & (b ^ r)) >> 31; } break;
  default: if (op != ADC) b = ~b; t = (u64)a + b + *c; r = t; if (s) { *c = t >> 32; *v = ((a ^ r) & (b ^ r)) >> 31; } }
  if (s) { *nz = (s32)r; if (!ar) *c = sc; } return r; }
#define ALU(op, s, k) FN(alu_##op##_##s##_##k) { u32 sc = c, b = op2(m, o, k, &sc), r = alu(op, s, op == MOV || op == MVN ? 0 : m->r[o->rn], b, sc, &nz, &c, &v); if (op < TST || op > CMN) m->r[o->rd] = r; cyc += o->cyc; NEXT; }
#define KINDS(X, op, s) X(op, s, K_I) X(op, s, K_IC) X(op, s, K_R) X(op, s, K_LSL) X(op, s, K_LSR) X(op, s, K_ASR) X(op, s, K_ROR) X(op, s, K_RRX) X(op, s, K_RLSL) X(op, s, K_RLSR) X(op, s, K_RASR) X(op, s, K_RROR)
#define OPS(Y) Y(AND) Y(EOR) Y(SUB) Y(RSB) Y(ADD) Y(ADC) Y(SBC) Y(RSC) Y(TST) Y(TEQ) Y(CMP) Y(CMN) Y(ORR) Y(MOV) Y(BIC) Y(MVN)
#define Y(op) KINDS(ALU, op, 0) KINDS(ALU, op, 1)
OPS(Y)
#undef Y
#define NAME(op, s, k) alu_##op##_##s##_##k,
#define Y(op) {{KINDS(NAME, op, 0)}, {KINDS(NAME, op, 1)}},
static const Fn alus[16][2][12] = {OPS(Y)};
#undef Y
/* the same into the pc: no flags (they would need a saved status register), and no change between ARM and Thumb. x: op, kind, thumb */
FN(alupc) { u32 sc = c, b = op2(m, o, o->x >> 8 & 15, &sc), r = alu(o->x & 15, 0, m->r[o->rn], b, sc, &nz, &c, &v); m->r[15] = o->x >> 16 ? r | 1 : r & ~3u; cyc += o->cyc; TAIL ijump(PASS); }
/* ---- multiplies and the rest ---- */
FN(mul) { m->r[o->rd] = m->r[o->rm] * m->r[o->rs]; cyc += o->cyc; NEXT; }
FN(mla) { m->r[o->rd] = m->r[o->rm] * m->r[o->rs] + m->r[o->rn]; cyc += o->cyc; NEXT; }
FN(muls) { nz = (s32)(m->r[o->rd] = m->r[o->rm] * m->r[o->rs]); cyc += o->cyc; NEXT; }
FN(mlas) { nz = (s32)(m->r[o->rd] = m->r[o->rm] * m->r[o->rs] + m->r[o->rn]); cyc += o->cyc; NEXT; }
/* x: bit 0 flags, 1 accumulate, 2 signed. rd high, rn low */
#define LONG(n) FN(mull##n) { u64 t = n & 4 ? (u64)((s64)(s32)m->r[o->rm] * (s32)m->r[o->rs]) : (u64)m->r[o->rm] * m->r[o->rs]; if (n & 2) t += (u64)m->r[o->rd] << 32 | m->r[o->rn]; m->r[o->rn] = t; m->r[o->rd] = t >> 32; if (n & 1) nz = (s64)((t & 1ull << 63) | (t != 0)); cyc += o->cyc; NEXT; }
LONG(0) LONG(1) LONG(2) LONG(3) LONG(4) LONG(5) LONG(6) LONG(7)
static const Fn mulls[8] = {mull0, mull1, mull2, mull3, mull4, mull5, mull6, mull7};
INL s32 half(u32 x, int top) { return top ? (s32)x >> 16 : (s16)x; }
INL u32 qadd(M *m, s64 t) { if (t != (s32)t) { m->q = 1; return t < 0 ? 0x80000000u : 0x7FFFFFFFu; } return t; }
#define HALF(xy) \
FN(smul##xy) { m->r[o->rd] = half(m->r[o->rm], xy & 1) * half(m->r[o->rs], xy & 2); cyc += o->cyc; NEXT; } \
FN(smla##xy) { s64 t = (s64)(half(m->r[o->rm], xy & 1) * half(m->r[o->rs], xy & 2)) + (s32)m->r[o->rn]; if (t != (s32)t) m->q = 1; m->r[o->rd] = t; cyc += o->cyc; NEXT; } \
FN(smlal##xy) { u64 t = (s64)(half(m->r[o->rm], xy & 1) * half(m->r[o->rs], xy & 2)); t += (u64)m->r[o->rd] << 32 | m->r[o->rn]; m->r[o->rn] = t; m->r[o->rd] = t >> 32; cyc += o->cyc; NEXT; } \
FN(smulw##xy) { m->r[o->rd] = (s64)(s32)m->r[o->rm] * half(m->r[o->rs], xy & 2) >> 16; cyc += o->cyc; NEXT; } \
FN(smlaw##xy) { s64 t = (s64)(s32)((s64)(s32)m->r[o->rm] * half(m->r[o->rs], xy & 2) >> 16) + (s32)m->r[o->rn]; if (t != (s32)t) m->q = 1; m->r[o->rd] = t; cyc += o->cyc; NEXT; }
HALF(0) HALF(1) HALF(2) HALF(3)
static const Fn halves[5][4] = {{smla0, smla1, smla2, smla3}, {smlaw0, smlaw1, smlaw2, smlaw3}, {smlal0, smlal1, smlal2, smlal3}, {smul0, smul1, smul2, smul3}, {smulw0, smulw1, smulw2, smulw3}};
FN(qadd_) { m->r[o->rd] = qadd(m, (s64)(s32)m->r[o->rm] + (s32)m->r[o->rn]); cyc += o->cyc; NEXT; }
FN(qsub_) { m->r[o->rd] = qadd(m, (s64)(s32)m->r[o->rm] - (s32)m->r[o->rn]); cyc += o->cyc; NEXT; }
FN(qdadd) { m->r[o->rd] = qadd(m, (s64)(s32)m->r[o->rm] + (s32)qadd(m, (s64)(s32)m->r[o->rn] * 2)); cyc += o->cyc; NEXT; }
FN(qdsub) { m->r[o->rd] = qadd(m, (s64)(s32)m->r[o->rm] - (s32)qadd(m, (s64)(s32)m->r[o->rn] * 2)); cyc += o->cyc; NEXT; }
FN(clz) { u32 x = m->r[o->rm]; m->r[o->rd] = x ? __builtin_clz(x) : 32; cyc += o->cyc; NEXT; }
FN(mrs) { m->r[o->rd] = (u32)N_ << 31 | (u32)Z_ << 30 | c << 29 | v << 28 | m->q << 27 | 0x10; cyc += o->cyc; NEXT; }
FN(msr) { if (o->sh) { u32 x = o->rm == 16 ? o->imm : m->r[o->rm]; nz = (s64)((u64)(x >> 31) << 63 | !(x >> 30 & 1)); c = x >> 29 & 1; v = x >> 28 & 1; m->q = x >> 27 & 1; } cyc += o->cyc; NEXT; }
FN(nop) { cyc += o->cyc; NEXT; }
FN(setimm) { m->r[o->rd] = o->imm; cyc += o->cyc; NEXT; }

/* BX and BLX of a register: imm is the link, 0 none */
FN(bx) { u32 pc = m->r[o->rm]; if (o->imm) m->r[14] = o->imm; m->r[15] = pc; cyc += o->cyc; TAIL ijump(PASS); }
/* the second half of a Thumb BL: imm offset, x the link, sh: to ARM */
FN(blsuf) { u32 pc = m->r[14] + o->imm; m->r[14] = o->x; m->r[15] = o->sh ? pc & ~3u : pc | 1; cyc += o->cyc; TAIL ijump(PASS); }
/* ---- loads and stores ---- */
#define HOST(a, al) ({ u32 off_ = (a) - m->base; unlikely(off_ >= m->size || ((a) & (al))) ? (u8 *)0 : m->mem + off_; })
FN(wild);
#define READ(a) { u32 off_ = (a) - m->base; if (unlikely(m->dst[off_ >> 5] < CLEAN)) cyc = dread(m, off_, cyc); }
#define WRITE(a, more) { u32 off_ = (a) - m->base; if (unlikely(m->dst[off_ >> 5] != DIRTY)) cyc = dwrite(m, off_, cyc, more); }
enum { LDR, LDRB, LDRH, LDRSB, LDRSH, LDRD, STR, STRB, STRH, STRD };
INL u32 shifted(M *m, const Op *o, u32 c) { u32 x = m->r[o->rm]; switch (o->x & 7) { case 0: x <<= o->sh; break; case 1: x = (u64)x >> o->sh; break; case 2: x = (s64)(s32)x >> o->sh; break; case 3: x = __builtin_rotateright32(x, o->sh); break; default: x = x >> 1 | c << 31; } return o->x & 8 ? -x : x; }
/* k: 0 imm, 1 + rm << sh, 2 any. w: 0 plain, 1 the base moves first, 2 afterwards */
#define MEM(t, k, w) FN(slow_##t##_##k##_##w) { u32 b = m->r[o->rn], n = b + (k == 0 ? o->imm : k == 1 ? m->r[o->rm] << o->sh : shifted(m, o, c)), a = w == 2 ? b : n; const u32 al = t == LDRB || t == LDRSB || t == STRB ? 0 : t == LDRH || t == LDRSH || t == STRH ? 1 : t == LDRD || t == STRD ? 7 : 3; \
  u8 *p = HOST(a, al); if (unlikely(!p)) TAIL wild(PASS); cyc += o->cyc; \
  if (t < STR) { u32 x = t == LDR || t == LDRD ? *(u32 *)p : t == LDRB ? *p : t == LDRH ? *(u16 *)p : t == LDRSB ? (u32)*(s8 *)p : (u32)*(s16 *)p; READ(a); if (w) m->r[o->rn] = n; m->r[o->rd] = x; if (t == LDRD) m->r[o->rd + 1] = ((u32 *)p)[1]; } \
  else { u32 x = m->r[o->rd]; if (t == STR || t == STRD) *(u32 *)p = x; else if (t == STRH) *(u16 *)p = x; else *p = x; if (t == STRD) ((u32 *)p)[1] = m->r[o->rd + 1]; WRITE(a, t == STRD); if (w) m->r[o->rn] = n; } NEXT; } \
FN(mem_##t##_##k##_##w) { u32 b = m->r[o->rn], n = b + (k == 0 ? o->imm : k == 1 ? m->r[o->rm] << o->sh : shifted(m, o, c)), a = w == 2 ? b : n, off = a - m->base; const u32 al = t == LDRB || t == LDRSB || t == STRB ? 0 : t == LDRH || t == LDRSH || t == STRH ? 1 : t == LDRD || t == STRD ? 7 : 3; \
  if (unlikely(off >= m->size || a & al || (t < STR ? m->dst[off >> 5] < CLEAN : m->dst[off >> 5] != DIRTY))) TAIL slow_##t##_##k##_##w(PASS); { u8 *p = m->mem + off; cyc += o->cyc; \
  if (t < STR) { u32 x = t == LDR || t == LDRD ? *(u32 *)p : t == LDRB ? *p : t == LDRH ? *(u16 *)p : t == LDRSB ? (u32)*(s8 *)p : (u32)*(s16 *)p, y = t == LDRD ? ((u32 *)p)[1] : 0; if (w) m->r[o->rn] = n; m->r[o->rd] = x; if (t == LDRD) m->r[o->rd + 1] = y; } \
  else { u32 x = m->r[o->rd]; if (t == STR || t == STRD) *(u32 *)p = x; else if (t == STRH) *(u16 *)p = x; else *p = x; if (t == STRD) ((u32 *)p)[1] = m->r[o->rd + 1]; if (w) m->r[o->rn] = n; } } NEXT; }
FN(wild) { bad(m, o, "misaligned or wild load or store by", o->insn); TAIL leave(PASS); }
#define MODES(X, t) X(t, 0, 0) X(t, 0, 1) X(t, 0, 2) X(t, 1, 0) X(t, 1, 1) X(t, 1, 2) X(t, 2, 0) X(t, 2, 1) X(t, 2, 2)
#define TYPES(Y) Y(LDR) Y(LDRB) Y(LDRH) Y(LDRSB) Y(LDRSH) Y(LDRD) Y(STR) Y(STRB) Y(STRH) Y(STRD)
#define Y(t) MODES(MEM, t)
TYPES(Y)
#undef Y
#define MNAME(t, k, w) mem_##t##_##k##_##w,
#define Y(t) {MODES(MNAME, t)},
static const Fn mems[10][9] = {TYPES(Y)};
#undef Y
FN(ldrabsslow) { u8 *p = HOST(o->imm, 3); if (unlikely(!p)) TAIL wild(PASS); m->r[o->rd] = *(u32 *)p; cyc += o->cyc; READ(o->imm); NEXT; }
FN(ldrabs) { u32 off = o->imm - m->base; if (unlikely(off >= m->size || m->dst[off >> 5] < CLEAN)) TAIL ldrabsslow(PASS); m->r[o->rd] = *(u32 *)(m->mem + off); cyc += o->cyc; NEXT; }
/* LDR pc: rs = kind << 2 | w */
FN(ldrpc) { u32 k = o->rs >> 2, w = o->rs & 3, b = m->r[o->rn], n = b + (k == 0 ? o->imm : shifted(m, o, c)), a = w == 2 ? b : n; u8 *p = HOST(a, 3); if (unlikely(!p)) TAIL wild(PASS); cyc += o->cyc; READ(a); if (w) m->r[o->rn] = n; m->r[15] = *(u32 *)p; TAIL ijump(PASS); }
/* LDM and STM: imm the list, x the first address less the base, gain what the base gains, 0 if it stays */
#define LISTED u32 l = o->imm, b = m->r[o->rn], a = b + o->x, n = __builtin_popcount(l); u8 *p = HOST(a, 3); if (unlikely(!p || a - m->base + n * 4 > m->size)) TAIL wild(PASS); cyc += o->cyc;
FN(ldm) { LISTED if (o->gain) m->r[o->rn] = b + o->gain; for (; l; l &= l - 1, p += 4, a += 4) { m->r[__builtin_ctz(l)] = *(u32 *)p; READ(a); } NEXT; }
FN(ldmpc) { LISTED if (o->gain) m->r[o->rn] = b + o->gain; for (; l; l &= l - 1, p += 4, a += 4) { m->r[__builtin_ctz(l)] = *(u32 *)p; READ(a); } TAIL ijump(PASS); }
FN(stm) { LISTED for (; l; l &= l - 1, p += 4) *(u32 *)p = m->r[__builtin_ctz(l)]; for (; n; ) { u32 k = 8 - (a >> 2 & 7); if (k > n) k = n; WRITE(a, k - 1); a += k * 4; n -= k; } if (o->gain) m->r[o->rn] = b + o->gain; NEXT; }
FN(swp) { u32 a = m->r[o->rn], x; u8 *p = HOST(a, 3); if (unlikely(!p)) TAIL wild(PASS); x = *(u32 *)p; cyc += o->cyc; READ(a); *(u32 *)p = m->r[o->rm]; WRITE(a, 0); m->r[o->rd] = x; NEXT; }
FN(swpb) { u32 a = m->r[o->rn], x; u8 *p = HOST(a, 0); if (unlikely(!p)) TAIL wild(PASS); x = *p; cyc += o->cyc; READ(a); *p = m->r[o->rm]; WRITE(a, 0); m->r[o->rd] = x; NEXT; }
static void svc(M *m, Op *o, u32 n);
FN(svc_) { m->cyc = cyc + o->cyc; svc(m, o, o->imm); cyc = m->cyc; if (unlikely(m->state)) TAIL leave(PASS); o++; if (cyc >= m->limit || m->stop) TAIL leave(PASS); GO; }
/* ---- decoding ---- */
/* a Thumb instruction as the ARM one that does the same; special: 1 LDR from the pc, 2 ADD to the pc (rounded down to a word), 3 and 4 the halves of BL, 5 the second half of BLX, 6 undefined */
static u32 t2a(u32 h, int *sp) { u32 d = h & 7, s = h >> 3 & 7, n = h >> 6 & 7, i5 = h >> 6 & 31, d8 = h >> 8 & 7, i8 = h & 255, A = 0xE0000000u; *sp = 0;
  switch (h >> 12) {
  case 0: case 1: if ((h >> 11 & 3) == 3) return A | (h >> 10 & 1) << 25 | (h >> 9 & 1 ? 0x500000 : 0x900000) | s << 16 | d << 12 | n; return A | 0x1B00000 | d << 12 | i5 << 7 | (h >> 11 & 3) << 5 | s;
  case 2: return A | (h & 0x800 ? 0x3500000 | d8 << 16 : 0x3B00000 | d8 << 12) | i8;
  case 3: return A | (h & 0x800 ? 0x2500000 : 0x2900000) | d8 << 16 | d8 << 12 | i8;
  case 4: if (h & 0x800) { *sp = 1; return A | 0x59F0000 | d8 << 12 | i8 << 2; }
    if (h & 0x400) { u32 D = d | (h >> 4 & 8), S = h >> 3 & 15; switch (h >> 8 & 3) { case 0: return A | 0x800000 | D << 16 | D << 12 | S; case 1: return A | 0x1500000 | D << 16 | S; case 2: return A | 0x1A00000 | D << 12 | S; default: if (h & 7) break; return A | (h & 128 ? 0x12FFF30 : 0x12FFF10) | S; } break; }
    switch (h >> 6 & 15) { case 0: return A | 0x100000 | d << 16 | d << 12 | s; case 1: return A | 0x300000 | d << 16 | d << 12 | s; case 2: return A | 0x1B00010 | d << 12 | s << 8 | d; case 3: return A | 0x1B00030 | d << 12 | s << 8 | d; case 4: return A | 0x1B00050 | d << 12 | s << 8 | d;
      case 5: return A | 0xB00000 | d << 16 | d << 12 | s; case 6: return A | 0xD00000 | d << 16 | d << 12 | s; case 7: return A | 0x1B00070 | d << 12 | s << 8 | d; case 8: return A | 0x1100000 | d << 16 | s; case 9: return A | 0x2700000 | s << 16 | d << 12;
      case 10: return A | 0x1500000 | d << 16 | s; case 11: return A | 0x1700000 | d << 16 | s; case 12: return A | 0x1900000 | d << 16 | d << 12 | s; case 13: return A | 0x100090 | d << 16 | d << 8 | s; case 14: return A | 0x1D00000 | d << 16 | d << 12 | s; default: return A | 0x1F00000 | d << 12 | s; }
  case 5: { static const u32 k[8] = {0x7800000, 0x18000B0, 0x7C00000, 0x19000D0, 0x7900000, 0x19000B0, 0x7D00000, 0x19000F0}; return A | k[h >> 9 & 7] | s << 16 | d << 12 | n; }
  case 6: return A | (h & 0x800 ? 0x5900000 : 0x5800000) | s << 16 | d << 12 | i5 << 2; case 7: return A | (h & 0x800 ? 0x5D00000 : 0x5C00000) | s << 16 | d << 12 | i5;
  case 8: return A | (h & 0x800 ? 0x1D000B0 : 0x1C000B0) | s << 16 | d << 12 | (i5 >> 3) << 8 | (i5 << 1 & 15); case 9: return A | (h & 0x800 ? 0x59D0000 : 0x58D0000) | d8 << 12 | i8 << 2;
  case 10: if (!(h & 0x800)) *sp = 2; return A | (h & 0x800 ? 0x28D0F00 : 0x28F0F00) | d8 << 12 | i8;
  case 11: if ((h & 0xF00) == 0) return A | (h & 128 ? 0x24DDF00 : 0x28DDF00) | (h & 127); if ((h & 0xE00) == 0x400) return A | 0x92D0000 | i8 | (h & 256) << 6; if ((h & 0xE00) == 0xC00) return A | 0x8BD0000 | i8 | (h & 256) << 7; if ((h & 0xF00) == 0xE00) return A | 0x1200070; break;
  case 12: return A | (h & 0x800 ? 0x8900000 | (h >> d8 & 1 ? 0 : 1u << 21) : 0x8A00000) | d8 << 16 | i8;
  case 13: if ((h >> 8 & 15) == 15) return A | 0xF000000 | i8; if ((h >> 8 & 15) == 14) break; return (h >> 8 & 15) << 28 | 0xA000000 | ((s32)(s8)i8 & 0xFFFFFF);
  case 14: if (h & 0x800) { if (h & 1) break; *sp = 5; return A | 0xA000000; } return A | 0xA000000 | ((s32)(h << 21) >> 21 & 0xFFFFFF); default: *sp = h & 0x800 ? 4 : 3; return A | 0xA000000; }
  *sp = 6; return 0; }
/* what an instruction reads and gives late, for the interlocks. late1: a cycle after it is done, late2: two; acc: read only to be added (a multiply hands it on in time) */
typedef struct { u32 reads, acc, late1, late2; int cyc, mul, gone; } Pipe;
static Pipe pipe_(u32 w, int sp) { Pipe p = {0, 0, 0, 0, 1, 0, 0}; u32 n = 1u << (w >> 16 & 15), d = 1u << (w >> 12 & 15), s = 1u << (w >> 8 & 15), m = 1u << (w & 15), k = w >> 25 & 7;
  if (sp >= 3) { if (sp == 4 || sp == 5) p.reads = 1 << 14, p.gone = 1, p.cyc = 3; return p; }
  if (w >> 28 == 15) { if (k == 5) p.cyc = 3, p.gone = 1; else p.reads = n; return p; }
  if (k == 0 && (w & 0x90) == 0x90) {                                                                          /* multiplies, halfwords, doublewords, swap */
    if (!(w & 0x60)) { p.reads = m | s; if (w & 1 << 24) { p.reads = m | n; p.cyc = 2; p.late1 = d; if (w & 1 << 22) { p.late1 = 0; p.late2 = d; } return p; } p.mul = 1;
      if (w & 1 << 23) { if (w & 1 << 21) p.acc = n | d; p.cyc = 3; p.late1 = n | d; } else { if (w & 1 << 21) p.acc = d; p.cyc = 2; p.late1 = n; } if (w & 1 << 20) { p.cyc += 2; p.late1 = 0; } return p; }
    p.reads = n | (w & 1 << 22 ? 0 : m); if (w & 1 << 20) p.late2 = d; else if ((w & 0x60) == 0x20) p.reads |= d; else { p.cyc = 2; if (w & 0x20) p.reads |= d | d << 1; else p.late1 = d << 1; } return p; }
  if (k == 0 && (w & 0x1900000) == 0x1000000) {                                                                /* the odd ones */
    if ((w & 0xF0) == 0) { if (w & 1 << 21) p.reads = m, p.cyc = w >> 16 & 7 ? 3 : 1; else p.cyc = 2; return p; }
    if ((w & 0xD0) == 0x10) { p.reads = m; if ((w >> 20 & 7) != 6) p.cyc = 3, p.gone = 1; return p; }
    if ((w & 0xF0) == 0x50) { p.reads = m | n; p.late1 = d; return p; }
    if (w & 0x80) { u32 t = w >> 21 & 3; p.reads = m | s; p.mul = 1; p.late1 = n; if (t == 0 || (t == 1 && !(w & 0x20))) p.acc = d; if (t == 2) { p.acc = n | d; p.late1 = n | d; p.cyc = 2; } return p; } return p; }
  if (k <= 1) { u32 op = w >> 21 & 15; if (op != MOV && op != MVN) p.reads = n; if (!k) { p.reads |= m; if (w & 0x10) p.reads |= s, p.cyc = 2; } if ((op & 12) != 8 && d == 1 << 15) p.cyc += 2, p.gone = 1; return p; }
  if (k == 2 || k == 3) { p.reads = n; if (k == 3) { p.reads |= m; if (w & 0xFE0) p.cyc = 2; } if (w & 1 << 20) { if (d == 1 << 15) p.cyc = 5, p.gone = 1; else if (w & 1 << 22) p.late2 = d; else p.late1 = d; } else p.reads |= d; return p; }
  if (k == 4) { u32 l = w & 0xFFFF; p.reads = n; p.cyc = __builtin_popcount(l); if (p.cyc < 2) p.cyc = 2; if (w & 1 << 20) { if (l >> 15) p.cyc += 4, p.gone = 1; else if (l) p.late1 = 1u << (31 - __builtin_clz(l)); } else p.reads |= l; return p; }
  if (k == 5) { p.cyc = 1; p.gone = w >> 28 == 14; return p; } if (w >> 24 == 0xEF) p.cyc = 3, p.gone = 0; return p; }
static int word_at(M *m, u32 a, int th, u32 *w, int *sp) { u32 off = a - m->base; if (off >= m->size) return 0; if (th) *w = t2a(*(u16 *)(m->mem + off), sp); else *w = *(u32 *)(m->mem + off), *sp = 0; return 1; }
static void fill(M *m, Op *o) { int th, sp, stall = 0, z, pcread = 0; u32 pc = pcof(o, &th), w, x, k, cond; Fn f = undef; Pipe p, a, b; z = th ? 2 : 4; word_at(m, pc, th, &w, &sp); p = pipe_(w, sp);
#define LATE(P) (P.late2 & (p.reads | p.acc) ? 2 : P.late1 & (p.reads | (P.mul && p.mul ? 0 : p.acc)) ? 1 : 0)
  { int s1, s2; if (word_at(m, pc - z, th, &x, &s1) && !(a = pipe_(x, s1)).gone) { stall = LATE(a); if (word_at(m, pc - 2 * z, th, &x, &s2)) { b = pipe_(x, s2); if (!b.gone && b.late2 & (p.reads | p.acc) && 2 - a.cyc > stall) stall = 2 - a.cyc; } } }
  cond = w >> 28; o->cond = cond; o->insn = w; o->cyc = p.cyc + stall; o->fcyc = 1 + stall; o->rn = w >> 16 & 15; o->rd = w >> 12 & 15; o->rs = w >> 8 & 15; o->rm = w & 15; o->sh = 0; o->t = 0; o->imm = o->x = 0; k = w >> 25 & 7;
#define PCAT (pc + (th ? 4 : 8))
  if (sp == 6) goto done;
  if (sp == 1) { o->imm = (PCAT & ~3u) + (w & 0xFFF); f = ldrabs; goto done; } if (sp == 2) { o->imm = (PCAT & ~3u) + ((w & 255) << 2); f = setimm; goto done; }
  if (sp >= 3) { u32 h = *(u16 *)(m->mem + pc - m->base) & 0x7FF; if (sp == 3) { o->rd = 14; o->imm = pc + 4 + ((s32)(h << 21) >> 9); f = setimm; } else { o->imm = h << 1; o->x = (pc + 2) | 1; o->sh = sp == 5; f = blsuf; } goto done; }
  if (cond == 15) { if (k == 5) { o->imm = (PCAT + ((s32)(w << 8) >> 6) + (w >> 23 & 2)) | 1; o->lr = pc + 4; o->fn = bl; o->cond = 14; return; } if ((w & 0xD70F000) == 0x550F000) { o->cond = 14; o->fn = nop; return; } goto done; }
  if (k == 0 && (w & 0x90) == 0x90) { u32 u = w >> 5 & 3;
    if (!u) { if (w & 1 << 24) { if ((w & 0xFB00FF0) != 0x1000090 || o->rd == 15 || o->rm == 15 || o->rn == 15) goto done; f = w & 1 << 22 ? swpb : swp; goto done; }
      if (w & 1 << 23) { o->rd = w >> 16 & 15; o->rn = w >> 12 & 15; if (o->rd == 15 || o->rn == 15 || o->rm == 15 || o->rs == 15 || o->rd == o->rn) goto done; f = mulls[(w >> 20 & 1) | (w >> 20 & 2) | (w >> 20 & 4)]; goto done; }
      if (w & 1 << 22) goto done; o->rd = w >> 16 & 15; o->rn = w >> 12 & 15; if (o->rd == 15 || o->rm == 15 || o->rs == 15 || (w & 1 << 21 && o->rn == 15)) goto done; f = w & 1 << 21 ? w & 1 << 20 ? mlas : mla : w & 1 << 20 ? muls : mul; goto done; }
    { u32 t = w & 1 << 20 ? u == 1 ? LDRH : u == 2 ? LDRSB : LDRSH : u == 1 ? STRH : u == 2 ? LDRD : STRD, i = w >> 22 & 1, wb = !(w & 1 << 24) ? 2 : w >> 21 & 1; if (o->rd == 15 || ((t == LDRD || t == STRD) && (o->rd & 1 || o->rd == 14))) goto done; if (wb && o->rn == 15) goto done; if (!i && o->rm == 15) goto done; if (wb == 2 && w & 1 << 21) goto done;
      pcread = o->rn == 15; if (i) { o->imm = (w >> 4 & 0xF0) | (w & 15); if (!(w & 1 << 23)) o->imm = -o->imm; f = mems[t][wb]; } else { o->x = w & 1 << 23 ? 0 : 8; f = mems[t][(o->x ? 6 : 3) + wb]; } goto done; } }
  if (k == 0 && (w & 0x1900000) == 0x1000000) { u32 q = w >> 21 & 3;
    switch (w >> 4 & 15) {
    case 0: if (q & 1) { if (q == 3 || o->rm == 15) goto done; o->sh = w >> 19 & 1; f = msr; } else { if (q == 2 || o->rd == 15) goto done; f = mrs; } break;
    case 1: if (q == 1) { pcread = o->rm == 15; f = bx; } else if (q == 3 && o->rd != 15 && o->rm != 15) f = clz; break;
    case 3: if (q == 1 && o->rm != 15) { o->imm = (pc + (th ? 2 : 4)) | th; f = bx; } break;
    case 5: if (o->rd == 15 || o->rn == 15 || o->rm == 15) break; f = q == 0 ? qadd_ : q == 1 ? qsub_ : q == 2 ? qdadd : qdsub; break;
    case 8: case 10: case 12: case 14: { u32 xy = w >> 5 & 3; o->rd = w >> 16 & 15; o->rn = w >> 12 & 15; if (o->rd == 15 || o->rm == 15 || o->rs == 15) break; if (q != 3 && !(q == 1 && xy & 1) && o->rn == 15) break; if (q == 1) f = halves[xy & 1 ? 4 : 1][xy & 2]; else f = halves[q][xy]; } }
    goto done; }
  if (k <= 1) { u32 op = w >> 21 & 15, s = w >> 20 & 1, kind, ty = w >> 5 & 3, n = w >> 7 & 31, tst = (op & 12) == 8, one = op == MOV || op == MVN; if (tst && !s) { if (k == 1 && (w & 0xFB0F000) == 0x320F000) { o->rm = 16; o->imm = __builtin_rotateright32(w & 255, w >> 7 & 30); o->sh = w >> 19 & 1; f = msr; } goto done; }
    if (k == 1) { u32 r = w >> 7 & 30; o->imm = __builtin_rotateright32(w & 255, r); kind = r ? K_IC : K_I; }
    else if (w & 16) { kind = K_RLSL + ty; if (o->rm == 15 || o->rs == 15 || (!one && o->rn == 15) || (!tst && o->rd == 15)) goto done; }
    else { o->sh = n; kind = ty == 0 ? n ? K_LSL : K_R : ty == 3 ? n ? K_ROR : K_RRX : K_LSL + ty; if (!n && (ty == 1 || ty == 2)) o->sh = 32; if (o->rm == 15) pcread = 1; }
    if (!one && o->rn == 15) pcread = 1; if (k == 1 && !s && pcread && (op == ADD || op == SUB) && o->rd != 15) { o->imm = PCAT + (op == ADD ? o->imm : -o->imm); pcread = 0; f = setimm; goto done; }
    if (o->rd == 15 && !tst) { if (s) goto done; o->x = op | kind << 8 | th << 16; f = alupc; goto done; }
    f = alus[op][s][kind]; goto done; }
  if (k == 2 || k == 3) { u32 t = (w & 1 << 20 ? LDR : STR) + (w >> 22 & 1), wb = !(w & 1 << 24) ? 2 : w >> 21 & 1, kind = 0; if (k == 3 && w & 16) goto done; if ((wb && (o->rn == 15 || o->rn == o->rd)) || (o->rd == 15 && t != LDR)) goto done;
    if (k == 2) { o->imm = w & 0xFFF; if (!(w & 1 << 23)) o->imm = -o->imm; } else { u32 ty = w >> 5 & 3, n = w >> 7 & 31; if (o->rm == 15) goto done; o->sh = n; if (!n && (ty == 1 || ty == 2)) o->sh = 32; o->x = (ty == 3 && !n ? 4 : ty) | (w & 1 << 23 ? 0 : 8); kind = o->x ? 2 : 1; }
    if (o->rn == 15 && !kind && t == LDR && o->rd != 15) { o->imm += PCAT; f = ldrabs; goto done; } pcread = o->rn == 15; if (o->rd == 15) { o->rs = kind << 2 | wb; f = ldrpc; } else f = mems[t][kind * 3 + wb]; goto done; }
  if (k == 4) { u32 n = __builtin_popcount(w & 0xFFFF) * 4, up = w >> 23 & 1, pre = w >> 24 & 1, l = w & 0xFFFF; if (w & 1 << 22 || !l || o->rn == 15) goto done; if (!(w & 1 << 20) && l >> 15) goto done; o->imm = l; o->x = up ? pre ? 4 : 0 : pre ? -n : 4 - n; if (w & 1 << 21) o->gain = up ? (s32)n : -(s32)n; f = w & 1 << 20 ? l >> 15 ? ldmpc : ldm : stm; goto done; }
  if (k == 5) { o->imm = (PCAT + ((s32)(w << 8) >> (th ? 7 : 6))) | th; o->lr = pc + 4; if (!(w & 1 << 24)) { o->fn = cond == 14 ? b14 : bcc[cond]; return; } if (cond == 14) { o->fn = bl; return; } f = bl; goto done; }
  if ((w >> 24 & 15) == 15) { o->imm = w & 0xFFFFFF; f = svc_; }
done: o->body = f; if (f == undef) o->cyc = o->fcyc; o->fn = pcread ? withpc : cond == 14 || f == undef ? f : iff[cond]; }
/* ---- the hooks: numbers and arguments in README.md ---- */
static void flushout(M *m) { if (m->nout && !m->f.quiet) { fwrite(m->out, 1, m->nout, stdout); fflush(stdout); } m->nout = 0; }
static void outc(M *m, int c) { m->out[m->nout++] = c; if (c == '\n' || m->nout == sizeof m->out) flushout(m); }
void *emu_at(M *m, u32 a, u32 n) { u32 off = a - m->base; return off < m->size && n <= m->size - off ? m->mem + off : 0; }
static FILE *openf(M *m, u32 a, const char *how) { char name[600]; const char *q = emu_at(m, a, 1); size_t n; if (!q || !m->f.dir) return 0; n = strnlen(q, m->base + m->size - a); if (!n || n > 200 || memchr(q, '/', n) || q[0] == '.') return 0; if ((size_t)snprintf(name, sizeof name, "%s/%.*s", m->f.dir, (int)n, q) >= sizeof name) return 0; return fopen(name, how); }
/* the program's code has changed: decode it again */
static void redecode(M *m) { int th; u32 i; for (th = 0; th < 2; th++) for (i = 0; i < m->size >> 12; i++) if (m->pages[th][i]) { munmap(m->pages[th][i], PGBYTES); m->pages[th][i] = 0; } }
static void blit(M *m, u32 a) { u32 off = a - m->base, i, n; const EmuCfg *f = &m->f; memcpy(m->fb, m->mem + off, sizeof m->fb); m->blits++; if (!f->blit) return;
  for (i = 0; i < sizeof m->fb; i += 32) { if (m->dst[(off + i) >> 5] < CLEAN) m->cyc = dread(m, off + i, m->cyc); if (f->blit == 1) { m->cyc += 18; if (m->bus < m->cyc) m->bus = m->cyc; else m->cyc = m->bus; m->bus += f->wr + 7 * f->word; } else for (n = 0; n < 16; n++) { m->cyc += 4; if (m->bus < m->cyc) m->bus = m->cyc; else m->cyc = m->bus; m->bus += f->wr; } } }
static void svc(M *m, Op *o, u32 n) { u32 *r = m->r; const EmuCfg *f = &m->f; void *p; u64 t; m->cyc += f->svc;
  switch (n) {
  case 0: m->state = EMU_EXIT; m->code = r[0]; break;
  case 1: outc(m, r[0] & 255); break;
  case 2: p = emu_at(m, r[0], r[1]); if (!p) goto wrong; for (u32 i = 0; i < r[1]; i++) outc(m, ((u8 *)p)[i]); break;
  case 3: t = m->cyc / m->cpf + 1; m->idle += t * m->cpf - m->cyc; m->cyc = t * m->cpf; r[0] = t; break;
  case 4: r[0] = m->keys; r[1] = m->keys >> 32; break;
  case 5: r[0] = m->cyc / m->cpf; break;
  case 6: r[0] = (u64)((__uint128_t)m->cyc * 32768 / (f->mhz * 1000000ull)); break;
  case 7: r[0] = m->cyc; r[1] = m->cyc >> 32; break;
  case 8: if (r[0] & 1 || !emu_at(m, r[0], sizeof m->fb)) goto wrong; blit(m, r[0]); break;
  case 9: case 10: case 11: { FILE *h; long z; u32 got; if (n == 11 && !f->writable) { r[0] = -1; break; } h = openf(m, r[0], n == 11 ? "wb" : "rb"); if (!h) { r[0] = -1; break; }
      if (n == 9) { fseek(h, 0, SEEK_END); r[0] = ftell(h); fclose(h); break; } p = emu_at(m, r[1], r[2]); if (!p) { fclose(h); goto wrong; }
      if (n == 10) { z = r[3]; got = fseek(h, z, SEEK_SET) ? 0 : fread(p, 1, r[2], h); } else got = fwrite(p, 1, r[2], h); fclose(h); r[0] = got; m->cyc += (u64)got * f->disk; break; }
  case 12: { u32 i; u64 w = 0; for (i = 0; i < m->size >> 5; i++) { if (f->dkb && m->dst[i] == DIRTY) w++; } if (f->dkb) { memset(m->d.tag, 0, f->dkb * 128); memset(m->dst, 0, m->size >> 5); } if (f->ikb) { memset(m->i.tag, 0, f->ikb * 128); memset(m->ist, 0, m->size >> 5); } m->cyc += w * (f->wr + 7 * f->word); m->stop = 1; break; }
  case 13: t = m->cyc + (u64)r[0] * f->mhz; m->idle += t - m->cyc; m->cyc = t; break;
  default: wrong: bad(m, o, "wrong arguments, or no such hook: SVC", n); } }
/* ---- the outside ---- */
void emu_defaults(EmuCfg *c) { memset(c, 0, sizeof *c); c->base = 0x10000000; c->size = 64 << 20; c->mhz = 396; c->hz = 60; c->ikb = 16; c->dkb = 8; c->ways = 4; c->lat = 40; c->word = 4; c->wr = 20; c->svc = 100; c->disk = 100; c->blit = 2; }
static void *big(size_t n) { void *p = mmap(0, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); return p == MAP_FAILED ? 0 : p; }
M *emu_new(const EmuCfg *c) { M *m; if (!c->mhz || !c->hz || !c->word || c->size < 1 << 16 || c->size & 0xFFFFF || c->base & 0xFFFFF || (u64)c->base + c->size > 0xFFF00000u || c->ways < 1 || c->ways > 64 || (c->tlb && (c->tlb < 1024 || c->tlb & (c->tlb - 1)))) return 0;
  m = calloc(1, sizeof *m); m->f = *c; m->base = c->base; m->size = c->size; m->mem = big(m->size + 64); m->cpf = c->mhz * 1000000ull / c->hz; m->pages[0] = calloc(m->size >> 12, sizeof(Page *)); m->pages[1] = calloc(m->size >> 12, sizeof(Page *)); m->fline = ~0u;
  if (!m->mem || !cinit(&m->d, c->dkb, c->ways, m->size >> 5) || !cinit(&m->i, c->ikb, c->ways, m->size >> 5)) { emu_free(m); return 0; } m->dst = m->d.st; m->ist = m->i.st; if (c->pc_every) { m->aprof = 1 << 16; m->prof = malloc(m->aprof * 4); } return m; }
void emu_free(M *m) { if (!m) return; if (m->pages[0] && m->pages[1]) redecode(m); if (m->mem) munmap(m->mem, m->size + 64); if (m->dst) munmap(m->dst, m->size >> 5); if (m->ist) munmap(m->ist, m->size >> 5); free(m->d.tag); free(m->d.next); free(m->i.tag); free(m->i.next); free(m->pages[0]); free(m->pages[1]); free(m->sym); free(m->strs); free(m->prof); free(m); }
static int bysym(const void *a, const void *b) { const Sym *x = a, *y = b; return x->a < y->a ? -1 : x->a > y->a; }
static u32 g4(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; } static u32 g2(const u8 *p) { return p[0] | p[1] << 8; }
int emu_load(M *m, const char *file) { FILE *h = fopen(file, "rb"); long z; u8 *b; u32 i, n, off, top = m->base; int ok = 0; if (!h) { snprintf(m->why, sizeof m->why, "cannot open %s", file); return 1; } fseek(h, 0, SEEK_END); z = ftell(h); rewind(h); b = malloc(z + 1); z = fread(b, 1, z, h); fclose(h);
  snprintf(m->why, sizeof m->why, "%s is no ARM executable that fits this RAM", file);
#define IN(o, n) ((u64)(o) + (n) <= (u64)z)
  if (z < 52 || memcmp(b, "\177ELF\1\1", 6) || g2(b + 18) != 40 || g2(b + 16) != 2) goto out; m->entry = g4(b + 24);
  off = g4(b + 28); n = g2(b + 44); for (i = 0; i < n; i++, off += g2(b + 42)) { u8 *q = b + off; void *to; if (!IN(off, 32)) goto out; if (g4(q) != 1 || !g4(q + 20)) continue; to = emu_at(m, g4(q + 8), g4(q + 20)); if (!to || !IN(g4(q + 4), g4(q + 16)) || g4(q + 16) > g4(q + 20)) goto out; memcpy(to, b + g4(q + 4), g4(q + 16)); memset((u8 *)to + g4(q + 16), 0, g4(q + 20) - g4(q + 16)); if (g4(q + 8) + g4(q + 20) > top) top = g4(q + 8) + g4(q + 20); }
  off = g4(b + 32); n = g2(b + 48); for (i = 0; i < n; i++) { u8 *q = b + off + i * 40, *s; u32 k, j, so, sz; if (!IN(off + i * 40, 40)) break; if (g4(q + 4) != 2 || g4(q + 24) >= n) continue; s = b + off + g4(q + 24) * 40; so = g4(s + 16); sz = g4(s + 20); k = g4(q + 20) / 16; if (!IN(so, sz) || !sz || !IN(g4(q + 16), k * 16)) continue; m->strs = malloc(sz + 1); memcpy(m->strs, b + so, sz); m->strs[sz] = 0; m->sym = malloc((k + 1) * sizeof(Sym));
    for (j = 0; j < k; j++) { u8 *e = b + g4(q + 16) + j * 16; u32 ty = e[12] & 15; const char *nm = m->strs + (g4(e) < sz ? g4(e) : sz); if (ty > 2 || !g2(e + 14) || !*nm || *nm == '$') continue; m->sym[m->nsym++] = (Sym){ty == 2 ? g4(e + 4) & ~1u : g4(e + 4), nm, ty == 2}; } qsort(m->sym, m->nsym, sizeof(Sym), bysym); break; }
  memset(m->r, 0, sizeof m->r); m->brk = top + 7 & ~7u; m->r[0] = m->brk; m->r[1] = m->base + m->size - 0x100000; m->r[13] = m->base + m->size; m->r[14] = RETADDR; m->at = find(m, m->entry); if (!m->at) goto out; m->state = EMU_RUNNING; m->nz = 1; *m->why = 0; ok = 1;
out: free(b); return !ok; }
int emu_until(M *m, u64 stop) { while (m->state == EMU_RUNNING && m->cyc < stop) { m->limit = stop; if (m->f.pc_every && m->cyc + m->f.pc_every < stop) m->limit = m->cyc + m->f.pc_every; m->at->fn(m, m->at, m->cyc, m->nz, m->c, m->v);
    if (m->stop) { int th; u32 pc = pcof(m->at, &th); m->stop = 0; redecode(m); m->at = find(m, pc | th); if (!m->at) { m->state = EMU_FAULT; break; } }
    if (m->prof && m->state == EMU_RUNNING) { if (m->nprof == m->aprof) m->prof = realloc(m->prof, (m->aprof *= 2) * 4); m->prof[m->nprof++] = pcof(m->at, 0); } }
  if (m->state != EMU_RUNNING) flushout(m); return m->state; }
int emu_frames(M *m, int n) { return n < 1 ? m->state : emu_until(m, (m->cyc / m->cpf + n) * m->cpf); }
void emu_keys(M *m, u64 k) { m->keys = k; } u64 emu_cycles(const M *m) { return m->cyc; } u64 emu_idle(const M *m) { return m->idle; } long emu_frame(const M *m) { return m->cyc / m->cpf; } u32 emu_blits(const M *m) { return m->blits; } u32 emu_pc(M *m) { return pcof(m->at, 0); } u32 emu_reg(const M *m, int i) { return m->r[i & 15]; }
int emu_state(const M *m) { return m->state; } int emu_code(const M *m) { return m->code; } const char *emu_why(const M *m) { return m->why; } const u16 *emu_screen(const M *m) { return m->fb; }
int emu_sym(const M *m, const char *n, u32 *a) { int i; for (i = 0; i < m->nsym; i++) if (!strcmp(m->sym[i].name, n)) { *a = m->sym[i].a; return 1; } return 0; }
const char *emu_near(const M *m, u32 a, u32 *off) { int i; const Sym *s = 0; for (i = 0; i < m->nsym && m->sym[i].a <= a; i++) if (m->sym[i].fn || !s || !s->fn || m->sym[i].a > s->a) s = m->sym + i; *off = s ? a - s->a : a; return s ? s->name : 0; }
int emu_symfile(const M *m, const char *f) { FILE *h = fopen(f, "w"); int i; if (!h) return 1; for (i = 0; i < m->nsym; i++) if (strlen(m->sym[i].name) < 48) fprintf(h, "%s %08x\n", m->sym[i].name, m->sym[i].a); return fclose(h); }
int emu_r8(M *m, u32 a) { u8 *p = emu_at(m, a, 1); return p ? *p : 0; } u32 emu_r16(M *m, u32 a) { return emu_r8(m, a) | emu_r8(m, a + 1) << 8; } u32 emu_r32(M *m, u32 a) { return emu_r16(m, a) | emu_r16(m, a + 2) << 16; } void emu_w8(M *m, u32 a, int v) { u8 *p = emu_at(m, a, 1); if (p) *p = v; }
int emu_ppm(M *m, const char *f) { FILE *h = fopen(f, "wb"); int i; static u8 o[320 * 240 * 3]; if (!h) return 1; for (i = 0; i < 320 * 240; i++) { u32 x = m->fb[i]; o[i * 3] = (x >> 11) * 255 / 31; o[i * 3 + 1] = (x >> 5 & 63) * 255 / 63; o[i * 3 + 2] = (x & 31) * 255 / 31; } fprintf(h, "P6 320 240 255\n"); fwrite(o, 1, sizeof o, h); return fclose(h); }
void emu_stats(M *m, FILE *o) { double c = m->cyc ? m->cyc : 1, b = c - m->idle, s = m->f.mhz * 1e6; if (b < 1) b = 1; fprintf(o, "%.3f s of guest time, %.3f s asleep, %u pictures; of the busy time %.1f%% waits for data, %.1f%% for code; misses: %llu read, %llu write, %llu code, %llu page tables; %llu lines written back\n", c / s, m->idle / s, m->blits, 100 * m->dstall / b, 100 * m->istall / b, (unsigned long long)m->dmiss, (unsigned long long)m->wmiss, (unsigned long long)m->imiss, (unsigned long long)m->tmiss, (unsigned long long)m->wback); }
typedef struct { const char *n; long k; } Hot; static int byname(const void *a, const void *b) { return strcmp(((const Hot *)a)->n, ((const Hot *)b)->n); } static int byk(const void *a, const void *b) { long x = ((const Hot *)a)->k, y = ((const Hot *)b)->k; return x < y ? 1 : x > y ? -1 : 0; }
void emu_profile(M *m, FILE *o, int n) { long i, j = 0; u32 off; Hot *h = malloc((m->nprof + 1) * sizeof *h); for (i = 0; i < m->nprof; i++) { h[i].n = emu_near(m, m->prof[i], &off); if (!h[i].n) h[i].n = "?"; h[i].k = 1; } qsort(h, m->nprof, sizeof *h, byname); for (i = 1; i < m->nprof; i++) if (!strcmp(h[j].n, h[i].n)) h[j].k++; else h[++j] = h[i]; if (m->nprof) j++; qsort(h, j, sizeof *h, byk); for (i = 0; i < j && i < n; i++) fprintf(o, "%6.2f%%  %s\n", 100. * h[i].k / m->nprof, h[i].n); free(h); }
