/* robot ROM SYM DICT GAMES SEED: whole games on ../../tools/n5.c through the pad. See robot.c for the settings it takes from the environment */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int minsp = 255, mincs = 0x300;
#define EACH if (PC >= 0x8000 && n->cyc > 100000) { if (S < minsp) minsp = S; if (PC < 0xC000 && (n->reg[0x14] & 127) >= 106 && (n->reg[0x14] & 127) < 122 && n->rp[PC >> 13][PC & 8191] == 0x20) { int cs_ = n->ram[0] | n->ram[1] << 8; if (cs_ < mincs) mincs = cs_; } }     /* at calls C's stack pointer is whole */
#include "../../tools/n5.c"
#include "../../../common/tools/robot.h"
static NES *N; static u8 im[4 << 20];
#define SYN 0x100000    /* what is not in RAM bank 0 as the robot expects it: 0x100000 the sets of letters, 0x200000 the best plays, 0x300000 the simulations */
static int rd_(unsigned a) { if (a < 0x800) return N->ram[a]; if (a < SYN) return N->wram[a - 0x6000]; if (a < 2 * SYN) { a -= SYN; return N->wram[5 * 8192 + (a & 3) * 512 + (a >> 2)]; } if (a < 3 * SYN) return N->wram[8192 + a - 2 * SYN]; return N->wram[2 * 8192 + 0x15A4 + a - 3 * SYN]; }
static void wr_(unsigned a, int v) { if (a < 0x800) N->ram[a] = v; else if (a < SYN) N->wram[a - 0x6000] = v; }
static void stop(void) { printf("the machine stopped: %x at %x, bank %x, SP %x, frame %lld\n", nes_bad(N), N->PC, N->reg[0x14], N->SP, (long long)N->frames); exit(1); }
static void step(int n) { nes_step(N, n); if (nes_bad(N)) stop(); }
static void press(int k, int n) { static const u8 m[8] = {8, 4, 2, 1, 64, 32, 128, 16}; int p = 0; for (int i = 0; i < 8; i++) if (k >> i & 1) p |= m[i]; nes_pad(N, p); step(n); if (k) { nes_pad(N, 0); step(n); } }
static long fr(void) { return N->frames; }
static void pic(const char *f) { static u8 p[61440]; char n[400]; strcpy(n, f); strcpy(strrchr(n, '.'), ".raw"); nes_pic(N, p); FILE *o = fopen(n, "wb"); fwrite(p, 1, 61440, o); fclose(o); }
int main(int c, char **v) { FILE *f = fopen(v[1], "rb"); int n = fread(im, 1, sizeof im, f), i, r, a, b; char s[300], l[200]; fclose(f); N = nes_new(im, n); if (!N) { puts("no cartridge"); return 1; }
  sprintf(s, "%s.r%s", v[2], v[5]); f = fopen(v[2], "r"); FILE *o = fopen(s, "w"); while (fgets(l, 200, f)) fputs(l, o); fprintf(o, "crs %x\nbests %x\nkepts %x\n", SYN, 2 * SYN, 3 * SYN); fclose(f); fclose(o);
  { unsigned q = atoi(v[5]) * 2654435761u + 1; for (i = 0; i < 65536; i++) { q ^= q << 13; q ^= q >> 17; q ^= q << 5; if (!getenv("ZERO") && (!getenv("RUB") || (i >> 13) == atoi(getenv("RUB")))) N->wram[i] = q >> 9; } }     /* a new cartridge: rubbish in its battery RAM */
  memset(N->ram, 0xA5, 2048); step(65 + atoi(v[5]) * 7);
  Robot R = {rd_, press, fr, 0, 0, pic, wr_}; r = robot_run(&R, s, v[3], v[3], atoi(v[4]), atoi(v[5]), 0); remove(s);
  printf("C's stack went down to $%04X of $0200, the processor's to $%04X of $0199; %.0f minutes on the machine\n", mincs, 0x101 + minsp, N->frames / 3600.); return r; }
