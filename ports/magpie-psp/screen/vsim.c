/* a pretend card for tests on the host: 256 KB with the EGA's latches, set/reset, bit mask, map mask and write modes 0 and 3 */
#include "vid.h"
#ifdef VSIM
static u8 mem[4][65536], lat[4], gc[9], gi, si, mm, planar;
void sim_mode(u8 m) { u32 i; planar = m == M_EGA || m == M_VGA; for (i = 0; i < 65536; i++) mem[0][i] = mem[1][i] = mem[2][i] = mem[3][i] = 0; for (i = 0; i < 9; i++) gc[i] = 0; gc[8] = 255; mm = 15; }
void sim_out(u16 p, u8 v) { if (p == 0x3CE) gi = v; else if (p == 0x3CF && gi < 9) gc[gi] = v; else if (p == 0x3C4) si = v; else if (p == 0x3C5 && si == 2) mm = v; }
u8 sim_r(u32 p) { u8 k; p &= 65535; if (!planar) return mem[0][p]; for (k = 0; k < 4; k++) lat[k] = mem[k][p]; return mem[gc[4] & 3][p]; }
void sim_w(u32 p, u8 v) { u8 k, m, d; p &= 65535; if (!planar) { mem[0][p] = v; return; } for (k = 0; k < 4; k++) if (mm >> k & 1) { m = gc[8]; d = gc[1] >> k & 1 ? gc[0] >> k & 1 ? 255 : 0 : v; if ((gc[5] & 3) == 3) { m &= v; d = gc[0] >> k & 1 ? 255 : 0; } mem[k][p] = (d & m) | (lat[k] & ~m); } }
void sim_set(u32 p, u8 v, u32 n) { while (n--) sim_w(p++, v); }
#endif
