/* RAM=file: battery RAM to begin with; RAMOUT=file: as it is left
   ?x: press x and say when the picture changes
   shot ROM SYM OUTDIR SCRIPT...: runs a cartridge on n5.c. Script words: N (frames), u d l r a b s T (press: up down left right A B SELECT START, a number after it repeats), +x hold, -x let go, NAME.raw picture (palette numbers, 61440 bytes) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "n5h.c"
static int fc[64],nf; static void hook(NES*n,u16 pc,u8 a,u8 x,u8 y){ fc[nf++&63]=y; }
static unsigned char b[4<<20],p[61440];
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); int n=fread(b,1,sizeof b,f); fclose(f); NES*e=nes_new(b,n); if(!e){puts("cannot load");return 1;} if(getenv("RAM")){ f=fopen(getenv("RAM"),"rb"); fread(e->wram,1,65536,f); fclose(f); } int held=0; if(getenv("TRACE"))hookat[sym(v[2],"farcall")]=1; static const char k[]="absTudlr"; /* the pad's order; T is START */
 for(int i=4;i<c;i++){ char*s=v[i],*q; if(strstr(s,".raw")){ nes_pic(e,p); char fn[400]; sprintf(fn,"%s/%s",v[3],s); f=fopen(fn,"wb"); fwrite(p,1,61440,f); fclose(f); continue; }
  if(s[0]>='0'&&s[0]<='9'){ nes_step(e,atoi(s)); continue; } if(s[0]=='?'){ static unsigned char q0[61440],q1[61440]; int bit=128>>(strchr(k,s[1])-k),first=0,last=0,ch=0; nes_pic(e,q0); nes_pad(e,held|bit); for(int j=1;j<=150;j++){ if(j==4)nes_pad(e,held); nes_step(e,1); nes_pic(e,q1); if(memcmp(q0,q1,61440)){ if(!first)first=j; last=j; ch++; memcpy(q0,q1,61440);} } printf("%s: the picture changes from frame %d to %d, %d times\n",s,first,last,ch); continue; } int on=0,x=s[0]; if(x=='+'||x=='-'){on=x;x=s[1];} q=strchr(k,x); if(!q){printf("? %s\n",s);return 1;} int bit=128>>(q-k); int m=on||!s[1]?1:atoi(s+1); if(on=='+')held|=bit; else if(on=='-')held&=~bit; else for(int j=0;j<m;j++){ nes_pad(e,held|bit); nes_step(e,3); nes_pad(e,held); nes_step(e,5); } nes_pad(e,held); if(nes_bad(e))break; }
 if(getenv("RAMOUT")){ f=fopen(getenv("RAMOUT"),"wb"); fwrite(e->wram,1,65536,f); fclose(f); }
 if(getenv("TRACE"))for(int j=nf-40;j<nf;j++)if(j>=0)printf("%d ",fc[j&63]); printf("SP %x\n",e->SP); if(getenv("TRACE"))for(int j=e->SP+1;j<256;j++)printf("%02x ",e->ram[256+j]); printf("bad %d (%x) at %x, frame %lld; the longest interrupt: drawn after %d cycles of 2273, %d writes too late; points past eight sprites a line: %d\n",e->bad,e->badinfo,e->PC,(long long)e->frames,hook_longest,hook_late,hook_over); return nes_bad(e)!=0; }
