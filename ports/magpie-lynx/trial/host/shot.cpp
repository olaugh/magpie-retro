// shot ROM OUT: draws every scene and layout, tells the ticks, and writes PPMs of the emulated screen, the turned ones upright
#include "../emu/emu.h"
#include <cstdio>
#include <cstring>
#include <string>
int main(int c,char**v){ emu_open(v[1]); uint8_t*r=emu_ram(); long g=0; r[0xBFFE]=0; while(r[0xBFF8]!=0x55&&++g<100000)emu_step(1000); int n; uint8_t*e=emu_eeprom(&n); printf("%s: ready after %.3f s; EEPROM read back %02X%02X %02X%02X, %d bytes",emu_name,emu_ticks()/16e6,r[0xBFFB],r[0xBFFA],r[0xBFFD],r[0xBFFC],n); if(e)printf(", in it %02X %02X %02X %02X",e[6],e[7],e[8],e[9]); puts("");
 for(int s=0;s<3;s++)for(int l=0;l<3;l++){ r[0xBFFE]=s*4+l+1; uint64_t t=emu_ticks(); while(r[0xBFFE])emu_step(100); t=emu_ticks()-t; static uint8_t p[160*102*3],q[160*102*3]; emu_picture(p); char f[300]; sprintf(f,"%s_%d%c.ppm",v[2],s,"atz"[l]); FILE*o=fopen(f,"wb"); if(l==1){ for(int y=0;y<160;y++)for(int x=0;x<102;x++)memcpy(q+3*(y*102+x),p+3*((101-x)*160+y),3); fprintf(o,"P6 102 160 255\n"); fwrite(q,1,sizeof q,o);} else { fprintf(o,"P6 160 102 255\n"); fwrite(p,1,sizeof p,o);} fclose(o); printf("scene %d layout %d: drawn in %.2f s\n",s,l,t/16e6); } }
