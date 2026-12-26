#include "../emu/emu.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
int main(int c,char**v){ emu_open(v[1]); uint8_t*r=emu_ram(); while(r[0x1FFE]!=0x55)emu_step(1000); FILE*f=fopen(v[2],"rb"); static uint8_t b[12288]; int16_t h[4]; int nth=atoi(v[3]); int bl=c>6?atoi(v[6]):-1; while(nth>=0){fread(h,2,4,f);fread(b,1,sizeof b,f); if(bl<0||h[0]==bl)nth--;} printf("turn %d blanks %d starts %d\n",h[2],h[0],b[0]); memcpy(r+0x2000,b,sizeof b); r[0x1FFE]=1; long n=atol(v[4]); int m=atoi(v[5]); emu_step(n); for(int i=0;i<m;i++){ printf("%04X ",emu_pc()); if(i%16==15){ printf(" zp:"); for(int k=0x60;k<0x78;k++)printf("%02X ",r[k]); puts(""); } emu_step(1); } puts(""); for(int k=0;k<256;k++)if(!k)printf("sweeps %d over %d T %d zcur %d bsz %d glo %d gstep %d pend %d sec %.1f\n",r[0xDD7]|r[0xDD8]<<8,r[0xDDC],(r[12]|r[13]<<8)-32768,r[0x33],r[0x35],r[0x36],r[0x38],r[0x2c]|r[0x2d]<<8,emu_ticks()/16e6); if(0)printf("%02X%c",r[k],k%16==15?'\n':' '); }
