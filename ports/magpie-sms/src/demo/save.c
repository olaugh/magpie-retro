/* cartridge RAM: both 16 KB banks filled with a pattern once, then only checked and counted at every start. At C000: starts counted, wrong bytes (2), Pause or START seen, buttons seen */
typedef unsigned char u8; typedef unsigned short u16; extern volatile u8 paused; __sfr __at(0xDC) JA; __sfr __at(0x00) JS;
volatile struct { u8 starts; u16 wrong; u8 menu, seen; } __at(0xC000) out;
#define M ((volatile u8 *)0x8000)
#define CTL (*(volatile u8 *)0xFFFC)
void main(void) { u16 i; u8 b; CTL = 8; if (M[0] != 'M' || M[1] != 'P') { for (b = 0; b < 2; b++) { CTL = b ? 12 : 8; for (i = 4; i < 0x4000; i++) M[i] = (u8)i ^ (i >> 8) ^ (b ? 0x5A : 0); } CTL = 8; M[2] = 0; M[0] = 'M'; M[1] = 'P'; }
  M[2]++; for (b = 0; b < 2; b++) { CTL = b ? 12 : 8; for (i = 4; i < 0x4000; i++) if (M[i] != (u8)((u8)i ^ (i >> 8) ^ (b ? 0x5A : 0))) out.wrong++; } CTL = 8; out.starts = M[2]; for (;;) { out.seen |= ~JA & 63; if (paused) out.menu = 1;
#ifdef GG
    if (!(JS & 0x80)) out.menu = 2;
#endif
  } }
