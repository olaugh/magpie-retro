/* A PC Engine without a picture, for the engine and the robot: HuC6280, banks, RAM, the VDC's registers with its video RAM, vertical blank, timer, pad, backup RAM. No sprites or scrolling in the picture h6_pic draws.
   A wait of the VDC is a rule of thumb here (WAIT): Mesen and Geargrafx know better, and tools/px.sh compares. Undefined opcodes stop it */
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "h6.h"
typedef uint8_t u8; typedef uint16_t u16; typedef int64_t i64;
struct H6 { u8 ram[8192], bram[2048], mpr[8]; u16 vram[32768], reg[32], pal[512], palp; u8 ar, st, vl, vce, bl, irqoff, irqst, joy, padsel; int pad; u16 rbuf, satb; i64 cyc, ready, next, frames; i64 tnext; u8 trel, ton; u16 PC; u8 A, X, Y, SP, P; int bad, badinfo, slow; const u8 *rom; int banks; int live, cd; i64 vwaits, pcyc; int pk, pa, pv; };
#define LINE 455
#define FRAME (263*LINE)
static const u8 CY[256] = {
  8,7,3,5,6,4,6,7,3,2,2,2,7,5,7,6, 2,7,7,5,6,4,6,7,2,5,2,2,7,5,7,6, 7,7,3,5,4,4,6,7,4,2,2,2,5,5,7,6, 2,7,7,2,4,4,6,7,2,5,2,2,5,5,7,6,
  7,7,3,4,8,4,6,7,3,2,2,2,4,5,7,6, 2,7,7,5,3,4,6,7,2,5,3,2,2,5,7,6, 7,7,2,2,4,4,6,7,4,2,2,2,7,5,7,6, 2,7,7,0,4,4,6,7,2,5,4,2,7,5,7,6,
  4,7,2,7,4,4,4,7,2,2,2,2,5,5,5,6, 2,7,7,8,4,4,4,7,2,5,2,2,5,5,5,6, 2,7,2,7,4,4,4,7,2,2,2,2,5,5,5,6, 2,7,7,8,4,4,4,7,2,5,2,2,5,5,5,6,
  2,7,2,0,4,4,6,7,2,2,2,2,5,5,7,6, 2,7,7,0,3,4,6,7,2,5,3,2,2,5,7,6, 2,7,2,0,4,4,6,7,2,2,2,2,5,5,7,6, 2,7,7,0,2,4,6,7,2,5,4,2,2,5,7,6 };
#ifndef WAIT
#define WAIT 10         /* CPU cycles until a word asked for or written is through */
#endif
#define WAITFOR(n) do { if ((n)->cyc < (n)->ready) { (n)->vwaits += (n)->ready - (n)->cyc; (n)->cyc = (n)->ready; } } while (0)
static const u16 INCS[4] = {1, 32, 64, 128};
static void fetch(H6 *n) { n->rbuf = n->vram[n->reg[1] & 32767]; n->reg[1] += INCS[n->reg[5] >> 11 & 3]; n->ready = n->cyc + WAIT; }
static void dma(H6 *n) { u16 s = n->reg[0x10], d = n->reg[0x11], k = n->reg[0x12]; int si = n->reg[0xF] & 4 ? -1 : 1, di = n->reg[0xF] & 8 ? -1 : 1; do { if (!(d >> 15)) n->vram[d] = n->vram[s & 32767]; s += si; d += di; } while (k--); n->st |= 0x10; }
static void vdcw(H6 *n, int a, u8 v) { a &= 3; if (a == 0) { n->ar = v & 31; return; } if (a == 1) return; { int r = n->ar; if (r == 2) { WAITFOR(n); if (a == 2) n->vl = v; else { u16 w = n->vl | v << 8; if (n->reg[0] < 32768) n->vram[n->reg[0]] = w; n->reg[0] += INCS[n->reg[5] >> 11 & 3]; n->ready = n->cyc + WAIT - 2; } return; }
  n->reg[r] = a == 2 ? (n->reg[r] & 0xFF00) | v : (n->reg[r] & 255) | v << 8; if (r == 1 && a == 3) { WAITFOR(n); fetch(n); } if (r == 0x12 && a == 3) dma(n); if (r == 0x13) n->satb = 1; } }
static u8 vdcr(H6 *n, int a) { u8 v; a &= 3; if (a == 0) { v = n->st; n->st = 0; n->irqst &= ~2; return v; } if (a == 1) return 0; WAITFOR(n); v = a == 2 ? n->rbuf : n->rbuf >> 8; if (a == 3 && n->ar == 2) fetch(n); return v; }
static u8 joyr(H6 *n) { u8 v; int p = n->pad; if (n->padsel & 2) v = 0; else if (n->padsel & 1) v = ~(p >> 4) & 15; else v = ~p & 15; return 0x30 | v | (n->cd ? 0 : 0x80); }   /* pad: 1 I, 2 II, 4 SELECT, 8 RUN, 16 up, 32 right, 64 down, 128 left */
static u8 ior(H6 *n, int a) { if (a < 0x400) { n->cyc++; return vdcr(n, a); } if (a < 0x800) { n->cyc++; a &= 7; { u8 v = 255; if (a == 4) v = n->pal[n->palp & 511]; if (a == 5) { v = 0xFE | n->pal[n->palp & 511] >> 8; n->palp++; } return v; } }
  if (a < 0xC00) return 0; if (a < 0x1000) { i64 l = n->ton ? (n->tnext - n->cyc - 1) / 1024 : n->trel; return l & 127; } if (a < 0x1400) return joyr(n); if (a < 0x1800) return (a & 3) == 2 ? n->irqoff : (a & 3) == 3 ? n->irqst : 0; if ((a & 0x1FFF) == 0x1803) { n->bl = 0; return 0; } return 255; }
static void iow(H6 *n, int a, u8 v) { if (a < 0x400) { n->cyc++; vdcw(n, a, v); return; } if (a < 0x800) { n->cyc++; switch (a & 7) { case 0: n->vce = v; break; case 2: n->palp = (n->palp & 256) | v; break; case 3: n->palp = (n->palp & 255) | (v & 1) << 8; break; case 4: n->pal[n->palp] = (n->pal[n->palp] & 256) | v; break; case 5: n->pal[n->palp] = (n->pal[n->palp] & 255) | (v & 1) << 8; n->palp = (n->palp + 1) & 511; } return; }
  if (a < 0xC00) return; if (a < 0x1000) { if (a & 1) { if ((v & 1) && !n->ton) n->tnext = n->cyc + (n->trel + 1) * 1024; n->ton = v & 1; if (!n->ton) n->tnext = INT64_MAX; } else n->trel = v & 127; return; } if (a < 0x1400) { n->padsel = v; return; } if (a < 0x1800) { if ((a & 3) == 2) n->irqoff = v & 7; if ((a & 3) == 3) n->irqst &= ~4; return; } if (a == 0x1807 && v & 0x80) n->bl = 1; }
static inline u8 rd(H6 *n, u16 a) { u8 b = n->mpr[a >> 13]; a &= 8191; if (b == 0xF8) return n->ram[a]; if (b < 128) return n->rom[(b < n->banks ? b : b % n->banks) << 13 | a]; if (b == 255) return ior(n, a); if (b >= 0xF8 && b < 0xFC) return n->ram[a]; if (b == 0xF7 && n->cd && n->bl && a < 2048) return n->bram[a]; return 255; }
static inline void wr(H6 *n, u16 a, u8 v) { u8 b = n->mpr[a >> 13]; a &= 8191; if (b >= 0xF8 && b < 0xFC) n->ram[a] = v; else if (b == 255) iow(n, a, v); else if (b == 0xF7 && n->bl && a < 2048) n->bram[a] = v; }
#ifdef PROF
int64_t h6_prof[1 << 20]; uint16_t h6_ring[256]; uint8_t h6_rp; int h6_brk = -1, h6_brkn;
#endif
#define FC 1
#define FZ 2
#define FI 4
#define FD 8
#define FT 32
#define FV 64
#define FN 128
static void run(H6 *n, i64 until, int bench) { u8 A = n->A, X = n->X, Y = n->Y, S = n->SP, P = n->P; u16 PC = n->PC;
#define R(a) rd(n, a)
#define W(a, v) wr(n, a, v)
#define Z(x) n->ram[(u8)(x)]
#define NZ(v) (P = (P & ~(FN | FZ)) | ((v) & FN) | ((v) ? 0 : FZ))
#define PUSH(v) (n->ram[256 + S--] = (v))
#define POP() n->ram[256 + ++S]
#define F8() R(PC++)
#define ZP u8 a = F8();
#define ZPR u16 a = 0x2000 | F8();
#define ZPIR(r) u16 a = 0x2000 | (u8)(F8() + r);
#define ABS u16 a = F8(); a |= F8() << 8;
#define ABI(r) u16 a = F8(); a |= F8() << 8; a += r;
#define INX u8 z = F8() + X; u16 a = Z(z) | Z(z + 1) << 8;
#define IND u8 z = F8(); u16 a = Z(z) | Z(z + 1) << 8;
#define INY u8 z = F8(); u16 a = (Z(z) | Z(z + 1) << 8) + Y;
#define IMM u16 a = PC++;
#define ADC_(v) { u8 m = (v); int s = A + m + (P & FC); P = (P & ~(FC | FV)) | (s > 255) | ((~(A ^ m) & (A ^ s) & 0x80) >> 1); A = s; NZ(A); }
#define CMP_(r, v) { u8 m = (v); u8 d = (r) - m; P = (P & ~FC) | ((r) >= m); NZ(d); }
#define ALU(o, M) case o: { M ALUOP(R(a)); } break;
#define ALL9(o) ALU(o + 1, INX) ALU(o + 5, ZPR) ALU(o + 9, IMM) ALU(o + 13, ABS) ALU(o + 0x11, INY) ALU(o + 0x12, IND) ALU(o + 0x15, ZPIR(X)) ALU(o + 0x19, ABI(Y)) ALU(o + 0x1d, ABI(X))
#define RMW(o, M, E) case o: { M u8 v = R(a); E; W(a, v); } break;
#define RM4(o, E) RMW(o + 6, ZPR, E) RMW(o + 14, ABS, E) RMW(o + 0x16, ZPIR(X), E) RMW(o + 0x1e, ABI(X), E)
#define ASL_ { P = (P & ~FC) | v >> 7; v <<= 1; NZ(v); }
#define LSR_ { P = (P & ~FC) | (v & 1); v >>= 1; NZ(v); }
#define ROL_ { u8 c = P & FC; P = (P & ~FC) | v >> 7; v = v << 1 | c; NZ(v); }
#define ROR_ { u8 c = P & FC; P = (P & ~FC) | (v & 1); v = v >> 1 | c << 7; NZ(v); }
#define BR(o, c) case o: { signed char d = F8(); if (c) { PC += d; n->cyc += 2; } } break;
#define IMP(o, E) case o: { E; } break;
#define BLK(o, si, di) case o: { u16 s = F8(), d, l; s |= F8() << 8; d = F8(); d |= F8() << 8; l = F8(); l |= F8() << 8; u16 k = 0; n->cyc += 17; do { u8 b = R(s + (si)); W(d + (di), b); n->cyc += 6; k++; } while (k != l); } break;
  while (n->cyc < until && !n->bad) {
#ifdef PROF
    if (PC == h6_brk && !h6_brkn--) { n->bad = 1; n->badinfo = 0xDB << 16; break; } h6_ring[h6_rp++] = PC; i64 c0 = n->cyc; int pi = (n->mpr[PC >> 13] & 127) << 13 | (PC & 8191);
#endif
    u8 op = F8(); n->cyc += CY[op]; if (P & FT) { n->bad = 3; n->badinfo = PC; break; } switch (op) {
#define ALUOP(v) { A |= (v); NZ(A); }
      ALL9(0)
#undef ALUOP
#define ALUOP(v) { A &= (v); NZ(A); }
      ALL9(0x20)
#undef ALUOP
#define ALUOP(v) { A ^= (v); NZ(A); }
      ALL9(0x40)
#undef ALUOP
#define ALUOP(v) ADC_(v)
      ALL9(0x60)
#undef ALUOP
#define ALUOP(v) { A = (v); NZ(A); }
      ALL9(0xa0)
#undef ALUOP
#define ALUOP(v) CMP_(A, v)
      ALL9(0xc0)
#undef ALUOP
#define ALUOP(v) ADC_((u8)~(v))
      ALL9(0xe0)
#undef ALUOP
      RM4(0, ASL_) RM4(0x20, ROL_) RM4(0x40, LSR_) RM4(0x60, ROR_) RM4(0xc0, { v--; NZ(v); }) RM4(0xe0, { v++; NZ(v); })
      IMP(0x0a, { u8 v = A; ASL_ A = v; }) IMP(0x2a, { u8 v = A; ROL_ A = v; }) IMP(0x4a, { u8 v = A; LSR_ A = v; }) IMP(0x6a, { u8 v = A; ROR_ A = v; }) IMP(0x1a, A++; NZ(A)) IMP(0x3a, A--; NZ(A))
      case 0x81: { INX W(a, A); } break; case 0x85: { ZPR W(a, A); } break; case 0x8d: { ABS W(a, A); } break; case 0x91: { INY W(a, A); } break; case 0x92: { IND W(a, A); } break; case 0x95: { ZPIR(X) W(a, A); } break; case 0x99: { ABI(Y) W(a, A); } break; case 0x9d: { ABI(X) W(a, A); } break;
      case 0x84: { ZPR W(a, Y); } break; case 0x8c: { ABS W(a, Y); } break; case 0x94: { ZPIR(X) W(a, Y); } break; case 0x86: { ZPR W(a, X); } break; case 0x8e: { ABS W(a, X); } break; case 0x96: { ZPIR(Y) W(a, X); } break;
      case 0x64: { ZPR W(a, 0); } break; case 0x74: { ZPIR(X) W(a, 0); } break; case 0x9c: { ABS W(a, 0); } break; case 0x9e: { ABI(X) W(a, 0); } break;
#define LD(o, M, r) case o: { M r = R(a); NZ(r); } break;
      LD(0xa0, IMM, Y) LD(0xa4, ZPR, Y) LD(0xac, ABS, Y) LD(0xb4, ZPIR(X), Y) LD(0xbc, ABI(X), Y) LD(0xa2, IMM, X) LD(0xa6, ZPR, X) LD(0xae, ABS, X) LD(0xb6, ZPIR(Y), X) LD(0xbe, ABI(Y), X)
      case 0xe0: { IMM CMP_(X, R(a)) } break; case 0xe4: { ZPR CMP_(X, R(a)) } break; case 0xec: { ABS CMP_(X, R(a)) } break; case 0xc0: { IMM CMP_(Y, R(a)) } break; case 0xc4: { ZPR CMP_(Y, R(a)) } break; case 0xcc: { ABS CMP_(Y, R(a)) } break;
#define BIT_(v) { u8 m = (v); P = (P & ~(FN | FV | FZ)) | (m & 0xc0) | (A & m ? 0 : FZ); }
      case 0x24: { ZPR BIT_(R(a)) } break; case 0x2c: { ABS BIT_(R(a)) } break; case 0x34: { ZPIR(X) BIT_(R(a)) } break; case 0x3c: { ABI(X) BIT_(R(a)) } break; case 0x89: { IMM BIT_(R(a)) } break;
#define TST(o, M) case o: { u8 i = F8(); M { u8 m = R(a); P = (P & ~(FN | FV | FZ)) | (m & 0xc0) | (i & m ? 0 : FZ); } } break;
      TST(0x83, ZPR) TST(0xa3, ZPIR(X)) TST(0x93, ABS) TST(0xb3, ABI(X))
#define TS(o, M, E) case o: { M u8 m = R(a); P = (P & ~(FN | FV | FZ)) | (m & 0xc0); m = E; if (!m) P |= FZ; W(a, m); } break;
      TS(0x04, ZPR, m | A) TS(0x0c, ABS, m | A) TS(0x14, ZPR, m & ~A) TS(0x1c, ABS, m & ~A)
      BR(0x10, !(P & FN)) BR(0x30, P & FN) BR(0x50, !(P & FV)) BR(0x70, P & FV) BR(0x90, !(P & FC)) BR(0xb0, P & FC) BR(0xd0, !(P & FZ)) BR(0xf0, P & FZ) case 0x80: { signed char d = F8(); PC += d; } break;
      case 0x44: { signed char d = F8(); u16 r = PC - 1; PUSH(r >> 8); PUSH(r); PC += d; } break;
#define BB(k) case 0x0f + 16 * k: { ZP signed char d = F8(); if (!(Z(a) >> k & 1)) { PC += d; n->cyc += 2; } } break; case 0x8f + 16 * k: { ZP signed char d = F8(); if (Z(a) >> k & 1) { PC += d; n->cyc += 2; } } break; case 0x07 + 16 * k: { ZP Z(a) &= ~(1 << k); } break; case 0x87 + 16 * k: { ZP Z(a) |= 1 << k; } break;
      BB(0) BB(1) BB(2) BB(3) BB(4) BB(5) BB(6) BB(7)
      IMP(0x18, P &= ~FC) IMP(0x38, P |= FC) IMP(0x58, P &= ~FI) IMP(0x78, P |= FI) IMP(0xb8, P &= ~FV) IMP(0xd8, P &= ~FD) IMP(0xea, ) IMP(0x54, n->slow = 1) IMP(0xd4, n->slow = 0)
      IMP(0xaa, X = A; NZ(X)) IMP(0xa8, Y = A; NZ(Y)) IMP(0x8a, A = X; NZ(A)) IMP(0x98, A = Y; NZ(A)) IMP(0xba, X = S; NZ(X)) IMP(0x9a, S = X) IMP(0xe8, X++; NZ(X)) IMP(0xc8, Y++; NZ(Y)) IMP(0xca, X--; NZ(X)) IMP(0x88, Y--; NZ(Y))
      IMP(0x62, A = 0) IMP(0x82, X = 0) IMP(0xc2, Y = 0) IMP(0x22, { u8 t = A; A = X; X = t; }) IMP(0x42, { u8 t = A; A = Y; Y = t; }) IMP(0x02, { u8 t = X; X = Y; Y = t; })
      IMP(0x48, PUSH(A)) IMP(0x08, PUSH(P | 0x10)) IMP(0x68, A = POP(); NZ(A)) IMP(0x28, P = POP() & ~0x10) IMP(0xda, PUSH(X)) IMP(0x5a, PUSH(Y)) IMP(0xfa, X = POP(); NZ(X)) IMP(0x7a, Y = POP(); NZ(Y))
      case 0x4c: { ABS PC = a; } break; case 0x6c: { ABS PC = R(a) | R(a + 1) << 8; } break; case 0x7c: { ABI(X) PC = R(a) | R(a + 1) << 8; } break;
      case 0x20: { u16 a = F8(); PUSH(PC >> 8); PUSH(PC); a |= F8() << 8; PC = a; } break;
      case 0x60: { PC = POP(); PC |= POP() << 8; PC++; } break; case 0x40: { P = POP() & ~0x10; PC = POP(); PC |= POP() << 8; } break;
      case 0x03: n->cyc++; vdcw(n, 0, F8()); break; case 0x13: n->cyc++; vdcw(n, 2, F8()); break; case 0x23: n->cyc++; vdcw(n, 3, F8()); break;
      case 0x53: { u8 m = F8(); int i; for (i = 0; i < 8; i++) if (m >> i & 1) n->mpr[i] = A; } break; case 0x43: { u8 m = F8(); int i; for (i = 0; i < 8; i++) if (m >> i & 1) A = n->mpr[i]; } break;
      BLK(0x73, k, k) BLK(0xd3, k, 0) BLK(0xe3, k, k & 1) BLK(0xf3, k & 1, k) BLK(0xc3, -k, -k)
      default: n->bad = 1; n->badinfo = op << 16 | (u16)(PC - 1); }
#ifdef PROF
    h6_prof[pi] += n->cyc - c0;
#endif
    if (n->cyc >= n->next && !bench) { n->next += FRAME; n->frames++; if (n->pk && !--n->pk) n->ram[n->pa] = n->pv, n->pcyc = n->cyc; if (n->reg[5] & 8) { n->st |= 0x20; n->irqst |= 2; } }
    if (n->cyc >= n->tnext) { n->tnext += (n->trel + 1) * 1024; n->irqst |= 4; }
    if (n->irqst & ~n->irqoff && !(P & FI) && !bench) { int v = n->irqst & ~n->irqoff & 4 ? 0xFFFA : 0xFFF8; PUSH(PC >> 8); PUSH(PC); PUSH(P & ~0x10); P |= FI; PC = R(v) | R(v + 1) << 8; n->cyc += 8; } }
  n->A = A; n->X = X; n->Y = Y; n->SP = S; n->P = P; n->PC = PC; }
H6 *h6_new(const void *rom, int len) { H6 *n = calloc(1, sizeof *n); u8 *r = malloc(len); memcpy(r, rom, len); n->rom = r; n->banks = len >> 13; h6_reset(n); return n; }
void h6_reset(H6 *n) { memset(n->mpr, 0, 8); n->PC = n->rom[0x1FFE] | n->rom[0x1FFF] << 8; n->P = FI; n->SP = 255; n->next = n->cyc + FRAME; n->tnext = INT64_MAX; n->ton = 0; n->irqst = n->irqoff = 0; n->bad = 0; n->bl = 0; }
/* to the next blank. An interrupt taken just before it may carry the clock past it: then one instruction more finds it */
void h6_frames(H6 *n, int k) { while (k-- && !n->bad) { i64 f = n->frames; while (n->frames == f && !n->bad) run(n, n->cyc < n->next ? n->next : n->cyc + 1, 0); } }
/* a routine alone, interrupts off, to an opcode $DB */
void h6_bench(H6 *n, int pc) { n->mpr[0] = 255; n->mpr[1] = 0xF8; n->mpr[7] = 0; n->PC = pc; n->SP = 255; n->P = n->live ? 0 : FI; n->bad = 0; if (n->live) { n->reg[5] |= 8; n->irqoff = 5; n->irqst = 0; while (n->next <= n->cyc) n->next += FRAME; } run(n, n->cyc + 7159090LL * 1200, !n->live); if ((n->badinfo >> 16) != 0xDB) n->bad = 9; else n->bad = 0, n->badinfo = 0; }
void h6_cd(H6 *n, int on) { static const u8 h[8] = {'H','U','B','M',0,0xA0,0x10,0x80}; n->cd = on; memcpy(n->bram, h, 8); }   /* a CD unit is there, its backup RAM as after formatting: $8800 as Mesen writes it, the end stands as $A000 */
/* so many frames from now this byte of RAM is v: a button. h6_poked: when that was */
void h6_poke(H6 *n, int k, int a, int v) { n->pk = k; n->pa = a; n->pv = v; n->pcyc = 0; } int64_t h6_poked(H6 *n) { return n->pcyc; }
/* bench with the blank interrupt on */
void h6_live(H6 *n, int on) { n->live = on; }
int64_t h6_cycles(H6 *n) { return n->cyc; } uint16_t *h6_pal(H6 *n) { return n->pal; } int64_t h6_waits(H6 *n) { return n->vwaits; } uint8_t *h6_ram(H6 *n) { return n->ram; } uint16_t *h6_vram(H6 *n) { return n->vram; } uint8_t *h6_bram(H6 *n) { return n->bram; } int h6_pc(H6 *n) { return n->PC; } int h6_a(H6 *n) { return n->A; } void h6_seta(H6 *n, int a) { n->A = a; } void h6_setx(H6 *n, int a) { n->X = a; } void h6_sety(H6 *n, int a) { n->Y = a; } int h6_bad(H6 *n) { return n->bad | n->badinfo << 4; } void h6_mpr(H6 *n, int w, int b) { n->mpr[w] = b; } void h6_pad(H6 *n, int p) { n->pad = p; }
/* the picture as it stands, no scrolling, sprites over it. rgb: 3 bytes a point; gives the width and height */
int h6_pic(H6 *n, uint8_t *o, int *ph) { static const int cols[4] = {32, 64, 128, 128}; int bw = cols[n->reg[9] >> 4 & 3], w = ((n->reg[0xB] & 127) + 1) * 8, h = (n->reg[0xD] & 511) + 1, x, y, i; *ph = h;
  for (y = 0; y < h; y++) { u16 lp[1024]; u8 so[1024]; memset(so, 0, sizeof so); for (x = 0; x < w; x++) { u16 e = n->vram[y / 8 * bw + x / 8]; const u16 *t = n->vram + ((e & 4095) * 16 & 32767) + (y & 7); int b = 7 - (x & 7), c = (t[0] >> b & 1) | (t[0] >> (b + 8) & 1) << 1 | (t[8] >> b & 1) << 2 | (t[8] >> (b + 8) & 1) << 3; if (!(n->reg[5] & 128)) c = 0; lp[x] = c ? (e >> 12) * 16 + c : 0; }
    if (n->reg[5] & 64) for (i = 0; i < 64; i++) { const u16 *s = n->vram + (n->reg[0x13] & 32767) + 4 * i; int sy = (s[0] & 1023) - 64, sx = (s[1] & 1023) - 32, sh = 16 << (s[3] >> 12 & 3), sw = 16 << (s[3] >> 8 & 1), dy = y - sy, pt = s[2] >> 1 & 1023; if (sh == 128) sh = 64; if (dy < 0 || dy >= sh) continue; if (s[3] >> 15) dy = sh - 1 - dy; if (sw == 32) pt &= ~1; if (sh >= 32) pt &= ~2; if (sh == 64) pt &= ~4; pt += (dy >> 4) * 2;
        for (x = 0; x < sw; x++) { int dx = s[3] >> 11 & 1 ? sw - 1 - x : x, X = sx + x, c; const u16 *t = n->vram + ((pt + (dx >> 4)) * 64 & 32767) + (dy & 15); int b = 15 - (dx & 15); if (X < 0 || X >= w || so[X]) continue; c = (t[0] >> b & 1) | (t[16] >> b & 1) << 1 | (t[32] >> b & 1) << 2 | (t[48] >> b & 1) << 3; if (!c) continue; so[X] = 1; if (s[3] >> 7 & 1 || !lp[X]) lp[X] = 256 + (s[3] & 15) * 16 + c; } }
    for (x = 0; x < w; x++) { int c = n->pal[lp[x]]; *o++ = (c >> 3 & 7) * 255 / 7; *o++ = (c >> 6 & 7) * 255 / 7; *o++ = (c & 7) * 255 / 7; } }
  return w; }
