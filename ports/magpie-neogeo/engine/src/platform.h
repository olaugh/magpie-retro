/* what common/'s engine.c and nerf.c want to know of the machine */
typedef u32 addr;
extern u8 leaf5;                /* 1: the whole table of leaves (400 KB); 0: 1 to 4 tiles (leaves4.h) */
extern s16 *leaves; extern u8 *wknow;
#define WK_AT(i) wknow[i]
#define LIKEN (leaf5 ? 4 : 3)
#ifdef HOST
extern s16 leafv(u32 i);        /* the host's tests look any table up */
#define LEAF(i) leafv(i)
#ifdef LEAVESX
extern void leavesx(u8 pool);
#define LEAVES(p) leavesx(p)
#endif
#else
#define LEAF(i) leaves[i]
extern void leaves68(u32 pool), leaves4(u32 pool);
#define LEAVES(p) { if (leaf5) leaves68(p); else leaves4(p); }
#endif
