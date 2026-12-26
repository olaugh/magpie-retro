/* save ROM SYM SEED CUTS: a game played with buttons at random; at each save the power goes at a random instruction of it (or just after it), and a new machine starts
   from that battery RAM. Its game and settings must be the new ones, or, if the save was not finished, those of the save before. The clocks may be up to a second older */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "n5h.c"
#define GS 2754
static NES*E; static u8 rom[4<<20]; static int A_G,A_set[8],S_keep,CK0,CK1; static u8 was[GS+8],now[GS+8],cut[131072]; static int have,in,sp0,cnt,at,got,done0,vkend; static unsigned rs; static unsigned rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static void grab(NES*n,u8*o){ memcpy(o,n->wram+A_G-0x6000,GS); for(int i=0;i<8;i++)o[GS+i]=n->wram[A_set[i]-0x6000]; }
static void hook(NES*n,u16 pc,u8 a,u8 x,u8 y){ if(n!=E)return;
 if(!in){ if(pc!=S_keep||(n->reg[0x14]&127)/2!=0||got)return; in=1; sp0=n->SP; cnt=0; memcpy(was,now,sizeof was); grab(n,now); have++; at=rnd()%3?rnd()%60000:1<<30; memset(hookat,1,65536); return; }
 cnt++; int out=n->SP>sp0; if((cnt==at||out)&&!got){ if(have>1||out){ memcpy(cut,n->wram,sizeof cut); got=1+(out!=0); } }
 if(out){ in=0; vkend=cnt; if(getenv("V"))printf("v_keep %d instr at PC %04x sp %x was %x at %d\n",cnt,pc,n->SP,sp0,at); memset(hookat,0,65536); hookat[S_keep]=1; } }
/* a game without a play is not taken up again, the demo then loads its own: settings only */
static int same(const u8*a,const u8*b){ if(!b[162])return !memcmp(a+GS,b+GS,8); for(int i=0;i<GS+8;i++)if(!(i>=CK0&&i<CK1)&&a[i]!=b[i])return 0; return 1; }
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); int n=fread(rom,1,sizeof rom,f); fclose(f); E=nes_new(rom,n); rs=atoi(v[3])*2654435761u+1; int N=atoi(v[4]); const char*s[8]={"level","first","nolabels","light","nopoints","vowels","clk","plies"}; for(int i=0;i<8;i++)A_set[i]=sym(v[2],s[i]); A_G=sym(v[2],"G"); S_keep=sym(v[2],"v_keep");
 CK1=GS-atoi(v[5])-1; CK0=CK1-6; hookat[S_keep]=1; int cuts=0,older=0,newer=0,bad=0,mid=0; nes_step(E,150); for(long t=0;cuts<N&&t<400000;t++){ int pad=rnd()%3?0:1<<rnd()%8; if(rnd()%60==0)pad=16; nes_pad(E,pad); nes_step(E,2); nes_pad(E,0); nes_step(E,2); if(E->bad){puts("stopped");return 1;}
  if(got&&!in){ int fin=got==2; got=0; cuts++; mid+=!fin; NES*m=nes_new(rom,n); memcpy(m->wram,cut,sizeof cut); memset(m->wram,0x55,8192); memset(m->wram+6*8192,0xAA,16384); nes_step(m,200); u8 g[GS+8]; grab(m,g);
   int o=same(g,was),w=same(g,now); if(w)newer++; else if(o&&!fin)older++; else { bad++; int d=0,q=0; for(int i=0;i<GS+8;i++)if(g[i]!=now[i]&&!(i>=CK0&&i<CK1)){d++; if(!q)q=i;} printf("cut %d after %d instructions%s: neither; %d bytes differ from the new, first %d\n",cuts,at,fin?" (finished)":"",d,q); } free(m); } }
 printf("%d cuts, %d of them within a save (some %d instructions long): the new game %d, the one before %d, wrong %d\n",cuts,mid,vkend,newer,older,bad); return bad!=0; }
