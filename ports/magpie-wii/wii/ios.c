/* The mailbox to the Wii's second processor, the two buttons of the console, the settings of the console's menu, and how the program is left. See ios.h */
#include <string.h>
#include "ios.h"
/* registers: 0 the letter for the other side, 1 what is going on, 2 the letter from there; 30, 34 (hex): their interrupts, all in one of ours */
#define X1 1                    /* a letter for them */
#define Y2 2                    /* they have taken it */
#define Y1 4                    /* an answer */
#define X2 8                    /* we have taken it */
static Req *line_[32]; static u8 in_, out_; static u8 sent; static volatile u8 on;     /* only one letter is under way until they have taken it */
static void go(void) { Req *r; if (sent || in_ == out_) return; r = line_[out_++ & 31]; sent = 1; W32(0) = PHYS(r); W32(4) = (W32(4) & 0x30) | X1; }
void ios_send(Req *r) { u32 was = irq_off(); r->state = 1; cache_flush(r, 64); while ((u8)(in_ - out_) > 31) ; line_[in_++ & 31] = r; go(); irq_back(was); }
static void look(void) { u32 c = W32(4); if ((c & 0x14) == 0x14) { Req *r = (Req *)(W32(8) | 0x80000000); W32(4) = (c & 0x30) | Y1; W32(0x30) = 0x40000000; cache_drop(r, 64); r->state = 2; if (r->cb) r->cb(r); W32(4) = (W32(4) & 0x30) | X2; } c = W32(4); if ((c & 0x22) == 0x22) { W32(4) = (c & 0x30) | Y2; W32(0x30) = 0x40000000; sent = 0; go(); } }
void ios_irq(void) { look(); }
s32 ios_wait(Req *r) { while (*(volatile u32 *)&r->state != 2) ; return r->result; }
#define ONE static Req r; r.cb = 0
static s32 now_(Req *r) { ios_send(r); return ios_wait(r); }
s32 ios_open(const char *p, u32 mode) { static char b[64] ALIGN32; ONE; strncpy(b, p, 63); cache_flush(b, 64); r.cmd = 1; r.fd = 0; r.a[0] = PHYS(b); r.a[1] = mode; return now_(&r); }
s32 ios_close(s32 fd) { ONE; r.cmd = 2; r.fd = fd; return now_(&r); }
s32 ios_read(s32 fd, void *to, u32 n) { ONE; s32 k; r.cmd = 3; r.fd = fd; r.a[0] = PHYS(to); r.a[1] = n; cache_flush(to, n); k = now_(&r); cache_drop(to, (n + 31) & ~31); return k; }
s32 ios_seek(s32 fd, s32 at) { ONE; r.cmd = 5; r.fd = fd; r.a[0] = at; r.a[1] = 0; return now_(&r); }
void ios_ioctl_(Req *r, s32 fd, u32 what, const void *in, u32 nin, void *to, u32 nto, void (*cb)(Req *)) { r->cmd = 6; r->fd = fd; r->a[0] = what; r->a[1] = in ? PHYS(in) : 0; r->a[2] = nin; r->a[3] = to ? PHYS(to) : 0; r->a[4] = nto; r->cb = cb; if (in) cache_flush(in, nin); if (to) cache_flush(to, nto); ios_send(r); }
s32 ios_ioctl(s32 fd, u32 what, const void *in, u32 nin, void *to, u32 nto) { static Req r; s32 k; ios_ioctl_(&r, fd, what, in, nin, to, nto, 0); k = ios_wait(&r); if (to) cache_drop(to, (nto + 31) & ~31); return k; }
void ios_ioctlv_(Req *r, s32 fd, u32 what, u32 nin, u32 nto, Vec *v, void (*cb)(Req *)) { r->cmd = 7; r->fd = fd; r->a[0] = what; r->a[1] = nin; r->a[2] = nto; r->a[3] = PHYS(v); r->cb = cb; cache_flush(v, (nin + nto) * sizeof *v); ios_send(r); }
s32 ios_ioctlv(s32 fd, u32 what, u32 nin, u32 nto, Vec *v) { static Req r; ios_ioctlv_(&r, fd, what, nin, nto, v, 0); return ios_wait(&r); }
/* ---- the buttons of the console: the other side answers when one is pressed ---- */
volatile u8 want_off; static s32 stm_ev = -1, stm_im = -1; static u32 ev_in[8] ALIGN32, ev_out[8] ALIGN32; static Req ev_r;
static void pressed(Req *r) { u32 e; cache_drop(ev_out, 32); e = ev_out[0]; if (r->result < 0) return; if (e & 0x800) want_off = 1; else if (e & 0x20000) want_off = want_off ? want_off : 2; if (e) ios_ioctl_(&ev_r, stm_ev, 0x1000, ev_in, 32, ev_out, 32, pressed); }
/* ---- the settings of the console's own menu: is the television wide, has it whole pictures. The file is a list of names with their places ---- */
static u8 conf[0x4000] ALIGN32;
static u8 conf_byte(const char *name, u8 not_there) { u16 n = conf[4] << 8 | conf[5], i, len = strlen(name); if (memcmp(conf, "SCv0", 4)) return not_there; for (i = 0; i < n && i < 200; i++) { u16 at = conf[6 + i * 2] << 8 | conf[7 + i * 2]; const u8 *p; if (at > sizeof conf - 80) continue; p = conf + at; if ((*p & 31) + 1 == len && !memcmp(p + 1, name, len)) return *p >> 5 == 3 || *p >> 5 == 7 ? p[1 + len] : not_there; } return not_there; }
u8 conf_bar;
void ios_start(void) { s32 f; u8 cable; W32(0x30) = 0x40000000; W32(0x34) |= 0x40000000; W32(4) = 0x38; on = 1;
  f = ios_open("/shared2/sys/SYSCONF", 1); if (f >= 0) { if (ios_read(f, conf, sizeof conf) != sizeof conf) conf[0] = 0; ios_close(f); }
  cable = R16(0x206E) & 1; tv_wide = conf_byte("IPL.AR", 0) == 1; tv_prog = conf_byte("IPL.PGS", 1) == 1 && cable; if (tv_type == 1) { tv_prog = 0; if (conf_byte("IPL.E60", 0) == 1) tv_type = 2; } conf_bar = conf_byte("BT.BAR", 0) == 1;
  stm_im = ios_open("/dev/stm/immediate", 0); stm_ev = ios_open("/dev/stm/eventhook", 0); if (stm_ev >= 0) ios_ioctl_(&ev_r, stm_ev, 0x1000, ev_in, 32, ev_out, 32, pressed); }
/* ---- the end ---- */
/* back to the program that has started us, if it left its way back at 80001800 as the Homebrew Channel does ("STUBHAXX"); else to the console's menu; else, a new start */
void sys_leave(u8 how) { static u32 a[8] ALIGN32, b[8] ALIGN32; extern void pads_off(void);
  if (stm_im >= 0) ios_ioctl(stm_im, 0x3002, a, 32, b, 32);     /* give up the hook, or the other side keeps it */
  R16(0x2002) = 0;              /* no picture */
  if (how == 1 && stm_im >= 0) { a[0] = 0; ios_ioctl(stm_im, 0x2003, a, 32, b, 32); { u32 t = now_ms(); while (now_ms() - t < 3000) ; } }
  { const u32 *s = (const u32 *)0x80001804; if (s[0] == 0x53545542 && s[1] == 0x48415858) { if (stm_im >= 0) ios_close(stm_im); if (stm_ev >= 0) ios_close(stm_ev); irq_off(); R32(0x3004) = 0; W32(0x34) = 0; ((void (*)(void))0x80001800)(); } }
  { s32 es = ios_open("/dev/es", 0); static u64 title ALIGN32; static u32 n[8] ALIGN32; static u8 view[0xD8 * 4 + 32] ALIGN32; static Vec v[4] ALIGN32; if (es >= 0) { title = 0x0000000100000002ull; cache_flush(&title, 32); v[0].p = (void *)PHYS(&title); v[0].n = 8; v[1].p = (void *)PHYS(n); v[1].n = 4; cache_flush(n, 32);
      if (ios_ioctlv(es, 0x12, 1, 1, v) >= 0) { cache_drop(n, 32); if (n[0] && n[0] <= 4) { u32 k = n[0]; cache_flush(n, 32); v[1].p = (void *)PHYS(n); v[1].n = 4; v[2].p = (void *)PHYS(view); v[2].n = 0xD8 * k; cache_flush(view, sizeof view); if (ios_ioctlv(es, 0x13, 2, 1, v) >= 0) { v[1].p = (void *)PHYS(view); v[1].n = 0xD8; { static Req r; ios_ioctlv_(&r, es, 8, 2, 0, v, 0); { u32 t = now_ms(); while (now_ms() - t < 3000) ; } } } } } } }
  if (stm_im >= 0) ios_ioctl(stm_im, 0x2001, a, 32, b, 32); irq_off(); out("LEFT"); for (;;) ; }
