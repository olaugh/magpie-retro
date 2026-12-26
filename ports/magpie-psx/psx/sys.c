/* The PlayStation's own chips: start, interrupts, clock, disc, pad, memory cards, the way to the video chip. See hw.h */
#include "hw.h"
#include "libc.h"
volatile u32 field_at; extern char __bss_end[], vector[], vector_end[]; volatile u32 fields; void (*volatile at_field)(void);
#ifndef RAM_TOP
#define RAM_TOP (0x80200000u - 6144)    /* the stack lies above */
#endif
static u32 at_, low_ = 0x80000100u; static volatile u32 high_, past_; static u32 last_; static u32 mask_;
#define SR(x) __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop" : : "r"(x))
static inline u32 off(void) { u32 s; __asm__ volatile("mfc0 %0, $12\n\tnop" : "=r"(s)); SR(s & ~1u); return s; }
#define ON(s) SR(s)
#define I_STAT R16(0x1070)
#define I_MASK R16(0x1074)
/* ---- memory ---- */
void *room(u32 n) { u32 a = at_; n = (n + 7) & ~7u; if (n > RAM_TOP - at_) { out("no room for %lu, %lu left", n, RAM_TOP - at_); return 0; } at_ += n; return (void *)a; }
u32 room_left(void) { return RAM_TOP - at_; } u32 room_mark(void) { return at_; } void room_back(u32 m) { at_ = m; }
u32 low_left(void) { return 0x80010000u - low_; } void *low_room(u32 n) { u32 a = low_; n = (n + 7) & ~7u; if (n > low_left()) return 0; low_ += n; return (void *)a; }
/* ---- time: timer 2 counts an eighth of the clock in 16 bits, 15 ms; its overflow is an interrupt ---- */
static u32 low32(u32 *h) { u32 s = off(), c = R16(0x1120), hi = past_, hh = high_; if ((I_STAT & 64) && c < 0x8000) { hi += 0x10000; if (!hi) hh++; } ON(s); *h = hh; return hi | c; }
u64 count64(void) { u32 h, l = low32(&h); return (u64)h << 32 | l; }
u32 now_us(void) { return (u32)(count64() * 10000 / 42336); } u32 now_ms(void) { return (u32)(count64() * 10 / 42336); }
/* ---- texts out ---- */
void out(const char *f, ...) { static char b[700]; va_list a; char *p = b; va_start(a, f); vsprintf(b, f, a); va_end(a); while (*p) R8(0x2080) = *p++; R8(0x2080) = '\n'; }
void crash(const char *why) { out("CRASH %s", why); off(); for (;;) ; }
extern u32 regs_[]; void crashed(u32 cause, u32 epc, u32 bad, u32 ra) { int i; out("EXCEPTION %lu at %08lx, address %08lx, called from %08lx, stack %08lx", cause >> 2 & 31, epc, bad, ra, regs_[29]); for (i = 0; i < 16; i++) out("r%d %08lx", i, regs_[i]); for (;;) ; }
/* ---- the disc ---- */
#define CD(i) R8(0x1800 + (i))
volatile u32 cd_got; volatile u8 cd_state; u32 cd_again; static volatile u8 cd_int, cd_resp[16]; static volatile u32 cd_at; static u8 *cd_to; static u32 cd_n, cd_first, cd_since;
static void bank(u8 b) { CD(0) = b; }
static void cd_dma(void *to, u32 words) { R32(0x10B0) = (u32)to & 0x1FFFFF; R32(0x10B4) = words | 0x10000; R32(0x10B8) = 0x11000000; while (R32(0x10B8) & 0x01000000) ; }
static u8 bcd(u8 v) { return v / 10 << 4 | v % 10; } static u32 dec(u8 v) { return (v >> 4) * 10 + (v & 15); }
static void sector(void) { static u32 h[3]; u32 lba, n; const u8 *b = (const u8 *)h; int t = 100000; bank(0); CD(3) = 0; CD(3) = 0x80; while (!(CD(0) & 0x40) && --t) ; if (!t) { cd_state = 2; return; } cd_dma(h, 3); lba = (dec(b[0]) * 60 + dec(b[1])) * 75 + dec(b[2]) - 150;
  if (cd_state != 1 || lba < cd_at) { CD(3) = 0; return; } if (lba > cd_at) { cd_state = 2; CD(3) = 0; return; }
  n = cd_n - cd_got; if (n >= 2048) { cd_dma(cd_to + cd_got, 512); cd_got += 2048; } else { static u32 last[512]; cd_dma(last, 512); memcpy(cd_to + cd_got, last, n); cd_got += n; } CD(3) = 0; cd_at = lba + 1; if (cd_got >= cd_n) cd_state = 0; }
static void cd_irq(void) { u8 old = CD(0) & 3, k, i; bank(1); k = CD(3) & 7; if (k) { bank(1); for (i = 0; i < 16 && (CD(0) & 0x20); i++) cd_resp[i] = CD(1); bank(1); CD(3) = 7; if (k == 1) sector(); else { if (k == 5 && cd_state == 1) cd_state = 2; cd_int = k; } } bank(old); }
static u8 cd_answer(u32 ms) { u32 t = now_ms(); while (!cd_int) if (now_ms() - t > ms) return 0; { u8 k = cd_int; cd_int = 0; return k; } }
static u8 command(u8 c, const u8 *p, u8 n) { u32 s = off(); cd_int = 0; bank(1); CD(3) = 0x40; bank(0); while (n--) CD(2) = *p++; CD(1) = c; ON(s); return cd_answer(3000); }
u8 cd_start(void) { u8 k; R32(0x1018) = 0x00020943; R32(0x1020) = 0x1325; bank(0); CD(3) = 0; bank(1); CD(2) = 0; CD(3) = 0x1F; bank(1); CD(2) = 7; R32(0x10F0) |= 0x8000; R32(0x10B8) = 0; I_STAT = (u16)~4; mask_ |= 4; I_MASK = mask_; k = command(0x0A, 0, 0); if (k != 3) return 0; if (cd_answer(6000) != 2) return 0; return 1; }
static void cd_go(void) { u8 m = 0xA0, p[3]; u32 l; cd_state = 0; l = cd_first + cd_got / 2048; cd_at = l; l += 150; p[0] = bcd(l / 4500); p[1] = bcd(l / 75 % 60); p[2] = bcd(l % 75); command(0x02, p, 3); command(0x0E, &m, 1); cd_state = 1; cd_since = now_ms(); if (command(0x06, 0, 0) != 3 && cd_state == 1) cd_state = 2; }
void cd_stop(void) { u8 s = cd_state; cd_state = 0; if (command(0x09, 0, 0) == 3) cd_answer(3000); (void)s; }
void cd_begin(void *to, u32 at, u32 n) { cd_to = to; cd_first = at; cd_n = n; cd_got = 0; if (!n) { cd_state = 0; return; } cd_go(); }
/* goes on with what failed; 0 while it reads, 1 done, 2 given up */
u8 cd_wait(void) { static u32 last; static u8 bad; if (cd_got != last) { last = cd_got; cd_since = now_ms(); bad = 0; } if (cd_state == 0) { last = 0; bad = 0; return 1; } if (cd_state == 2 || now_ms() - cd_since > 4000) { cd_again++; cd_stop(); if (++bad > 8) { bad = 0; return 2; } cd_go(); } return 0; }
u8 cd_read(void *to, u32 at, u32 n) { u8 k; cd_begin(to, at, n); while (!(k = cd_wait())) ; cd_stop(); return k == 1; }
#define FILES 23        /* tools/mkdisc.py puts the list there */
static RomFile files[16];
const RomFile *rom_file(const char *name) { int i; if (!files[0].name[0]) cd_read(files, FILES, sizeof files); for (i = 0; i < 16 && files[i].name[0]; i++) if (!strcmp(files[i].name, name)) return &files[i]; return 0; }
/* ---- pads and memory cards: one serial line ---- */
#define SIO_DATA R8(0x1040)
#define SIO_STAT R16(0x1044)
#define SIO_CTRL R16(0x104A)
volatile u16 pad_now; volatile u8 pad_there; static u16 ring[64]; static volatile u8 rin, rout, sio_busy;
#ifdef ROBOT
extern u16 robot_keys(void);
#endif
static inline u16 ticks(void) { return R16(0x1120); }
static void pause_(u16 n) { u16 t = ticks(); while ((u16)(ticks() - t) < n) ; }          /* in 0.24 us */
static void sio_open(u8 slot) { SIO_CTRL = 0x40; R16(0x1048) = 0x000D; R16(0x104E) = 0x88; SIO_CTRL = slot ? 0x3003 : 0x1003; (void)SIO_DATA; while (SIO_STAT & 2) (void)SIO_DATA; }          /* Mednafen's model takes in no byte before the first was read */
static void sio_close(void) { SIO_CTRL = 0; }
static int sio_byte(u8 b, u16 ack) { u8 r; u16 t = ticks(); while (!(SIO_STAT & 1)) if ((u16)(ticks() - t) > 2000) return -1; I_STAT = (u16)~0x80; SIO_DATA = b; t = ticks(); while (!(SIO_STAT & 2)) if ((u16)(ticks() - t) > 2000) return -1; r = SIO_DATA; if (!ack) return r;
  t = ticks(); while (!(I_STAT & 0x80)) if ((u16)(ticks() - t) > ack) return r | 0x100; t = ticks(); while (SIO_STAT & 0x80) if ((u16)(ticks() - t) > 500) break; SIO_CTRL |= 0x10; I_STAT = (u16)~0x80; return r; }     /* + 256: no acknowledgement */
static void pad_poll(void) { static u16 was; u16 k = 0; int r, i, id = 0, lo = 255, hi = 255; pad_there = 0; sio_open(0); pause_(85); r = sio_byte(1, 420); if (r >= 0 && !(r & 0x100)) { id = sio_byte(0x42, 420); if (id >= 0 && !(id & 0x100)) { r = sio_byte(0, 420); if (r == 0x5A) { lo = sio_byte(0, 420); if (!(lo & 0x100)) { hi = sio_byte(0, 0); i = id >> 4; if (i == 4 || i == 5 || i == 7) { k = ~(lo | hi << 8); pad_there = 1; } } } } } sio_close();
#ifdef ROBOT
  k = robot_keys(); pad_there = 1;
#endif
  pad_now = k; if (k != was) { u8 n = (rin + 1) & 63; if (n != rout) { ring[rin] = k; rin = n; was = k; } } }
u8 pad_next(u16 *k) { if (rout == rin) return 0; *k = ring[rout]; rout = (rout + 1) & 63; return 1; }
#define TALK(b) { r = sio_byte(b, 3000); if (r < 0 || (r & 0x100)) goto none; }
u8 card_read(u8 slot, u16 s, u8 *to) { int r, i; u8 x = (s >> 8) ^ s, e = CARD_BAD; sio_busy = 1; sio_open(slot); pause_(200); r = sio_byte(0x81, 600); if (r < 0 || (r & 0x100)) { e = CARD_NONE; goto none; } TALK(0x52) TALK(0) if (r != 0x5A) goto none; TALK(0) if (r != 0x5D) goto none; TALK(s >> 8) TALK(s & 255)
  r = sio_byte(0, 20000); if (r != 0x5C) goto none; TALK(0) TALK(0) if (r != s >> 8) goto none; TALK(0) if (r != (s & 255)) goto none; for (i = 0; i < 128; i++) { TALK(0) to[i] = r; x ^= r; } TALK(0) if (r != x) goto none; r = sio_byte(0, 0); if (r == 0x47) e = 0;
none: sio_close(); sio_busy = 0; return e; }
u8 card_write(u8 slot, u16 s, const u8 *from) { int r, i; u8 x = (s >> 8) ^ s, e = CARD_BAD; sio_busy = 1; sio_open(slot); pause_(200); r = sio_byte(0x81, 600); if (r < 0 || (r & 0x100)) { e = CARD_NONE; goto none; } TALK(0x57) TALK(0) if (r != 0x5A) goto none; TALK(0) if (r != 0x5D) goto none; TALK(s >> 8) TALK(s & 255)
  for (i = 0; i < 128; i++) { TALK(from[i]) x ^= from[i]; } TALK(x) TALK(0) if (r != 0x5C) goto none; TALK(0) if (r != 0x5D) goto none; r = sio_byte(0, 0); if (r == 0x47) e = 0;
none: sio_close(); sio_busy = 0; return e; }
/* ---- the video chip ---- */
/* A list for the picture that is on the screen. In the mode of 480 lines a picture comes in two halves, the even lines and the odd ones a sixtieth of a second later, and there is no room for a second picture: what is drawn between the
   halves is seen as every other line of the new over the old. So a list waits (gpu_latch) until the beam has passed the last line that it changes in the second half; from there it has time until the beam comes to the first in the next half */
#define SECOND 0x2000           /* the video chip's status in the picture's interrupt before a second half */
#define T1(mode, at) { R16(0x1114) = mode; R16(0x1118) = at; }
static const void *volatile latch_; static u16 latch_line; static volatile u8 second_;
static void arm(u16 lines) { T1(0x0110, lines ? lines : 1) I_STAT = (u16)~32; }
static void kick(void) { const void *l = latch_; if (!l) return; while (R32(0x10A8) & 0x01000000) ; while (!(GP1 & 0x10000000)) ; GP1 = 0x04000002; R32(0x10A0) = (u32)l & 0x1FFFFF; R32(0x10A4) = 0; R32(0x10A8) = 0x01000401; latch_ = 0; }
/* the bit turns over 0.4 ms after the interrupt: an interrupt that comes late may find it turned, so what it says counts when it says it three times */
static void halves(void) { static u8 miss; u8 b = (GP1 & SECOND) != 0; second_ ^= 1; if (b == second_) miss = 0; else if (++miss > 2) { second_ = b; miss = 0; } }
u8 gpu_busy(void) { return latch_ != 0 || (R32(0x10A8) & 0x01000000); }
void gpu_wait(void) { while (latch_) ; while (R32(0x10A8) & 0x01000000) ; while (!(GP1 & 0x10000000)) ; }
void gpu_list(const void *l) { gpu_wait(); GP1 = 0x04000002; R32(0x10A0) = (u32)l & 0x1FFFFF; R32(0x10A4) = 0; R32(0x10A8) = 0x01000401; }
/* line: of the 262 from the picture's interrupt on, when the beam is past what the list changes */
void gpu_latch(const void *l, u16 line) { s32 now; gpu_wait(); if (line > 258) line = 258; I_MASK = mask_ & ~33; latch_line = line; latch_ = l; if (second_) { now = (s32)(now_us() - field_at) * 2 / 127; if (now + 2 < line) arm(line - now); } I_MASK = mask_; }
void gpu_load(const void *f, u16 x, u16 y, u16 w, u16 h) { const u32 *p = f; u32 n = ((u32)w * h + 1) >> 1; gpu_wait(); GP1 = 0x04000000; GP0 = 0xA0000000; GP0 = (u32)y << 16 | x; GP0 = (u32)h << 16 | w; while (n & 15) { GP0 = *p++; n--; } if (n) { GP1 = 0x04000002; R32(0x10A0) = (u32)p & 0x1FFFFF; R32(0x10A4) = n >> 4 << 16 | 16; R32(0x10A8) = 0x01000201; } }
void gpu_fetch(void *to, u16 x, u16 y, u16 w, u16 h) { u32 *p = to, n = ((u32)w * h + 1) >> 1; gpu_wait(); GP1 = 0x04000000; GP0 = 0xC0000000; GP0 = (u32)y << 16 | x; GP0 = (u32)h << 16 | w; while (n--) { while (!(GP1 & 0x08000000)) ; *p++ = GP0; } }
/* ---- interrupts ---- */
void interrupt(void) { u16 m = I_STAT & I_MASK; if (m & 32) { I_STAT = (u16)~32; kick(); } if (m & 64) { I_STAT = (u16)~64; past_ += 0x10000; if (!past_) high_++; } if (m & 4) { I_STAT = (u16)~4; cd_irq(); } if (m & 1) { I_STAT = (u16)~1; fields++; field_at = now_us(); halves(); if (latch_ && second_) arm(latch_line); if (at_field) at_field(); if (!sio_busy) pad_poll(); } }
void boot(void) { int i; at_ = ((u32)__bss_end + 63) & ~63u; I_MASK = 0; R32(0x10F0) = 0; memcpy((void *)0x80000080, vector, vector_end - vector); memcpy((void *)0x80000000, vector, vector_end - vector); flush_code(); for (i = 0; i < 3; i++) { R16(0x1104 + 16 * i) = 0; }
  GP1 = 0; GP1 = 0x03000001; R32(0x10F0) = 0x00000800; R32(0x10A8) = 0;     /* the picture off; DMA for the video chip */
  R16(0x1120) = 0; R16(0x1124) = 0x0260; I_STAT = 0; mask_ = 1 | 32 | 64; I_MASK = mask_; SR(0x401); main_(); for (;;) ; }
