/* Bluetooth for the Wii Remotes, as far as they need it: the controller's commands and events (HCI), the two channels of a remote (L2CAP, 11 and 13 hex) and its reports. The remotes are those that the console knows already: their keys lie
   in the Bluetooth module, and a remote whose button is pressed calls the console by itself. So nothing is searched for and nothing is paired here. Written from the Bluetooth specification, the descriptions on wiibrew.org, Dolphin's
   sources (GPL-2.0-or-later) and, for the order of the first commands, libogc2's lwbt (BSD) and wiiuse; no code of theirs is in it. Whole numbers only: it all runs in the interrupt, which does not keep the processor's other registers */
#include <string.h>
#include "ios.h"
#include "bt.h"
u8 bt_state; volatile Rem rem[NREM]; volatile u8 rem_lost, kbd_there;
static s32 fd = -1;
/* ---- three pipes: commands out, events in, packets both ways ---- */
typedef struct { Req r; Vec v[8] ALIGN32; u8 a[8][32] ALIGN32; u8 busy; } Pipe; static Pipe pc, pe, pi_, po;
static u8 ebuf[288] ALIGN32, ibuf[1024] ALIGN32, obuf[128] ALIGN32, cbuf[96] ALIGN32;
static void small(Pipe *p, u8 i, u32 val, u8 n) { u8 *a = p->a[i]; if (n == 2) { a[0] = val >> 8; a[1] = val; } else a[0] = val; cache_flush(a, 32); p->v[i].p = (void *)PHYS(a); p->v[i].n = n; }
/* commands: one is under way until its answer has come. The numbers in it lie the low byte first */
#define NCMD 16
static struct { u8 n, b[40]; } cq[NCMD]; static u8 cin, cout, cwait; static u32 ctime;
static void cdone(Req *r) { pc.busy = 0; }
static void cgo(void) { u8 n; if (pc.busy || cwait || cin == cout) return; n = cq[cout % NCMD].n; memcpy(cbuf, cq[cout % NCMD].b, n); cout++; cache_flush(cbuf, n); pc.busy = cwait = 1; ctime = now_ms(); small(&pc, 0, 0x20, 1); small(&pc, 1, 0, 1); small(&pc, 2, 0, 2); small(&pc, 3, 0, 2); small(&pc, 4, (u32)n << 8, 2); small(&pc, 5, 0, 1); pc.v[6].p = (void *)PHYS(cbuf); pc.v[6].n = n; ios_ioctlv_(&pc.r, fd, 0, 6, 1, pc.v, cdone); }
static void cmd(u16 op, const void *p, u8 n) { u8 *b; if ((u8)(cin - cout) >= NCMD) return; b = cq[cin % NCMD].b; b[0] = op; b[1] = op >> 8; b[2] = n; if (n) memcpy(b + 3, p, n); cq[cin % NCMD].n = n + 3; cin++; cgo(); }
#define C1(op, a) { u8 q_ = a; cmd(op, &q_, 1); }
/* ---- packets out: a ring, and no more under way than the module has room for ---- */
#define NOUT 32
static struct { u8 n, b[44]; } oq[NOUT]; static u8 oin, oout; static s16 credit = 6;
static void odone(Req *r);
static void ogo(void) { u8 n; if (po.busy || oin == oout || credit <= 0) return; n = oq[oout % NOUT].n; memcpy(obuf, oq[oout % NOUT].b, n); oout++; credit--; cache_flush(obuf, n); po.busy = 1; small(&po, 0, 0x02, 1); small(&po, 1, n, 2); po.v[2].p = (void *)PHYS(obuf); po.v[2].n = n; ios_ioctlv_(&po.r, fd, 1, 2, 1, po.v, odone); }
static void odone(Req *r) { po.busy = 0; ogo(); }
static void send(u16 con, u16 cid, const u8 *p, u8 n) { u8 *b; if ((u8)(oin - oout) >= NOUT || n > 36) return; b = oq[oin % NOUT].b; b[0] = con; b[1] = (con >> 8 & 15) | 0x20; b[2] = n + 4; b[3] = 0; b[4] = n; b[5] = 0; b[6] = cid; b[7] = cid >> 8; memcpy(b + 8, p, n); oq[oin % NOUT].n = n + 8; oin++; ogo(); }
/* ---- the remotes ---- */
typedef struct { u8 used, up, addr[6]; u16 con, cid[2]; u8 cfg[2];      /* cid: the remote's names of the two channels, control and data; ours are 40 and 41; cfg: bit 0 our wishes were taken, 1 the remote's */
  u8 step, wait, led, ext, rumble; u32 t, alive, asked; u16 keys; } Remote; static Remote R[NREM];
static u8 sig_id = 1; static struct { u8 addr[6], key[16]; } known[16]; static u8 nknown;
static Remote *by_con(u16 c) { u8 i; for (i = 0; i < NREM; i++) if (R[i].used && R[i].con == c) return &R[i]; return 0; }
static void report(Remote *m, const u8 *p, u8 n) { u8 b[24]; b[0] = 0xA2; memcpy(b + 1, p, n); b[2] |= m->rumble; send(m->con, m->cid[1], b, n + 1); }
static void poke(Remote *m, u32 at, const u8 *p, u8 n) { u8 b[22]; memset(b, 0, 22); b[0] = 0x16; b[1] = 4; b[2] = at >> 16; b[3] = at >> 8; b[4] = at; b[5] = n; memcpy(b + 6, p, n); report(m, b, 22); }
/* how a remote is set up, a step after the other; each waits for what is named with it: 1 its state, 2 that something has been written, 3 what was read */
enum { S_LED, S_STATE, S_EXT1, S_EXT2, S_EXT3, S_IR1, S_IR2, S_IR3, S_IR4, S_IR5, S_IR6, S_IR7, S_MODE, S_RUN };
static void step(Remote *m, u8 s) { static const u8 sens1[9] = {2, 0, 0, 0x71, 1, 0, 0xAA, 0, 0x64}, sens2[2] = {0x63, 3}; u8 b[8]; memset(b, 0, 8); m->step = s; m->t = now_ms(); m->wait = 0;
  switch (s) { case S_LED: b[0] = 0x11; b[1] = 0x10 << m->led; report(m, b, 2); step(m, S_STATE); return; case S_STATE: b[0] = 0x15; report(m, b, 2); m->wait = 1; return;
    case S_EXT1: b[0] = 0x55; poke(m, 0xA400F0, b, 1); break; case S_EXT2: poke(m, 0xA400FB, b, 1); break; case S_EXT3: b[0] = 0x17; b[1] = 4; b[2] = 0xA4; b[4] = 0xFA; b[6] = 6; report(m, b, 7); m->wait = 3; return;
    case S_IR1: b[0] = 0x13; b[1] = 6; report(m, b, 2); break; case S_IR2: b[0] = 0x1A; b[1] = 6; report(m, b, 2); break; case S_IR3: b[0] = 1; poke(m, 0xB00030, b, 1); break; case S_IR4: poke(m, 0xB00000, sens1, 9); break; case S_IR5: poke(m, 0xB0001A, sens2, 2); break; case S_IR6: b[0] = 1; poke(m, 0xB00033, b, 1); break; case S_IR7: b[0] = 8; poke(m, 0xB00030, b, 1); break;
    case S_MODE: b[0] = 0x12; b[1] = 4; b[2] = 0x37; report(m, b, 3); m->step = S_RUN; rem[m - R].on = 2; return; }
  m->wait = 2; }
/* ---- what they send ---- */
#define NSAM 128
static Sample ring[NSAM]; static volatile u8 rin, rout; u8 rem_next(Sample *s) { if (rin == rout) return 0; *s = ring[rout % NSAM]; rout++; return 1; }
static void input(Remote *m, const u8 *p, u16 n) { u8 id = p[0], i = m - R; const u8 *b = p + 1; m->alive = m->alive ? m->alive : 1;
  if (id == 0x20 && n >= 7) { u8 ext = b[2] >> 1 & 1; rem[i].battery = b[5]; rem[i].low = b[2] & 1; if (m->step == S_STATE || ext != m->ext || !ext) { u8 was = m->ext; m->ext = ext; if (!ext) rem[i].ext = 0; if (ext && (!was || !rem[i].ext)) step(m, S_EXT1); else step(m, rem[i].on == 2 ? S_MODE : S_IR1); } else step(m, rem[i].on == 2 ? S_MODE : S_IR1); return; }       /* it comes by itself when something is plugged in or out, which stops the reports, and the setting up too if that goes on */
  if (id == 0x22 && n >= 5) { if (m->wait == 2) { if (m->step == S_EXT2) step(m, S_EXT3); else step(m, m->step + 1); } return; }
  if (id == 0x21 && n >= 6) { if (m->wait == 3) { const u8 *d = b + 5; rem[i].ext = b[2] & 15 ? 0 : d[2] == 0xA4 && d[3] == 0x20 && d[4] == 1 ? K_CLASSIC : d[2] == 0xA4 && d[3] == 0x20 && d[4] == 0 && d[5] == 0 ? K_NUNCHUK : 0; step(m, rem[i].on == 2 ? S_MODE : S_IR1); } return; }
  if (id == 0x37 && n >= 22) { Sample *s; u16 k = (b[0] << 8 | b[1]) & W_ALL; if ((u8)(rin - rout) >= NSAM - 1) { if (k == m->keys) return; rout++; }     /* full: the program has not looked for a second */
    if (k != m->keys) m->alive = now_ms(); m->keys = k; s = &ring[rin % NSAM]; s->t = now_ms(); s->who = i; s->kind = rem[i].ext ? rem[i].ext : K_WII; s->keys = k; s->ax = b[2] << 2 | (b[0] >> 5 & 3); s->ay = b[3] << 2 | (b[1] >> 4 & 2); s->az = b[4] << 2 | (b[1] >> 5 & 2);
    s->x[0] = b[5] | (b[7] & 0x30) << 4; s->y[0] = b[6] | (b[7] & 0xC0) << 2; s->x[1] = b[8] | (b[7] & 3) << 8; s->y[1] = b[9] | (b[7] & 12) << 6; memcpy(s->ext, b + 15, 6); rin++; if (rem[i].ext) m->alive = now_ms(); } }
/* ---- the channels ---- */
static void signal_(Remote *m, u8 code, u8 id, const u8 *p, u8 n) { u8 b[24]; b[0] = code; b[1] = id; b[2] = n; b[3] = 0; memcpy(b + 4, p, n); send(m->con, 1, b, n + 4); }
static void ready(Remote *m) { if (!m->up && m->cfg[0] == 3 && m->cfg[1] == 3) { m->up = 1; m->alive = now_ms(); step(m, S_LED); } }
static void channel(Remote *m, const u8 *p, u16 n) { while (n >= 4) { u8 code = p[0], id = p[1], b[12]; u16 len = p[2] | p[3] << 8; const u8 *d = p + 4; if (len + 4 > n) return; memset(b, 0, 12);
    if (code == 2) { u8 k = d[0] == 0x13; if (d[0] != 0x11 && d[0] != 0x13) { b[2] = d[2]; b[3] = d[3]; b[4] = 2; signal_(m, 3, id, b, 8); } else { m->cid[k] = d[2] | d[3] << 8; m->cfg[k] = 0; b[0] = 0x40 + k; b[2] = d[2]; b[3] = d[3]; signal_(m, 3, id, b, 8); b[0] = d[2]; b[1] = d[3]; b[2] = b[3] = 0; b[4] = 1; b[5] = 2; b[6] = 0xB9; signal_(m, 4, sig_id ? sig_id : 1, b, 8); if (!++sig_id) sig_id = 1; } }
    else if (code == 4) { u8 k = d[0] & 1; b[0] = m->cid[k]; b[1] = m->cid[k] >> 8; signal_(m, 5, id, b, 6); m->cfg[k] |= 2; ready(m); }
    else if (code == 5) { u8 k = d[0] & 1; m->cfg[k] |= 1; ready(m); }
    else if (code == 6) { memcpy(b, d, 4); signal_(m, 7, id, b, 4); m->cfg[d[0] & 1] = 0; }
    else if (code == 8) signal_(m, 9, id, d, len > 16 ? 16 : len);
    else if (code == 10) { b[0] = d[0]; b[1] = d[1]; b[2] = 1; signal_(m, 11, id, b, 4); }
    p += len + 4; n -= len + 4; } }
static void iget(void);
static void idone(Req *r) { s32 n = r->result; cache_drop(ibuf, sizeof ibuf); if (n >= 8) { u16 con = ibuf[0] | (ibuf[1] & 15) << 8, len = ibuf[4] | ibuf[5] << 8, cid = ibuf[6] | ibuf[7] << 8; Remote *m = by_con(con); if (m && len + 8 <= n) { if (cid == 1) channel(m, ibuf + 8, len); else if ((cid == 0x40 || cid == 0x41) && len > 1 && ibuf[8] == 0xA1) input(m, ibuf + 9, len - 1); } } if (n >= 0) iget(); }
static void iget(void) { cache_flush(ibuf, sizeof ibuf); small(&pi_, 0, 0x82, 1); small(&pi_, 1, sizeof ibuf, 2); pi_.v[2].p = (void *)PHYS(ibuf); pi_.v[2].n = sizeof ibuf; ios_ioctlv_(&pi_.r, fd, 1, 2, 1, pi_.v, idone); }
/* ---- the module's own events ---- */
static void gone(Remote *m) { u8 i = m - R; if (m->used && rem[i].on == 2) rem_lost = 1; memset(m, 0, sizeof *m); rem[i].on = rem[i].ext = 0; { Sample *s = &ring[rin % NSAM]; if ((u8)(rin - rout) < NSAM) { memset(s, 0, sizeof *s); s->t = now_ms(); s->who = i; s->x[0] = s->x[1] = s->y[0] = s->y[1] = 1023; s->ax = s->ay = 512; s->az = 612; memset(s->ext, 255, 6); s->kind = K_WII; rin++; } } }
static void setup(u8 k);
static void event(const u8 *e, u16 n) { const u8 *p = e + 2; u8 b[24], i; Remote *m; switch (e[0]) {
    case 0x0E: cwait = 0; { u16 op = p[1] | p[2] << 8; if (op == 0x1005 && !p[3]) { credit = p[7] | p[8] << 8; if (credit > 8 || credit < 1) credit = 8; } if (bt_state == 1 && op == 0x0C0D) { bt_state = 2; } } cgo(); break;
    case 0x0F: cwait = 0; cgo(); break;
    case 0x04: for (i = 0; i < NREM && R[i].used && memcmp(R[i].addr, p, 6); i++) ; memcpy(b, p, 6); if (i == NREM) { b[6] = 0x0D; cmd(0x040A, b, 7); break; } m = &R[i]; memset(m, 0, sizeof *m); m->used = 1; m->con = 0xFFFF; m->led = i; memcpy(m->addr, p, 6); b[6] = 0; cmd(0x0409, b, 7); rem[i].on = 1; break;      /* a remote calls: taken, and the console leads */
    case 0x03: for (i = 0; i < NREM; i++) if (R[i].used && !memcmp(R[i].addr, p + 3, 6)) { if (p[0]) { gone(&R[i]); break; } R[i].con = p[1] | (p[2] & 15) << 8; R[i].t = now_ms(); { u8 q[4] = {p[1], p[2], 5, 0}; cmd(0x080D, q, 4); } } break;
    case 0x05: if ((m = by_con(p[1] | (p[2] & 15) << 8)) != 0) gone(m); break;
    case 0x17: for (i = 0; i < nknown && memcmp(known[i].addr, p, 6); i++) ; memcpy(b, p, 6); if (i < nknown) { memcpy(b + 6, known[i].key, 16); cmd(0x040B, b, 22); } else cmd(0x040C, b, 6); break;
    case 0x16: memcpy(b, p, 6); cmd(0x040E, b, 6); break;
    case 0x15: for (i = 0; i < p[0] && nknown < 16; i++) { memcpy(known[nknown].addr, p + 1 + i * 22, 6); memcpy(known[nknown++].key, p + 7 + i * 22, 16); } break;
    case 0x18: for (i = 0; i < nknown && memcmp(known[i].addr, p, 6); i++) ; if (i < 16) { memcpy(known[i].addr, p, 6); memcpy(known[i].key, p + 6, 16); if (i == nknown) nknown++; } break;
    case 0x13: { u8 k = p[0]; for (i = 0; i < k; i++) credit += p[1 + 2 * k + 2 * i] | p[2 + 2 * k + 2 * i] << 8; if (credit > 10) credit = 10; ogo(); break; } } }
static void eget(void);
static void edone(Req *r) { s32 n = r->result; cache_drop(ebuf, sizeof ebuf); if (n >= 2) event(ebuf, n); if (n >= 0) eget(); }
static void eget(void) { cache_flush(ebuf, sizeof ebuf); small(&pe, 0, 0x81, 1); small(&pe, 1, 256, 2); pe.v[2].p = (void *)PHYS(ebuf); pe.v[2].n = 256; ios_ioctlv_(&pe.r, fd, 2, 2, 1, pe.v, edone); }
/* ---- the keyboard ---- */
static s32 kfd = -1; static Req kr; static u8 kin_[32] ALIGN32, kbuf[32] ALIGN32; static Keys kring[32]; static volatile u8 kin, kout; u8 kbd_next(Keys *k) { if (kin == kout) return 0; *k = kring[kout & 31]; kout++; return 1; }
static void kdone(Req *r) { u32 what; if (r->result < 0) return; cache_drop(kbuf, 32); what = *(u32 *)kbuf; if (what == 0) kbd_there = 1; if (what == 1) kbd_there = 0; if (what <= 2) { Keys k; memset(&k, 0, sizeof k); if (what == 2) { kbd_there = 1; k.mods = kbuf[8]; memcpy(k.k, kbuf + 10, 6); } if ((u8)(kin - kout) < 32) { kring[kin & 31] = k; kin++; } } ios_ioctl_(&kr, kfd, 0, kin_, 0, kbuf, 16, kdone); }
/* ---- */
void bt_start(void) { at_tick = bt_tick; static const u8 zero[7] = {0, 0, 0, 0, 0, 0, 1}; u32 was; kfd = ios_open("/dev/usb/kbd", 1); if (kfd >= 0) ios_ioctl_(&kr, kfd, 0, kin_, 0, kbuf, 16, kdone);
  fd = ios_open("/dev/usb/oh1/57e/305", 0); if (fd < 0) { out("no Bluetooth: %ld", fd); return; } was = irq_off(); bt_state = 1; eget(); iget(); cmd(0x0C03, 0, 0); cmd(0x1005, 0, 0); { static const u8 cod[3] = {0x04, 0x02, 0x40}, to[2] = {0, 0x20}; cmd(0x0C24, cod, 3); cmd(0x0C18, to, 2); } C1(0x0C0A, 0) C1(0x0C47, 1) cmd(0x0C0D, zero, 7); C1(0x0C1A, 2) irq_back(was); }     /* a fresh start; its room for packets; what we are, a computer's or console's kind; the waiting time of a call; the kind of a remote's number; how it listens; the keys it has; listen for those that call */
static void hang_up(Remote *m) { u8 q[3] = {m->con, m->con >> 8, 0x13}; if (m->used && m->con != 0xFFFF) cmd(0x0406, q, 3); }
void bt_tick(void) { static u8 n; u8 i; u32 t = now_ms(); if (bt_state < 1) return; if (cwait && t - ctime > 2000) { cwait = 0; pc.busy = 0; } cgo(); if (++n & 15) return; for (i = 0; i < NREM; i++) { Remote *m = &R[i]; if (!m->used) continue; if (!m->up) { if (t - m->t > 8000 && m->con != 0xFFFF) { hang_up(m); m->t = t; } continue; } if (m->wait && t - m->t > 700) step(m, m->step); if (m->step == S_RUN && t - m->t > 60000) { u8 b[2] = {0x15, 0}; m->t = t; report(m, b, 2); }
    if (t - m->alive > 600000) { m->alive = t; hang_up(m); } } }      /* ten minutes without a button: the remote may sleep, a press wakes it */
void bt_rumble(u8 w, u8 on) { u8 b[2] = {0x11}; u32 was; if (w >= NREM || rem[w].on != 2) return; was = irq_off(); R[w].rumble = on; b[1] = 0x10 << R[w].led; report(&R[w], b, 2); irq_back(was); }
/* the remotes are let go, so that they switch themselves off and are free for the next program */
void bt_stop(void) { u8 i; u32 t = now_ms(), was = irq_off(); for (i = 0; i < NREM; i++) hang_up(&R[i]); irq_back(was); while (now_ms() - t < 300) ; if (fd >= 0) { s32 f = fd; fd = -1; bt_state = 0; ios_close(f); } if (kfd >= 0) { s32 f = kfd; kfd = -1; ios_close(f); } }
