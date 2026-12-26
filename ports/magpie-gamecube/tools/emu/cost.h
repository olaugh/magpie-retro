// A model of the Gekko's time for Dolphin's interpreter, which itself counts one cycle for most instructions and nothing for the caches or the memory. Only for the measurements (emu -c).
// From IBM's documents for the 750 family: two instructions dispatched a cycle, six under way, one waiting for each unit; two integer units, one of them without multiplication and division; a load's result after two cycles;
// branches folded, 512 two-bit counters, 64 remembered targets; caches of 32 KB with 8 ways and 32 bytes a line; 256 KB behind them with 2 ways, 64 bytes a line in two halves.
// What it costs to go there is NOT in these documents for this chip: L2 (default 9 cycles more), memory (default 70 cycles more) are assumptions; GC_L2 and GC_MEM in the environment change them, to see how much depends on them.
#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include "Common/CommonTypes.h"
#include "Core/PowerPC/Gekko.h"
#include "Core/PowerPC/PPCTables.h"
#include "Core/PowerPC/PowerPC.h"
struct GekkoCost
{
  using T = u64;
  T cur = 0; int slots = 0; T gpr[32]{}, fpr[32]{}, cr = 0, lr = 0, ctr = 0, fin[6]{}, busy[5]{}, wait[5]{}, missfree = 0, busfree = 0, reported = 0; int at = 0; u8 bht[512]; u32 btic[64]{};
  struct Set1 { u32 tag[8]; u32 use[8]; bool dirty[8]; }; Set1 d1[128], i1[128]; struct Set2 { u32 tag[2]; u8 have[2], dirty[2]; u32 use[2]; }; Set2 l2[2048]; u32 clock = 0; int L2 = 9, MEM = 70; u32 lastline = ~0u; T lastturn = 0;
  u64 n_ins = 0, n_dmiss = 0, n_l2miss = 0, n_imiss = 0, n_mis = 0, n_br = 0;
  GekkoCost() { memset(bht, 1, sizeof bht); memset(d1, 0xFF, sizeof d1); memset(i1, 0xFF, sizeof i1); memset(l2, 0xFF, sizeof l2); for (auto& s : l2) { s.have[0] = s.have[1] = s.dirty[0] = s.dirty[1] = 0; s.use[0] = s.use[1] = 0; } for (auto& s : d1) { memset(s.use, 0, sizeof s.use); memset(s.dirty, 0, sizeof s.dirty); } for (auto& s : i1) memset(s.use, 0, sizeof s.use); if (getenv("GC_L2")) L2 = atoi(getenv("GC_L2")); if (getenv("GC_MEM")) MEM = atoi(getenv("GC_MEM")); }
  // a line from behind the first cache: the cycles until its first word is there
  int behind(u32 line, bool store) { u32 b = line >> 1; int half = line & 1; Set2& s = l2[b & 2047]; clock++; for (int w = 0; w < 2; w++) if (s.tag[w] == b) { s.use[w] = clock; if (store) s.dirty[w] |= 1 << half; if (s.have[w] >> half & 1) return L2; s.have[w] |= 1 << half; n_l2miss++; return bus(MEM); }
    int w = s.use[0] <= s.use[1] ? 0 : 1; int extra = s.dirty[w] ? 12 : 0; s.tag[w] = b; s.have[w] = 1 << half; s.dirty[w] = store ? 1 << half : 0; s.use[w] = clock; n_l2miss++; return bus(MEM + extra); }
  int bus(int c) { return c; }
  void writeback(u32 line) { u32 b = line >> 1; Set2& s = l2[b & 2047]; for (int w = 0; w < 2; w++) if (s.tag[w] == b) { s.dirty[w] |= 1 << (line & 1); s.have[w] |= 1 << (line & 1); return; } behind(line, true); }
  // the first cache: 0 if the line is there
  int first(Set1* c, u32 line, bool store, bool zero) { Set1& s = c[line & 127]; clock++; int v = 0; for (int w = 0; w < 8; w++) { if (s.tag[w] == line) { s.use[w] = clock; s.dirty[w] |= store; return 0; } if (s.use[w] < s.use[v]) v = w; } if (s.dirty[v] && s.tag[v] != ~0u) writeback(s.tag[v]); s.tag[v] = line; s.use[v] = clock; s.dirty[v] = store; return zero ? 0 : behind(line, false); }
  T dispatch(int unit) { T t = std::max(cur, fin[at]); if (t > cur) { cur = t; slots = 0; } if (wait[unit] > cur) { cur = wait[unit]; slots = 0; } if (slots == 2) { cur++; slots = 0; } slots++; return cur; }
  void done(T f) { T last = fin[(at + 5) % 6]; fin[at] = std::max(f, last); at = (at + 1) % 6; }
  int step(const PowerPC::PowerPCState& p, u32 pc, UGeckoInstruction i, const GekkoOPInfo* o, u32 ea) { n_ins++;
    if ((pc >> 5) != lastline) { lastline = pc >> 5; int m = first(i1, pc >> 5 & 0x7FFFFFF, false, false); if (m) { n_imiss++; cur += m; slots = 0; } }
    const u64 f = o->flags; T ready = 0; auto need = [&](T x) { ready = std::max(ready, x); };
    if (f & FL_IN_A) need(gpr[i.RA]); if ((f & FL_IN_A0) && i.RA) need(gpr[i.RA]); if (f & FL_IN_B) need(gpr[i.RB]); if (f & FL_IN_S) need(gpr[i.RS]); if (f & FL_IN_FLOAT_A) need(fpr[i.FA]); if (f & FL_IN_FLOAT_B) need(fpr[i.FB]); if (f & FL_IN_FLOAT_C) need(fpr[i.FC]); if (f & FL_IN_FLOAT_S) need(fpr[i.FS]);
    const u32 op = i.OPCD;
    if (op == 16 || op == 18 || (op == 19 && (i.SUBOP10 == 16 || i.SUBOP10 == 528))) return branch(p, pc, i);
    if (f & FL_LOADSTORE) { bool st = o->type == OpType::Store || o->type == OpType::StoreFP || o->type == OpType::StorePS; T t = dispatch(2), s = std::max({t + 1, ready, busy[2]}); wait[2] = s; int n = 1; if (op == 46 || op == 47) n = 32 - i.RD; busy[2] = s + n;
      T r; if ((ea >> 28) == 0xC) { r = s + (st ? 4 : 90); busy[2] = r; } else { int m = first(d1, ea >> 5 & 0x7FFFFFF, st || op == 47, false); if (n > 1 && ((ea + n * 4 - 1) >> 5) != ea >> 5) m += first(d1, (ea + n * 4 - 1) >> 5 & 0x7FFFFFF, st || op == 47, false); if (m) { n_dmiss++; T b = std::max(s, missfree); r = b + m + 2; missfree = b + m; } else r = s + n + 1; }
      if (st) { done(s + 1); } else { if (f & FL_OUT_FLOAT_D || f & FL_INOUT_FLOAT_D) fpr[i.FD] = r + 0; else if (op == 46) for (int k = i.RD; k < 32; k++) gpr[k] = r; else gpr[i.RD] = r; done(r); } if (f & FL_OUT_A) gpr[i.RA] = s + 1; return out(); }
    if (f & FL_USE_FPU) { T t = dispatch(3), s = std::max({t + 1, ready, busy[3]}); wait[3] = s; int lat = 3, thr = 1; if (op == 63 && i.SUBOP5 == 18) lat = thr = 31; else if ((op == 59 || op == 4) && i.SUBOP5 == 18) lat = thr = 17; else if (op == 63 && i.SUBOP5 == 25) lat = 4, thr = 2; busy[3] = s + thr; if (f & FL_OUT_FLOAT_D) fpr[i.FD] = s + lat; if (f & FL_SET_CRn) cr = s + lat; done(s + lat); return out(); }
    if (o->type == OpType::Integer) { bool one = op == 7 || (op == 31 && (i.SUBOP10 == 235 || i.SUBOP10 == 75 || i.SUBOP10 == 11 || i.SUBOP10 == 491 || i.SUBOP10 == 459 || i.SUBOP10 == 747 || i.SUBOP10 == 1003)); int lat = 1; if (op == 7) lat = 3; else if (op == 31 && (i.SUBOP10 == 491 || i.SUBOP10 == 459)) lat = 19; else if (one) { u32 b = p.gpr[i.RB]; s32 v = (s32)b; lat = v >= -128 && v < 128 ? 2 : v >= -32768 && v < 32768 ? 3 : 4; if (i.SUBOP10 == 11) lat++; }
      int u = one || std::max(busy[0], wait[0]) <= std::max(busy[1], wait[1]) ? 0 : 1; if (!one && u == 0 && std::max(busy[1], wait[1]) <= std::max(busy[0], wait[0])) u = 1; T t = dispatch(u), s = std::max({t + 1, ready, busy[u]}); wait[u] = s; busy[u] = s + lat; if (f & FL_OUT_D) gpr[i.RD] = s + lat; if (f & FL_OUT_A) gpr[i.RA] = s + lat; if ((f & (FL_SET_CR0 | FL_SET_CRn)) || ((f & FL_RC_BIT) && i.Rc)) cr = s + lat; done(s + lat); return out(); }
    { T t = dispatch(4), s = std::max({t + 1, ready, busy[4]}); int lat = o->num_cycles ? o->num_cycles : 1; if (op == 31 && (i.SUBOP10 == 339 || i.SUBOP10 == 467)) lat = 2; wait[4] = s; busy[4] = s + lat;
      if (op == 31 && i.SUBOP10 == 467) { s = std::max(s, gpr[i.RS]); u32 x = (i.SPRU << 5) | (i.SPRL & 0x1F); if (x == 8) lr = s + 2; if (x == 9) ctr = s + 2; } else if (op == 31 && i.SUBOP10 == 339) gpr[i.RD] = std::max(s, std::max(lr, ctr)) + 2; else if (op == 31 && i.SUBOP10 == 1014) first(d1, ea >> 5 & 0x7FFFFFF, true, true); else if (op == 31 && i.SUBOP10 == 278) { int m = first(d1, ea >> 5 & 0x7FFFFFF, false, false); if (m) { n_dmiss++; missfree = std::max(s, missfree) + m; } } else if (op == 19 || (op == 31 && i.SUBOP10 == 19)) { s = std::max(s, cr); cr = s + 1; if (op == 31) gpr[i.RD] = s + 1; }
      else if (f & FL_OUT_D) gpr[i.RD] = s + lat; done(s + lat); return out(); } }
  int branch(const PowerPC::PowerPCState& p, u32 pc, UGeckoInstruction i) { n_br++; bool taken = p.npc != pc + 4; bool cond = i.OPCD != 18 && !((i.BO & 4) && (i.BO & 16)); bool reg = i.OPCD == 19; T know = 0; if (cond) { if (!(i.BO & 16)) know = cr; if (!(i.BO & 4)) { know = std::max(know, ctr); ctr = std::max(cur, ctr) + 1; } }
    if (reg) { T r = i.SUBOP10 == 16 ? lr : ctr; if (r > cur) { cur = r; slots = 0; } cur += 2; slots = 0; if (cond && know > cur) cur = know; }
    else if (cond && know > cur) { u8& b = bht[pc >> 2 & 511]; bool guess = b >= 2; if (guess != taken) { n_mis++; cur = know + 3; slots = 0; } else if (taken) turn(pc); if (taken) { if (b < 3) b++; } else if (b) b--; }
    else { if (cond) { u8& b = bht[pc >> 2 & 511]; if (taken) { if (b < 3) b++; } else if (b) b--; } if (taken) turn(pc); }
    if (i.LK) lr = cur + 1; return out(); }
  void turn(u32 pc) { u32& b = btic[pc >> 2 & 63]; if (b != pc) { b = pc; cur += 1; } if (slots || lastturn == cur) { cur++; slots = 0; } lastturn = cur; }
  int out() { int d = (int)(cur - reported); reported = cur; return d; }
};
