#include <stdio.h>
#include <i86.h>
int main(void){ FILE*f=fopen("OUT.TXT","w"); union REGS r; int86(0x12,&r,&r); fprintf(f,"hello from the 5150: %u KB of memory, model byte %02x, BIOS %.8Fs\n",r.x.ax,*(unsigned char __far*)MK_FP(0xffff,14),(char __far*)MK_FP(0xffff,5)); fprintf(f,"END\n"); fclose(f); printf("done\n"); return 0; }
