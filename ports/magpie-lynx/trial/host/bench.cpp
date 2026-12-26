// bench ROM POSITIONS [blanks]: gives the trial's ROM one position after another and times the search in 16 MHz ticks, with everything the emulator charges: waits, screen, refresh
#include "../emu/emu.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <vector>
#include <ctime>
using namespace std;
int main(int c,char**v){ setvbuf(stdout,0,_IOLBF,0); emu_open(v[1]); uint8_t*r=emu_ram(); long k=0; while(r[0x1FFE]!=0x55){emu_step(1000); if(++k>3000){printf("does not start: %04X\n",emu_pc());return 1;}} printf("%s: started after %.3f s\n",emu_name,emu_ticks()/16e6); FILE*f=fopen(v[2],"rb"); int only=c>3?atoi(v[3]):-1, lim=c>4?atoi(v[4]):1<<30; static uint8_t b[12288]; int16_t h[4]; vector<double> t[3]; double sw[3]={0},st[3]={0},ov[3]={0}; long wrong=0,n=0; clock_t c0=clock(); double all=0;
 while(fread(h,2,4,f)==4&&fread(b,1,sizeof b,f)==sizeof b&&n<lim){ if(only>=0&&h[0]!=only)continue; n++; memcpy(r+0x2000,b,sizeof b); r[0x1FFE]=1; uint64_t a=emu_ticks(); long g=0; while(r[0x1FFE]!=2){emu_step(64); if(++g>30000000){printf("hangs: turn %d at %04X\n",h[2],emu_pc());return 1;}} double s=(emu_ticks()-a)/16e6; all+=s; int e=(r[0x2003]|r[0x2004]<<8)-0x8000; if(e!=h[3]){ if(wrong++<8)printf("position %ld, blanks %d, turn %d: %d, not %d\n",n,h[0],h[2],e,h[3]); }
  int q=h[0]; t[q].push_back(s); sw[q]+=r[0x2010]|r[0x2011]<<8; ov[q]+=r[0x2012]|r[0x2013]<<8; st[q]+=r[0x2014]|r[0x2015]<<8|r[0x2016]<<16; }
 for(int q=0;q<3;q++)if(!t[q].empty()){ auto x=t[q]; sort(x.begin(),x.end()); double m=0; for(double y:x)m+=y; int z=x.size(); printf("blanks %d: %d positions, %.2f s mean, %.2f median, %.2f 90%%, %.2f worst; %.1f passes, %.0f entries, %.2f begun again\n",q,z,m/z,x[z/2],x[z*9/10],x[z-1],sw[q]/z,st[q]/z,ov[q]/z); }
 printf("%ld positions, %ld wrong; %.0f times the machine's speed\n",n,wrong,all/((clock()-c0)/1e6)); return 0; }
