// x88 [-p PROFILE] [-n INSTRUCTIONS] DIR PROGRAM.EXE: an 8088 with just enough of DOS to run bench.c's kind of program on the Mac, some 50 times faster than the 5150.
// Every instruction is carried out exactly; the clocks are a model: Intel's times with the bus apart, a queue of four bytes filled in 4 clocks each when the bus is free,
// and the memory refresh. 86Box is what it is compared with (tools/run5150.sh). A: and B: are DIR. It stops when the program jumps to itself.
// -p: clocks by address, "segment:offset clocks times", for host/prof.py
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <unistd.h>
#include <fcntl.h>
typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef int16_t s16; typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64;
static u8 M[0x110000]; static u16 r[8], sr[4], ip; enum {AX,CX,DX,BX,SP,BP,SI,DI}; enum {ES,CS,SS,DS};
static u32 cf, of, af, res; static u8 df, ifl, pfl; static u32 zv;  // res: sign and parity of it (16 bit), zv: zero when Z
static u64 T, B, R = 72; static int q; static u64 *prof, *cnt; static u64 ninst, maxinst = ~0ull; static int RC = 6; static u8 loaded_bios;
static u64 basetick; static u16 lowseg, topseg; static std::string dir;
static inline u64 slot(u64 s) { if (s >= R) { u64 k = (s - R) / 72, r0 = R + k * 72; if (s < r0 + RC) s = r0 + RC; R = r0 + 72; } return s; }
static inline void catchup() { while (q < 4) { u64 s = slot(B); if (s + 4 > T) { B = s; break; } B = s + 4; q++; } if (q == 4 && B < T) B = T; }
static inline u8 fetch() { catchup(); if (!q) { B = slot(B) + 4; q = 1; if (T < B) T = B; } q--; u8 x = M[((u32)sr[CS] << 4) + ip]; ip++; return x; }
static inline u16 fetch16() { u16 a = fetch(); return a | fetch() << 8; }
static inline void bus() { catchup(); if (q < 4 && B < T) { B += 4; q++; } u64 s = slot(B > T ? B : T); T = B = s + 4; }
static inline void flush() { catchup(); q = 0; if (B < T) B = T; }
static inline u32 lin(u16 s, u16 o) { return ((u32)s << 4) + o & 0xFFFFF; }
static inline u8 rd8(u16 s, u16 o) { bus(); return M[lin(s, o)]; }
static inline void wr8(u16 s, u16 o, u8 v) { bus(); M[lin(s, o)] = v; }
static inline u16 rd16(u16 s, u16 o) { u16 a = rd8(s, o); return a | rd8(s, o + 1) << 8; }
static inline void wr16(u16 s, u16 o, u16 v) { wr8(s, o, v); wr8(s, o + 1, v >> 8); }
static inline u8 &r8(int i) { return ((u8 *)&r[i & 3])[i >> 2]; }
static inline void push(u16 v) { r[SP] -= 2; wr16(sr[SS], r[SP], v); } static inline u16 pop() { u16 v = rd16(sr[SS], r[SP]); r[SP] += 2; return v; }
static inline bool Z() { return !zv; } static inline bool S() { return res >> 15 & 1; } static inline bool P() { return !(__builtin_popcount(pfl) & 1); }
static inline void szp16(u16 v) { zv = v; res = v; pfl = v; } static inline void szp8(u8 v) { zv = v; res = v << 8; pfl = v; }
static u16 flags() { return (cf ? 1 : 0) | 2 | (P() ? 4 : 0) | (af ? 16 : 0) | (Z() ? 64 : 0) | (S() ? 128 : 0) | ifl << 9 | df << 10 | (of ? 2048 : 0) | 0xF000; }
static void setf(u16 f) { cf = f & 1; pfl = f & 4 ? 0 : 1; af = f & 16; zv = !(f & 64); res = f & 128 ? 0x8000 : 0; ifl = f >> 9 & 1; df = f >> 10 & 1; of = f & 2048; }
static inline u16 alu(int op, u16 a, u16 b, bool w) { u32 m = w ? 0xFFFF : 0xFF, h = w ? 0x8000 : 0x80, x; switch (op) {
  case 0: case 2: x = a + b + (op == 2 && cf ? 1 : 0); cf = x > m; of = (a ^ x) & (b ^ x) & h; af = (a ^ b ^ x) & 16; break;
  case 1: x = a | b; cf = of = af = 0; break; case 4: x = a & b; cf = of = af = 0; break; case 6: x = a ^ b; cf = of = af = 0; break;
  default: { u32 c = op == 3 && cf ? 1 : 0; x = (u32)a - b - c; cf = (u32)a < (u32)b + c; of = (a ^ b) & (a ^ x) & h; af = (a ^ b ^ x) & 16; } }
  x &= m; if (w) szp16(x); else szp8(x); return x; }
static int seg = -1, rep; static u16 ea, eas; static int mod, reg, rm;
static void modrm() { static const u8 t[8] = {7, 8, 8, 7, 5, 5, 5, 5}; u8 x = fetch(); mod = x >> 6; reg = x >> 3 & 7; rm = x & 7; if (mod == 3) return; u16 o; int s = DS, c = t[rm];
  switch (rm) { case 0: o = r[BX] + r[SI]; break; case 1: o = r[BX] + r[DI]; break; case 2: o = r[BP] + r[SI]; s = SS; break; case 3: o = r[BP] + r[DI]; s = SS; break; case 4: o = r[SI]; break; case 5: o = r[DI]; break; case 6: if (!mod) { o = fetch16(); c = 6; } else { o = r[BP]; s = SS; } break; default: o = r[BX]; }
  if (mod == 1) { o += (s8)fetch(); c += 4; } else if (mod == 2) { o += fetch16(); c += 4; } T += c; if (seg >= 0) s = seg; ea = o; eas = sr[s]; }
static inline u16 rdm(bool w) { return mod == 3 ? w ? r[rm] : r8(rm) : w ? rd16(eas, ea) : rd8(eas, ea); }
static inline void wrm(bool w, u16 v) { if (mod == 3) { if (w) r[rm] = v; else r8(rm) = v; } else if (w) wr16(eas, ea, v); else wr8(eas, ea, v); }
static inline void jump(u16 to) { ip = to; flush(); }
[[noreturn]] static void die(const char *s, int x) { fprintf(stderr, "x88: %s %x at %04x:%04x, %llu instructions\n", s, x, sr[CS], ip, ninst); exit(3); }
// ---- DOS
struct Blk { u16 s, n; bool used; }; static std::vector<Blk> mem;
static std::string name(u16 s, u16 o) { std::string x; for (u32 a = lin(s, o); M[a]; a++) x += (char)toupper(M[a]); if (x.size() > 1 && x[1] == ':') x = x.substr(2); while (x.size() && x[0] == '\\') x = x.substr(1); return dir + "/" + x; }
static int fds[64];
static void merge() { for (size_t i = 0; i + 1 < mem.size();) if (!mem[i].used && !mem[i + 1].used) { mem[i].n += mem[i + 1].n; mem.erase(mem.begin() + i + 1); } else i++; }
static void dos() { u8 f = r8(4); auto err = [&](u16 e) { r[AX] = e; cf = 1; }; cf = 0; switch (f) {
  case 0x30: r[AX] = 0x0002 | 0x0A00; r[BX] = r[CX] = 0; r[AX] = 0x0A02; break; case 0x25: { u32 a = r8(0) * 4; M[a] = r[DX]; M[a + 1] = r[DX] >> 8; M[a + 2] = sr[DS]; M[a + 3] = sr[DS] >> 8; break; } case 0x35: { u32 a = r8(0) * 4; r[BX] = M[a] | M[a + 1] << 8; sr[ES] = M[a + 2] | M[a + 3] << 8; break; }
  case 0x48: { u16 big = 0; for (size_t i = 0; i < mem.size(); i++) if (!mem[i].used) { if (mem[i].n >= r[BX]) { u16 n = r[BX], rest = mem[i].n - n, s = mem[i].s; mem[i].n = n; mem[i].used = true; if (rest > 1) mem.insert(mem.begin() + i + 1, Blk{(u16)(s + n + 1), (u16)(rest - 1), false}); r[AX] = s; return; } if (mem[i].n > big) big = mem[i].n; } r[BX] = big; err(8); break; }
  case 0x49: for (auto &b : mem) if (b.s == sr[ES]) b.used = false; merge(); break;
  case 0x4A: for (size_t i = 0; i < mem.size(); i++) if (mem[i].s == sr[ES]) { u32 have = mem[i].n; bool nx = i + 1 < mem.size() && !mem[i + 1].used; if (nx) have += mem[i + 1].n + 1; if (r[BX] > have) { r[BX] = have; err(8); return; } u16 end = mem[i].s + have; mem[i].n = r[BX]; if (nx) mem.erase(mem.begin() + i + 1); u16 s = mem[i].s + r[BX] + 1; if (end > s) mem.insert(mem.begin() + i + 1, Blk{s, (u16)(end - s), false}); return; } err(9); break;
  case 0x3C: case 0x3D: { int h = open(name(sr[DS], r[DX]).c_str(), f == 0x3C ? O_RDWR | O_CREAT | O_TRUNC : (r8(0) & 3) == 0 ? O_RDONLY : (r8(0) & 3) == 1 ? O_WRONLY : O_RDWR, 0644); if (h < 0) { err(2); break; } int i = 5; while (fds[i] >= 0) i++; fds[i] = h; r[AX] = i; break; }
  case 0x3E: if (r[BX] < 64 && fds[r[BX]] > 2) close(fds[r[BX]]); if (r[BX] < 64) fds[r[BX]] = -1; break; case 0x45: { int i = 5; while (fds[i] >= 0) i++; fds[i] = dup(fds[r[BX]]); r[AX] = i; break; }
  case 0x3F: { int n = read(fds[r[BX]], M + lin(sr[DS], r[DX]), r[CX]); if (n < 0) err(5); else r[AX] = n; break; } case 0x40: { int h = fds[r[BX]], n = r[CX] ? write(h, M + lin(sr[DS], r[DX]), r[CX]) : ftruncate(h, lseek(h, 0, SEEK_CUR)); if (n < 0) err(5); else r[AX] = n; break; }
  case 0x42: { off_t p = lseek(fds[r[BX]], (s32)((u32)r[CX] << 16 | r[DX]), r8(0)); r[AX] = p; r[DX] = p >> 16; break; } case 0x44: if (r8(0) == 0) r[DX] = r[BX] < 5 ? 0x80D3 : 0; else err(1); break;
  case 0x2A: r[CX] = 1982; r[DX] = 0x0A1B; r8(0) = 0; break; case 0x2C: r[CX] = r[DX] = 0; break; case 0x33: r8(2) = 0; break; case 0x19: r8(0) = 0; break; case 0x41: unlink(name(sr[DS], r[DX]).c_str()); break; case 0x57: r[CX] = r[DX] = 0; break; case 0x43: err(2); break;
  case 0x66: case 0x65: case 0x38: err(1); break; case 0x63: sr[DS] = 0x50; r[SI] = 0; r8(0) = 0; break; case 0x09: for (u32 a = lin(sr[DS], r[DX]); M[a] != '$'; a++) putchar(M[a]); break; case 0x02: putchar(r8(2)); break; case 0x4C: fflush(stdout); throw (int)r8(0); default: die("DOS call", f); } }
static u16 latch; static u8 latched, hilo; static u8 inp(u16 p) { if (p == 0x40) { if (!latched) latch = -(u16)(T / 4), latched = 2; latched--; return latched == 1 ? latch & 255 : latch >> 8; } return 0xFF; }
static void outp(u16 p, u8 v) { if (p == 0x43 && !(v & 0x30)) { latch = -(u16)(T / 4); latched = 2; } }
// the BIOS clock, and a timer interrupt 18 times a second when the program has taken it over (1Ch)
static void intr(u8 n) { if (n == 0x21) { T += 400; dos(); return; } if (n == 0x1A) { u32 k = T / 4 >> 16; r[CX] = k >> 16; r[DX] = k; r8(0) = 0; return; } u32 a = n * 4; u16 o = M[a] | M[a + 1] << 8, s = M[a + 2] | M[a + 3] << 8; if (!s) die("interrupt", n); T += 51; push(flags()); push(sr[CS]); push(ip); ifl = 0; sr[CS] = s; jump(o); }
static inline int bits16(u16 v) { return __builtin_popcount(v); }
static void string1(u8 op) { bool w = op & 1; int d = (w ? 2 : 1) * (df ? -1 : 1); u16 s = sr[seg >= 0 ? seg : DS]; auto one = [&] { switch (op & 0xFE) {
   case 0xA4: { if (w) wr16(sr[ES], r[DI], rd16(s, r[SI])); else wr8(sr[ES], r[DI], rd8(s, r[SI])); r[SI] += d; r[DI] += d; T += 9; break; } case 0xA6: { u16 a = w ? rd16(s, r[SI]) : rd8(s, r[SI]), b = w ? rd16(sr[ES], r[DI]) : rd8(sr[ES], r[DI]); alu(7, a, b, w); r[SI] += d; r[DI] += d; T += 14; break; }
   case 0xAA: if (w) wr16(sr[ES], r[DI], r[AX]); else wr8(sr[ES], r[DI], r[AX]); r[DI] += d; T += 6; break; case 0xAC: if (w) r[AX] = rd16(s, r[SI]); else r8(0) = rd8(s, r[SI]); r[SI] += d; T += 8; break;
   default: { u16 b = w ? rd16(sr[ES], r[DI]) : rd8(sr[ES], r[DI]); alu(7, w ? r[AX] : r8(0), b, w); r[DI] += d; T += 11; } } };
  if (!rep) { one(); return; } T += 9; while (r[CX]) { r[CX]--; one(); ninst++; if (((op & 0xFE) == 0xA6 || (op & 0xFE) == 0xAE) && Z() != (rep == 1)) break; } }
static u16 shift(int k, u16 a, int n, bool w) { u32 m = w ? 0xFFFF : 0xFF, h = w ? 0x8000 : 0x80; u32 v = a; bool szp = false; for (; n; n--) switch (k) { case 0: cf = v & h ? 1 : 0; v = (v << 1 | cf) & m; of = !!(v & h) ^ cf; break; case 1: cf = v & 1; v = v >> 1 | (cf ? h : 0); of = (v ^ v << 1) & h; break; case 2: { u32 c = cf ? 1 : 0; cf = v & h ? 1 : 0; v = (v << 1 | c) & m; of = !!(v & h) ^ cf; break; } case 3: { u32 c = cf ? 1 : 0; cf = v & 1; v = v >> 1 | (c ? h : 0); of = (v ^ v << 1) & h; break; }
    case 4: case 6: cf = v & h ? 1 : 0; v = v << 1 & m; of = !!(v & h) ^ cf; szp = true; break; case 5: cf = v & 1; of = v & h; v >>= 1; szp = true; break; case 7: cf = v & 1; of = 0; v = v >> 1 | (v & h); szp = true; break; }
  if (szp) { if (w) szp16(v); else szp8(v); } return v; }
static bool cond(int c) { bool x; switch (c >> 1) { case 0: x = of; break; case 1: x = cf; break; case 2: x = Z(); break; case 3: x = cf || Z(); break; case 4: x = S(); break; case 5: x = P(); break; case 6: x = S() != !!of; break; default: x = Z() || S() != !!of; } return x != (c & 1); }
static u64 nexttick = 262144;
static void run() { for (;;) { u32 at = lin(sr[CS], ip); u16 ip0 = ip; u64 t0 = T; 
  if (ifl && T >= nexttick) { nexttick = (T / 262144 + 1) * 262144; u32 k = T / 262144; memcpy(M + 0x46C, &k, 4); if (M[0x1C * 4 + 2] | M[0x1C * 4 + 3]) { T += 300; intr(0x1C); continue; } }
  seg = -1; rep = 0; u8 op; bool w;
  again: op = fetch(); w = op & 1; if (++ninst > maxinst) return;
  switch (op) {
  case 0x26: case 0x2E: case 0x36: case 0x3E: seg = op >> 3 & 3; T += 2; goto again; case 0xF2: rep = 2; T += 2; goto again; case 0xF3: rep = 1; T += 2; goto again; case 0xF0: T += 2; goto again;
#define ALU(k) case k * 8: case k * 8 + 1: { modrm(); u16 a = rdm(w), b = w ? r[reg] : r8(reg); T += mod == 3 ? 3 : k == 7 ? 5 : 8; u16 x = alu(k, a, b, w); if (k != 7) wrm(w, x); break; } \
    case k * 8 + 2: case k * 8 + 3: { modrm(); u16 b = rdm(w), a = w ? r[reg] : r8(reg); T += mod == 3 ? 3 : 5; u16 x = alu(k, a, b, w); if (k != 7) { if (w) r[reg] = x; else r8(reg) = x; } break; } \
    case k * 8 + 4: { u8 b = fetch(); u16 x = alu(k, r8(0), b, false); if (k != 7) r8(0) = x; T += 4; break; } case k * 8 + 5: { u16 b = fetch16(); u16 x = alu(k, r[AX], b, true); if (k != 7) r[AX] = x; T += 4; break; }
  ALU(0) ALU(1) ALU(2) ALU(3) ALU(4) ALU(5) ALU(6) ALU(7)
  case 0x06: case 0x0E: case 0x16: case 0x1E: T += 6; push(sr[op >> 3]); break; case 0x07: case 0x17: case 0x1F: sr[op >> 3] = pop(); T += 4; break;
  case 0x40: case 0x41: case 0x42: case 0x43: case 0x44: case 0x45: case 0x46: case 0x47: { u16 &x = r[op & 7]; u32 c = cf; of = x == 0x7FFF; af = (x & 15) == 15; x++; szp16(x); cf = c; T += 2; break; }
  case 0x48: case 0x49: case 0x4A: case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F: { u16 &x = r[op & 7]; of = x == 0x8000; af = !(x & 15); x--; szp16(x); T += 2; break; }
  case 0x50: case 0x51: case 0x52: case 0x53: case 0x54: case 0x55: case 0x56: case 0x57: T += 7; r[SP] -= 2; wr16(sr[SS], r[SP], r[op & 7]); break; case 0x58: case 0x59: case 0x5A: case 0x5B: case 0x5C: case 0x5D: case 0x5E: case 0x5F: { u16 v = pop(); r[op & 7] = v; T += 4; break; }
  case 0x70: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: case 0x76: case 0x77: case 0x78: case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x7D: case 0x7E: case 0x7F: { s8 d = fetch(); if (cond(op & 15)) { T += 12; jump(ip + d); } else T += 4; break; }
  case 0x80: case 0x81: case 0x82: case 0x83: { modrm(); u16 a, b = op == 0x81 ? fetch16() : (u16)(s8)fetch(); if (!w) b &= 255; a = rdm(w); T += mod == 3 ? 4 : reg == 7 ? 6 : 9; u16 x = alu(reg, a, b, w); if (reg != 7) wrm(w, x); break; }
  case 0x84: case 0x85: { modrm(); u16 a = rdm(w); alu(4, a, w ? r[reg] : r8(reg), w); T += mod == 3 ? 3 : 5; break; } case 0x86: case 0x87: { modrm(); u16 a = rdm(w); T += mod == 3 ? 4 : 9; if (w) { u16 b = r[reg]; r[reg] = a; wrm(true, b); } else { u8 b = r8(reg); r8(reg) = a; wrm(false, b); } break; }
  case 0x88: case 0x89: modrm(); T += mod == 3 ? 2 : 5; wrm(w, w ? r[reg] : r8(reg)); break; case 0x8A: case 0x8B: { modrm(); u16 a = rdm(w); if (w) r[reg] = a; else r8(reg) = a; T += mod == 3 ? 2 : 4; break; }
  case 0x8C: modrm(); T += mod == 3 ? 2 : 5; wrm(true, sr[reg & 3]); break; case 0x8E: modrm(); sr[reg & 3] = rdm(true); T += mod == 3 ? 2 : 4; break; case 0x8D: modrm(); r[reg] = ea; T += 2; break; case 0x8F: { u16 v = pop(); modrm(); wrm(true, v); T += 9; break; }
  case 0x90: T += 3; break; case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x96: case 0x97: { u16 x = r[AX]; r[AX] = r[op & 7]; r[op & 7] = x; T += 3; break; } case 0x98: r[AX] = (s16)(s8)r8(0); T += 2; break; case 0x99: r[DX] = r[AX] & 0x8000 ? 0xFFFF : 0; T += 5; break;
  case 0x9A: { u16 o = fetch16(), s = fetch16(); T += 20; push(sr[CS]); push(ip); sr[CS] = s; jump(o); break; } case 0x9C: T += 6; push(flags()); break; case 0x9D: setf(pop()); T += 4; break; case 0x9E: { u8 a = r8(4); u32 o = of; u16 f = (flags() & 0xFF00) | a; setf(f); of = o; T += 4; break; } case 0x9F: r8(4) = flags(); T += 4; break; case 0x9B: break;
  case 0xA0: case 0xA1: { u16 o = fetch16(), s = sr[seg >= 0 ? seg : DS]; T += 6; if (w) r[AX] = rd16(s, o); else r8(0) = rd8(s, o); break; } case 0xA2: case 0xA3: { u16 o = fetch16(), s = sr[seg >= 0 ? seg : DS]; T += 6; if (w) wr16(s, o, r[AX]); else wr8(s, o, r8(0)); break; }
  case 0xA4: case 0xA5: case 0xA6: case 0xA7: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xAE: case 0xAF: string1(op); break; case 0xA8: alu(4, r8(0), fetch(), false); T += 4; break; case 0xA9: alu(4, r[AX], fetch16(), true); T += 4; break;
  case 0xB0: case 0xB1: case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: case 0xB7: r8(op & 7) = fetch(); T += 4; break; case 0xB8: case 0xB9: case 0xBA: case 0xBB: case 0xBC: case 0xBD: case 0xBE: case 0xBF: r[op & 7] = fetch16(); T += 4; break;
  case 0xC2: { u16 n = fetch16(); u16 o = pop(); r[SP] += n; T += 16; jump(o); break; } case 0xC3: { u16 o = pop(); T += 12; jump(o); break; } case 0xCA: { u16 n = fetch16(); u16 o = pop(); sr[CS] = pop(); r[SP] += n; T += 17; jump(o); break; } case 0xCB: { u16 o = pop(); sr[CS] = pop(); T += 18; jump(o); break; } case 0xCF: { u16 o = pop(); sr[CS] = pop(); setf(pop()); T += 20; jump(o); break; }
  case 0xC4: case 0xC5: modrm(); r[reg] = rd16(eas, ea); sr[w ? DS : ES] = rd16(eas, ea + 2); T += 8; break; case 0xC6: case 0xC7: { modrm(); u16 v = w ? fetch16() : fetch(); T += mod == 3 ? 4 : 6; wrm(w, v); break; } case 0xCC: intr(3); break; case 0xCD: intr(fetch()); break;
  case 0xD0: case 0xD1: { modrm(); u16 a = rdm(w); T += mod == 3 ? 2 : 7; wrm(w, shift(reg, a, 1, w)); break; } case 0xD2: case 0xD3: { modrm(); u16 a = rdm(w); int n = r8(1); T += (mod == 3 ? 8 : 12) + 4 * n; u16 v = shift(reg, a, n, w); wrm(w, v); break; }
  case 0xD7: T += 7; r8(0) = rd8(sr[seg >= 0 ? seg : DS], r[BX] + r8(0)); break; case 0xD8: case 0xD9: case 0xDA: case 0xDB: case 0xDC: case 0xDD: case 0xDE: case 0xDF: modrm(); break;
  case 0xE0: case 0xE1: { s8 d = fetch(); r[CX]--; if (r[CX] && Z() == (op == 0xE1)) { T += 14; jump(ip + d); } else T += 5; break; } case 0xE2: { s8 d = fetch(); if (--r[CX]) { T += 13; jump(ip + d); } else T += 5; break; } case 0xE3: { s8 d = fetch(); if (!r[CX]) { T += 14; jump(ip + d); } else T += 6; break; }
  case 0xE4: r8(0) = inp(fetch()); T += 10; break; case 0xE6: outp(fetch(), r8(0)); T += 10; break; case 0xEC: r8(0) = inp(r[DX]); T += 8; break; case 0xEE: outp(r[DX], r8(0)); T += 8; break; case 0xED: r[AX] = 0xFFFF; T += 8; break; case 0xEF: T += 8; break;
  case 0xE8: { u16 d = fetch16(); T += 15; push(ip); jump(ip + d); break; } case 0xE9: { u16 d = fetch16(); T += 11; jump(ip + d); break; } case 0xEA: { u16 o = fetch16(), s = fetch16(); T += 11; sr[CS] = s; jump(o); break; } case 0xEB: { s8 d = fetch(); T += 11; jump(ip + d); if (ip == ip0) return; break; }
  case 0xF5: cf = !cf; T += 2; break; case 0xF8: cf = 0; T += 2; break; case 0xF9: cf = 1; T += 2; break; case 0xFA: ifl = 0; T += 2; break; case 0xFB: ifl = 1; T += 2; break; case 0xFC: df = 0; T += 2; break; case 0xFD: df = 1; T += 2; break;
  case 0xF6: case 0xF7: { modrm(); u16 a = rdm(w); int m = mod == 3 ? 0 : 2; switch (reg) { case 0: case 1: alu(4, a, w ? fetch16() : fetch(), w); T += mod == 3 ? 5 : 7; break; case 2: T += mod == 3 ? 3 : 8; wrm(w, ~a); break; case 3: { u16 x = alu(5, 0, a, w); T += mod == 3 ? 3 : 8; wrm(w, x); break; }
     case 4: if (w) { u32 x = (u32)r[AX] * a; r[AX] = x; r[DX] = x >> 16; cf = of = r[DX] != 0; T += 116 + bits16(a) + m; } else { r[AX] = r8(0) * (u8)a; cf = of = r8(4) != 0; T += 69 + bits16(a) + m; } break;
     case 5: if (w) { s32 x = (s32)(s16)r[AX] * (s16)a; r[AX] = x; r[DX] = (u32)x >> 16; cf = of = x != (s16)x; T += 130 + bits16(a) + m; } else { s16 x = (s16)(s8)r8(0) * (s8)a; r[AX] = x; cf = of = x != (s8)x; T += 84 + bits16(a) + m; } break;
     case 6: if (w) { u32 n = (u32)r[DX] << 16 | r[AX]; if (!a || n / a > 0xFFFF) die("divide", a); r[AX] = n / a; r[DX] = n % a; T += 150 + m; } else { u16 n = r[AX]; if (!a || n / a > 0xFF) die("divide", a); r8(0) = n / a; r8(4) = n % a; T += 84 + m; } break;
     default: if (w) { s32 n = (s32)((u32)r[DX] << 16 | r[AX]); if (!a) die("divide", a); s32 x = n / (s16)a, y = n % (s16)a; r[AX] = x; r[DX] = y; T += 172 + m; } else { s16 n = r[AX]; if (!a) die("divide", a); s16 x = n / (s8)a, y = n % (s8)a; r8(0) = x; r8(4) = y; T += 106 + m; } } break; }
  case 0xFE: case 0xFF: { modrm(); u32 c = cf; switch (reg) { case 0: case 1: { u16 a = rdm(w); u16 x = alu(reg ? 5 : 0, a, 1, w); cf = c; T += mod == 3 ? w ? 2 : 3 : 7; wrm(w, x); break; } case 2: { u16 a = rdm(true); T += mod == 3 ? 12 : 13; push(ip); jump(a); break; } case 3: { u16 o = rd16(eas, ea), s = rd16(eas, ea + 2); T += 21; push(sr[CS]); push(ip); sr[CS] = s; jump(o); break; } case 4: { u16 a = rdm(true); T += mod == 3 ? 11 : 14; jump(a); break; } case 5: { u16 o = rd16(eas, ea), s = rd16(eas, ea + 2); T += 16; sr[CS] = s; jump(o); break; } case 6: { u16 a = rdm(true); T += mod == 3 ? 7 : 8; push(a); break; } default: die("FF /", reg); } break; }
  case 0x27: case 0x2F: case 0x37: case 0x3F: case 0xD4: case 0xD5: default: die("instruction", op); }
  if (prof) { prof[at] += T - t0; cnt[at]++; } } }
int main(int c, char **v) { const char *pf = 0; int a = 1; for (; a < c && v[a][0] == '-'; a += 2) { if (v[a][1] == 'p') pf = v[a + 1]; else if (v[a][1] == 'n') maxinst = atoll(v[a + 1]); else if (v[a][1] == 'r') RC = atoi(v[a + 1]); } dir = v[a]; FILE *f = fopen(v[a + 1], "rb"); if (!f) { perror(v[a + 1]); return 1; } std::vector<u8> x(1 << 20); size_t n = fread(x.data(), 1, x.size(), f); fclose(f); auto g = [&](int o) { return x[o] | x[o + 1] << 8; };
  memset(fds, -1, sizeof fds); for (int i = 0; i < 5; i++) fds[i] = i == 2 ? 2 : i == 1 ? 1 : 0; u16 psp = 0x0D00, load = psp + 16; topseg = 0xA000; if (g(0) != 0x5A4D) return 2; int h = g(8) * 16; size_t len = (g(4) - (g(2) ? 1 : 0)) * 512 + g(2) - h; memcpy(M + load * 16, &x[h], len); int rl = g(0x18); for (int i = 0; i < g(6); i++) { u32 z = lin(load + g(rl + i * 4 + 2), g(rl + i * 4)); u16 y = (M[z] | M[z + 1] << 8) + load; M[z] = y; M[z + 1] = y >> 8; }
  M[0xFFF00] = 0xCF; M[0x1C * 4 + 1] = 0xFF; M[0x1C * 4 + 3] = 0xF0;       /* the timer's interrupt: an IRET at F000:FF00 */
  M[psp * 16] = 0xCD; M[psp * 16 + 1] = 0x20; M[psp * 16 + 2] = 0; M[psp * 16 + 3] = 0xA0; u16 env = psp - 32; M[psp * 16 + 0x2C] = env; M[psp * 16 + 0x2D] = env >> 8; M[env * 16 + 2] = 1; strcpy((char *)M + env * 16 + 4, "A:P.EXE"); M[psp * 16 + 0x80] = 0; M[psp * 16 + 0x81] = 13; mem.push_back({psp, (u16)(topseg - psp), true});
  sr[DS] = sr[ES] = psp; sr[SS] = load + g(0x0E); r[SP] = g(0x10); sr[CS] = load + g(0x16); ip = g(0x14); setf(0x202); if (pf) { prof = (u64 *)calloc(1 << 20, 8); cnt = (u64 *)calloc(1 << 20, 8); }
  try { run(); } catch (int e) { if (e) fprintf(stderr, "x88: exit %d\n", e); }
  fprintf(stderr, "x88: %llu instructions, %.1f s on the 5150\n", ninst, T / 4772727.); if (pf) { f = fopen(pf, "w"); for (u32 i = 0; i < 1 << 20; i++) if (cnt[i]) fprintf(f, "%05x %llu %llu\n", i - load * 16, prof[i], cnt[i]); fclose(f); } return 0; }
