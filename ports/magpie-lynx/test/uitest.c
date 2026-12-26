/* stands for the screens in a test: waits for a job in mb. 0: the job + 1, then 0; 1 what it answered; 2, 3 the frames it took; 4: it is ready */
#include "mg.h"
volatile u8 mb[8];
void app(void) { u16 t; mb[0] = 0; mb[4] = 0x5A; for (;;) { while (!mb[0]) {} t = now(); mb[1] = job(mb[0] - 1); t = now() - t; mb[2] = (u8)t; mb[3] = t >> 8; mb[0] = 0; } }
