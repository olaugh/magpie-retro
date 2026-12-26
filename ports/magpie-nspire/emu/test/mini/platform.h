/* a plain reading of the Genesis word graph for test/mini.c: its halfwords turned round when loaded. Not tuned: the port has its own */
typedef unsigned long addr; extern unsigned char *lexmem, *lvsmem, *wkmem;
#define WK_AT(i) wkmem[i]
#define RD(a) (*(const u16 *)(lexmem + (a)))        /* lexmem is where address 0 would be */
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#define LEAF(i) (((const s16 *)lvsmem)[i])
