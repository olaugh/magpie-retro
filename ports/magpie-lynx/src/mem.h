/* Where everything lies. tools/build.py makes ca65's equates of the lines "#define NAME number" */
/* 0000 zero page: 00 the compiler's registers, 20 the resident part's, 40 the screens', 70 the search's C, A0 the sweep's
   0200 the resident part and everything that must outlive a search; to 33FF
   3400 one of: the screens; or the sweep, its position and its tables, with the search's C over the tables before and after
   DC00 the picture; FC00 the chips; FE00 504 bytes more; FFF9 the memory map and the vectors */
#define REGION 0x3400
#define REGEND 0xDC00
#define SWEEP 0x3400
#define BLOB 0x4000
#define PREP 0x7000
#define SCREEN 0xDC00
#define SCREND 0xFBDF
#define HIDATA 0xFE00
/* the card: 256 blocks of 2048 bytes */
#define BK_RES 0
#define BK_SWEEP 5
#define BK_LO 7
#define BK_PREP 9
#define BK_UI 23
#define BK_LEAVES 34
#define BK_DICT 50
/* zero page of the resident part, for all */
#define ZP_STOP 0x20
#define ZP_TICKS 0x21
#define ZP_TAPS 0x23
#define ZP_HELD 0x24
/* the position for the sweep */
#define B_N 0x4000
#define B_FULL 0x4001
#define B_BLANK 0x4002
#define B_WANT 0x4003
#define B_OPEN 0x4004
#define B_LSLOT 0x4020
#define B_PTS 0x4040
#define B_FINL 0x4100
#define B_FINH 0x4180
#define B_LINES 0x4200
#define B_ZLINE 0x5400
#define B_ZF 0x5500
#define B_ZCN 0x5600
#define B_EL 0x5700
#define B_EH 0x5F00
#define B_ORD 0x6700
#define PREPBSS 0x6780
#define SCRATCH 0x4200
#define LOCODE 0x3400
#define MAXSTART 128
#define PREPBEND 0x7000
#define ZP_TAPP 0x25
#define ZP_HELDP 0x26
/* the clock that runs during a search: 1 on, frames of the second left, its digits, whether they changed, where they stand, four bytes of two pixels */
#define ZP_CKON 0x27
#define ZP_CKFR 0x28
#define ZP_CKD 0x29
#define ZP_CKAT 0x2D
#define ZP_CKC 0x2F
#define ZP_KP 0x33
#define ZP_KQ 0x35
#define ZP_KN 0x37
#define ZP_IP 0x39
#define ZP_IT 0x3B
#define ZP_SWIN 0x3D
#define ZP_RUN 0x3E
#define ZP_SWEEP 0xA0
