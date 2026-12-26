/* A fast 8-bit CPU loop in front of SameBoy, for programs that mostly compute. It runs instructions that touch only the cartridge, work RAM and high RAM,
   and stops before anything else can happen: any other address, halt/stop/ei/reti, or the next moment a vertical blank could come. SameBoy is then told how many
   cycles went by, so the display, its modes, DMA and interrupts keep SameBoy's own timing. An instruction that cannot be done here is left, not begun, for GB_run.
   SLOW=1 in the environment: everything through GB_run (the test: HASH=FILE writes a hash of the whole machine at every frame) */
static unsigned long long nfast, nslow, ncyc;
static void (*gb_wrote)(GB_gameboy_t *g, unsigned a);       /* after a write to the cartridge's RAM, if anybody wants to know */
#define U8 uint8_t
#define U16 uint16_t
/* 8 MHz units that can surely go by before a vertical blank */
static int gb_room(GB_gameboy_t *g) { int l = g->current_line, s = g->display_state; if (l < 143) return (143 - l) * 912; if (l == 144 && s != 13) return 0; if (l > 143) return (296 - l) * 912;
  if (s == 11) return -g->display_cycles; if (s == 22 || s == 33 || s == 36 || s == 31 || s == 43 || s == 9 || s == 28) return 0; return 100; }
static void gb_pass(GB_gameboy_t *g, unsigned m) { unsigned n = g->cgb_double_speed ? m * 4 : m * 8; int d = g->div_cycles + m * 4; if (d > 0 && g->div_state == 0) { d -= 3; g->div_state = 1; } if (d > 0) { int k = (d + 3) / 4; g->div_counter += k * 4; d -= k * 4; g->div_state = 2; } g->div_cycles = d; g->double_speed_alignment += n; g->cycles_since_last_sync += n; g->cycles_since_run = n; ncyc += n;
  while (n) { int c = 912 - g->cycles_for_line * 2 - g->display_cycles; if (c < 8) c = 8; if ((unsigned)c > n) c = n; GB_display_run(g, c, false); n -= c; } }
static bool gb_fast(GB_gameboy_t *g) {
  U8 *io = g->io_registers; const U8 pend = g->interrupt_enable & io[GB_IO_IF] & 0x1F;
  if (g->stopped || g->ime_toggle || g->halt_bug || g->just_halted || g->hdma_on || g->hdma_on_hblank || g->speed_switch_countdown || g->speed_switch_halt_countdown || g->speed_switch_freeze || !g->boot_rom_finished
   || !(io[GB_IO_LCDC] & 0x80) || (io[GB_IO_TAC] & 4) || (io[GB_IO_SC] & 0x80) || GB_is_dma_active(g) || g->dma_restarting || g->wy_check_scheduled || !g->joypad_is_stable || g->inputs_changed || (g->ime && ((g->interrupt_enable & 0x1E) || pend)) || (g->halted && pend)) return false;
  int lim = gb_room(g) / (g->cgb_double_speed ? 4 : 8); if (lim < 8) return false;
  if (g->halted) { if (g->interrupt_enable & 0x1E) return false; gb_pass(g, lim); return true; }
  const U8 *rp[16] = {0}; U8 *wp[16] = {0}; const U8 *rom = g->rom; const unsigned rm = g->rom_size - 1; unsigned i;
#define MAPROM do { const U8 *q = rom + ((g->mbc_rom_bank * 0x4000u) & rm) - 0x4000; rp[4] = rp[5] = rp[6] = rp[7] = q; } while (0)
#define MAPRAM do { U8 *q = g->mbc_ram_enable && g->mbc_ram_size ? g->mbc_ram + ((g->mbc_ram_bank * 0x2000u) & (g->mbc_ram_size - 1)) - 0xA000 : 0; rp[10] = rp[11] = wp[10] = wp[11] = q; } while (0)
  for (i = 0; i < 4; i++) rp[i] = rom + ((g->mbc_rom0_bank * 0x4000u) & rm); MAPROM; MAPRAM; rp[12] = wp[12] = g->ram - 0xC000; rp[13] = wp[13] = g->ram + g->cgb_ram_bank * 0x1000 - 0xD000;
  U8 *hr = g->hram; int t = 0; lim -= 6; U16 pc = g->pc, sp = g->sp, p0; U8 a = g->af >> 8, f = g->af, b = g->bc >> 8, c = g->bc, d = g->de >> 8, e = g->de, h = g->hl >> 8, l = g->hl; unsigned x, y, ad; U8 v; bool off = false;
#define HL ((U16)(h << 8 | l))
#define BC ((U16)(b << 8 | c))
#define DE ((U16)(d << 8 | e))
#define SHL(z) do { U16 z_ = (z); h = z_ >> 8; l = z_; } while (0)
#define SBC_(z) do { U16 z_ = (z); b = z_ >> 8; c = z_; } while (0)
#define SDE(z) do { U16 z_ = (z); d = z_ >> 8; e = z_; } while (0)
#define RD(to, at) do { unsigned q_ = (U16)(at); const U8 *p_ = rp[q_ >> 12]; if (__builtin_expect(p_ != 0, 1)) to = p_[q_]; else if (q_ >= 0xFF80 && q_ != 0xFFFF) to = hr[q_ - 0xFF80]; else goto leave; } while (0)
#define WR(at, z) do { unsigned q_ = (U16)(at); U8 *p_ = wp[q_ >> 12]; U8 w_ = (z); if (__builtin_expect(p_ != 0, 1)) { p_[q_] = w_; if (__builtin_expect(gb_wrote != 0, 0) && (q_ >> 13) == 5) gb_wrote(g, q_); } else if (q_ >= 0xFF80 && q_ != 0xFFFF) hr[q_ - 0xFF80] = w_; else if (q_ < 0x6000) { \
    if (q_ < 0x2000) { g->mbc_ram_enable = w_ == 0x0A; MAPRAM; } else if (q_ < 0x4000) { if (q_ < 0x3000) g->mbc5.rom_bank_low = w_; else g->mbc5.rom_bank_high = w_; g->mbc_rom_bank = g->mbc5.rom_bank_low | g->mbc5.rom_bank_high << 8; MAPROM; } \
    else { g->mbc5.ram_bank = w_; g->mbc_ram_bank = g->mbc5.ram_bank; MAPRAM; } } else goto leave; } while (0)
#define IMM(to) RD(to, pc); pc++
#define ADDX(z, cy) do { v = (z); x = a + v + (cy); f = (!(x & 0xFF)) << 7 | ((a ^ v ^ x) & 0x10) << 1 | (x & 0x100) >> 4; a = x; } while (0)
#define SUBX(z, cy, keep) do { v = (z); x = a - v - (cy); f = (!(x & 0xFF)) << 7 | 0x40 | ((a ^ v ^ x) & 0x10) << 1 | (x & 0x100) >> 4; if (keep) a = x; } while (0)
#define ALU(k, z) switch (k) { case 0: ADDX(z, 0); break; case 1: ADDX(z, f >> 4 & 1); break; case 2: SUBX(z, 0, 1); break; case 3: SUBX(z, f >> 4 & 1, 1); break; case 4: a &= (z); f = (!a) << 7 | 0x20; break; case 5: a ^= (z); f = (!a) << 7; break; case 6: a |= (z); f = (!a) << 7; break; default: SUBX(z, 0, 0); }
#define INC(r) do { r++; f = (f & 0x10) | (!r) << 7 | (!(r & 15)) << 5; } while (0)
#define DEC(r) do { r--; f = (f & 0x10) | 0x40 | (!r) << 7 | ((r & 15) == 15) << 5; } while (0)
#define ADDHL(z) do { y = (z); x = HL + y; f = (f & 0x80) | (((HL ^ y ^ x) >> 12 & 1) << 5) | (x >> 16 & 1) << 4; SHL(x); t += 2; } while (0)
#define ROW(o, r) case o: r = b; t++; break; case o + 1: r = c; t++; break; case o + 2: r = d; t++; break; case o + 3: r = e; t++; break; case o + 4: r = h; t++; break; case o + 5: r = l; t++; break; case o + 6: RD(r, HL); t += 2; break; case o + 7: r = a; t++; break;
#define AROW(o, k) case o: ALU(k, b); t++; break; case o + 1: ALU(k, c); t++; break; case o + 2: ALU(k, d); t++; break; case o + 3: ALU(k, e); t++; break; case o + 4: ALU(k, h); t++; break; case o + 5: ALU(k, l); t++; break; case o + 6: RD(y, HL); ALU(k, y); t += 2; break; case o + 7: ALU(k, a); t++; break;
#define JR(cond) IMM(v); if (cond) { pc += (int8_t)v; t += 3; } else t += 2; break
#define PEEK16 RD(x, pc); RD(y, pc + 1); ad = x | y << 8; pc += 2
#define JP(cond) PEEK16; if (cond) { pc = ad; t += 4; } else t += 3; break
#define PUSH16(z) y = (z); WR(sp - 1, y >> 8); WR(sp - 2, y); sp -= 2
#define CALL(cond) PEEK16; if (cond) { PUSH16(pc); pc = ad; t += 6; } else t += 3; break
#define RET(cond, n) if (cond) { RD(x, sp); RD(y, sp + 1); sp += 2; pc = x | y << 8; t += n; } else t += 2; break
#define RST(n) PUSH16(pc); pc = n; t += 4; break
#define POP(hi, lo, mask) RD(x, sp); RD(y, sp + 1); lo = x & mask; hi = y; sp += 2; t += 3; break
  while (t < lim) { U8 op; p0 = pc; RD(op, pc); pc++; nfast++;
    switch (op) {
    case 0x00: t++; break;
    case 0x01: PEEK16; SBC_(ad); t += 3; break; case 0x11: PEEK16; SDE(ad); t += 3; break; case 0x21: PEEK16; SHL(ad); t += 3; break; case 0x31: PEEK16; sp = ad; t += 3; break;
    case 0x02: WR(BC, a); t += 2; break; case 0x12: WR(DE, a); t += 2; break; case 0x22: WR(HL, a); SHL(HL + 1); t += 2; break; case 0x32: WR(HL, a); SHL(HL - 1); t += 2; break;
    case 0x0A: RD(a, BC); t += 2; break; case 0x1A: RD(a, DE); t += 2; break; case 0x2A: RD(a, HL); SHL(HL + 1); t += 2; break; case 0x3A: RD(a, HL); SHL(HL - 1); t += 2; break;
    case 0x03: SBC_(BC + 1); t += 2; break; case 0x13: SDE(DE + 1); t += 2; break; case 0x23: SHL(HL + 1); t += 2; break; case 0x33: sp++; t += 2; break;
    case 0x0B: SBC_(BC - 1); t += 2; break; case 0x1B: SDE(DE - 1); t += 2; break; case 0x2B: SHL(HL - 1); t += 2; break; case 0x3B: sp--; t += 2; break;
    case 0x04: INC(b); t++; break; case 0x0C: INC(c); t++; break; case 0x14: INC(d); t++; break; case 0x1C: INC(e); t++; break; case 0x24: INC(h); t++; break; case 0x2C: INC(l); t++; break; case 0x3C: INC(a); t++; break;
    case 0x05: DEC(b); t++; break; case 0x0D: DEC(c); t++; break; case 0x15: DEC(d); t++; break; case 0x1D: DEC(e); t++; break; case 0x25: DEC(h); t++; break; case 0x2D: DEC(l); t++; break; case 0x3D: DEC(a); t++; break;
    case 0x34: { U8 z; RD(z, HL); if (h < 0x80) goto leave; { U8 k = z + 1; WR(HL, k); } INC(z); t += 3; } break;
    case 0x35: { U8 z; RD(z, HL); if (h < 0x80) goto leave; { U8 k = z - 1; WR(HL, k); } DEC(z); t += 3; } break;
    case 0x06: IMM(b); t += 2; break; case 0x0E: IMM(c); t += 2; break; case 0x16: IMM(d); t += 2; break; case 0x1E: IMM(e); t += 2; break; case 0x26: IMM(h); t += 2; break; case 0x2E: IMM(l); t += 2; break; case 0x3E: IMM(a); t += 2; break;
    case 0x36: IMM(v); WR(HL, v); t += 3; break;
    case 0x07: a = a << 1 | a >> 7; f = (a & 1) << 4; t++; break; case 0x0F: f = (a & 1) << 4; a = a >> 1 | a << 7; t++; break;
    case 0x17: v = a >> 7; a = a << 1 | (f >> 4 & 1); f = v << 4; t++; break; case 0x1F: v = a & 1; a = a >> 1 | (f >> 4 & 1) << 7; f = v << 4; t++; break;
    case 0x08: PEEK16; WR(ad, sp); WR(ad + 1, sp >> 8); t += 5; break;
    case 0x09: ADDHL(BC); break; case 0x19: ADDHL(DE); break; case 0x29: ADDHL(HL); break; case 0x39: ADDHL(sp); break;
    case 0x18: JR(1); case 0x20: JR(!(f & 0x80)); case 0x28: JR(f & 0x80); case 0x30: JR(!(f & 0x10)); case 0x38: JR(f & 0x10);
    case 0x27: { unsigned r = a; if (f & 0x40) { if (f & 0x20) r = (r - 6) & 0xFF; if (f & 0x10) r -= 0x60; } else { if ((f & 0x20) || (r & 15) > 9) r += 6; if ((f & 0x10) || r > 0x9F) r += 0x60; } f &= 0x50; if (r & 0x100) f |= 0x10; a = r; if (!a) f |= 0x80; t++; } break;
    case 0x2F: a = ~a; f |= 0x60; t++; break; case 0x37: f = (f & 0x80) | 0x10; t++; break; case 0x3F: f = (f & 0x90) ^ 0x10; t++; break;
    ROW(0x40, b) ROW(0x48, c) ROW(0x50, d) ROW(0x58, e)
    case 0x60: h = b; t++; break; case 0x61: h = c; t++; break; case 0x62: h = d; t++; break; case 0x63: h = e; t++; break; case 0x64: t++; break; case 0x65: h = l; t++; break; case 0x66: RD(h, HL); t += 2; break; case 0x67: h = a; t++; break;
    ROW(0x68, l) ROW(0x78, a)
    case 0x70: WR(HL, b); t += 2; break; case 0x71: WR(HL, c); t += 2; break; case 0x72: WR(HL, d); t += 2; break; case 0x73: WR(HL, e); t += 2; break; case 0x74: WR(HL, h); t += 2; break; case 0x75: WR(HL, l); t += 2; break; case 0x77: WR(HL, a); t += 2; break;
    AROW(0x80, 0) AROW(0x88, 1) AROW(0x90, 2) AROW(0x98, 3) AROW(0xA0, 4) AROW(0xA8, 5) AROW(0xB0, 6) AROW(0xB8, 7)
#define AIMM(o, k) case o: IMM(y); ALU(k, y); t += 2; break;
    AIMM(0xC6, 0) AIMM(0xCE, 1) AIMM(0xD6, 2) AIMM(0xDE, 3) AIMM(0xE6, 4) AIMM(0xEE, 5) AIMM(0xF6, 6) AIMM(0xFE, 7)
    case 0xC0: RET(!(f & 0x80), 5); case 0xC8: RET(f & 0x80, 5); case 0xD0: RET(!(f & 0x10), 5); case 0xD8: RET(f & 0x10, 5); case 0xC9: RET(1, 4);
    case 0xC2: JP(!(f & 0x80)); case 0xCA: JP(f & 0x80); case 0xD2: JP(!(f & 0x10)); case 0xDA: JP(f & 0x10); case 0xC3: JP(1); case 0xE9: pc = HL; t++; break;
    case 0xC4: CALL(!(f & 0x80)); case 0xCC: CALL(f & 0x80); case 0xD4: CALL(!(f & 0x10)); case 0xDC: CALL(f & 0x10); case 0xCD: CALL(1);
    case 0xC7: RST(0); case 0xCF: RST(8); case 0xD7: RST(0x10); case 0xDF: RST(0x18); case 0xE7: RST(0x20); case 0xEF: RST(0x28); case 0xF7: RST(0x30); case 0xFF: RST(0x38);
    case 0xC1: POP(b, c, 0xFF); case 0xD1: POP(d, e, 0xFF); case 0xE1: POP(h, l, 0xFF); case 0xF1: POP(a, f, 0xF0);
    case 0xC5: PUSH16(BC); t += 4; break; case 0xD5: PUSH16(DE); t += 4; break; case 0xE5: PUSH16(HL); t += 4; break; case 0xF5: PUSH16(a << 8 | f); t += 4; break;
    case 0xE0: IMM(v); if (v < 0x80 || v == 0xFF) goto leave; hr[v - 0x80] = a; t += 3; break; case 0xF0: IMM(v); if (v < 0x80 || v == 0xFF) goto leave; a = hr[v - 0x80]; t += 3; break;
    case 0xE2: if (c < 0x80 || c == 0xFF) goto leave; hr[c - 0x80] = a; t += 2; break; case 0xF2: if (c < 0x80 || c == 0xFF) goto leave; a = hr[c - 0x80]; t += 2; break;
    case 0xEA: PEEK16; WR(ad, a); t += 4; break; case 0xFA: PEEK16; RD(a, ad); t += 4; break;
    case 0xE8: case 0xF8: IMM(v); y = (U16)(int8_t)v; x = sp + y; f = (((sp & 15) + (y & 15)) > 15) << 5 | (((sp & 255) + (y & 255)) > 255) << 4; if (op == 0xE8) { sp = x; t += 4; } else { SHL(x); t += 3; } break;
    case 0xF9: sp = HL; t += 2; break; case 0xF3: g->ime = false; t++; break;
    case 0xCB: { U8 o, z, cy; IMM(o); switch (o & 7) { case 0: z = b; break; case 1: z = c; break; case 2: z = d; break; case 3: z = e; break; case 4: z = h; break; case 5: z = l; break; case 6: RD(z, HL); break; default: z = a; }
      if (o >= 0x40 && o < 0x80) { f = (f & 0x10) | 0x20 | (!(z >> (o >> 3 & 7) & 1)) << 7; t += (o & 7) == 6 ? 3 : 2; break; } U8 nf = f;
      if (o >= 0xC0) z |= 1 << (o >> 3 & 7); else if (o >= 0x80) z &= ~(1 << (o >> 3 & 7));
      else { switch (o >> 3) { case 0: cy = z >> 7; z = z << 1 | cy; break; case 1: cy = z & 1; z = z >> 1 | cy << 7; break; case 2: cy = z >> 7; z = z << 1 | (f >> 4 & 1); break; case 3: cy = z & 1; z = z >> 1 | (f >> 4 & 1) << 7; break;
          case 4: cy = z >> 7; z <<= 1; break; case 5: cy = z & 1; z = (z >> 1) | (z & 0x80); break; case 6: cy = 0; z = z << 4 | z >> 4; break; default: cy = z & 1; z >>= 1; } nf = (!z) << 7 | cy << 4; }
      switch (o & 7) { case 0: b = z; break; case 1: c = z; break; case 2: d = z; break; case 3: e = z; break; case 4: h = z; break; case 5: l = z; break; case 6: if (h < 0x80) goto leave; WR(HL, z); t += 2; break; default: a = z; } f = nf; t += 2; } break;
    default: goto leave; } continue;
  leave: pc = p0; nfast--; off = true; break; }
  g->pc = pc; g->sp = sp; g->af = a << 8 | f; g->bc = BC; g->de = DE; g->hl = HL; if (t) gb_pass(g, t); return t && !off; /* off: the instruction at pc is for GB_run */ }
static void gb_step(GB_gameboy_t *g) { static int slow = -1; if (slow < 0) slow = getenv("SLOW") != 0; if (!slow && gb_fast(g)) return; nslow++; ncyc += GB_run(g); }
/* everything the program can see, once a frame */
static void gb_hash(GB_gameboy_t *g, unsigned long fr) { static FILE *o; static int on = -1; if (on < 0) { char *n = getenv("HASH"); on = n != 0; if (on) o = fopen(n, "w"); } if (!on) return; uint64_t k = 1469598103934665603ull;
#define MIX(p, n) for (size_t i = 0; i < (size_t)(n); i++) k = (k ^ ((const U8 *)(p))[i]) * 1099511628211ull
  U8 m[] = {g->ime, g->halted, g->cgb_double_speed, g->current_line, g->io_registers[GB_IO_STAT], g->io_registers[GB_IO_IF], g->interrupt_enable, g->mbc_ram_bank}; MIX(m, sizeof m); MIX(&g->mbc_rom_bank, 2); MIX(g->registers, 10); MIX(&g->pc, 2); MIX(&g->div_counter, 2); MIX(&ncyc, 8);
  MIX(g->ram, g->ram_size); MIX(g->vram, g->vram_size); MIX(g->mbc_ram, g->mbc_ram_size); MIX(g->hram, 127); MIX(g->oam, 160); fprintf(o, "%lu %016llx %04x\n", fr, (unsigned long long)k, g->pc); fflush(o); }
