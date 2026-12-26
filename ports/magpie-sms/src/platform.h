/* what engine86.c wants to know of the machine */
typedef u32 addr;
s16 leafz(u16 i);
#define LEAF(i) leafz((u16)(i))
#define LEAFW(k) leafz((u16)((k) - 10))    /* the weights before them */
u8 wk_at(u32 i);
#define WK_AT(i) wk_at(i)
void lines_reset(void);
