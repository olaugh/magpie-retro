/* the word graph in the Genesis format, its halfwords turned to little endian: what an ARM reads fastest */
typedef u32 addr; extern u8 *lexmem, *lvsmem;
#define RD(a) (*(const u16 *)(lexmem + ((a) - 0x20000)))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#define LEAF(i) (((const s16 *)lvsmem)[i])
