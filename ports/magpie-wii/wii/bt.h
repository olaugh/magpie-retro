/* The Wii Remotes, and a USB keyboard: bt.c. Everything runs by interrupt; what a remote sends is kept until in_wii.c asks for it */
#ifndef BT_H
#define BT_H
#include "hw.h"
#define NREM 4
#define K_WII 1                 /* what is held */
#define K_CLASSIC 2
#define K_NUNCHUK 3
/* the remote's buttons */
#define W_LEFT 0x0100
#define W_RIGHT 0x0200
#define W_DOWN 0x0400
#define W_UP 0x0800
#define W_PLUS 0x1000
#define W_2 0x0001
#define W_1 0x0002
#define W_B 0x0004
#define W_A 0x0008
#define W_MINUS 0x0010
#define W_HOME 0x0080
#define W_ALL 0x1F9F
typedef struct { u32 t; u16 keys; u8 who, kind; s16 ax, ay, az; s16 x[2], y[2]; u8 ext[6]; } Sample;    /* a: 10 bits, 512 no pull; x, y: the camera's two spots, 1023 none; t: ms */
u8 rem_next(Sample *s);
typedef struct { u8 on, ext, battery, low; } Rem; extern volatile Rem rem[NREM];       /* on: 0 no, 1 being set up, 2 in use; battery: 0 to 200 */
extern volatile u8 rem_lost;    /* a remote has gone: set by bt.c, cleared by who has seen it */
void bt_start(void), bt_stop(void); void bt_tick(void);        /* tick: by the picture's interrupt */
void bt_rumble(u8 who, u8 on);
extern u8 bt_state;             /* 0 there is no Bluetooth, 1 it is being started, 2 it listens */
/* the keyboard: the keys that are down, as USB numbers them, whenever that changes */
typedef struct { u8 mods, k[6]; } Keys; u8 kbd_next(Keys *k); extern volatile u8 kbd_there;
#endif
