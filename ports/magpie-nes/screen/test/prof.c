/* prof ROM FUN SCRIPT...: as shot, and a word =x presses x and then says which functions the next 20 frames went to. FUN: group address name, from readelf */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "n5h.c"
static struct{int g,a;char n[40];i64 c;}f[2000]; static int nf; static short *own[6]; static i64 last; static int cur=-1,on;
static void hook(NES*n,u16 pc,u8 a,u8 x,u8 y){ if(!on)return; if(cur>=0)f[cur].c+=n->cyc-last; last=n->cyc; int g=pc>=0xC000||pc<0x8000?5:(n->reg[0x14]&127)/2; cur=g<6?own[g][pc]:-1; }
static unsigned char b[4<<20]; static int cmp(const void*a,const void*b){ i64 x=*(i64*)((char*)a+offsetof(__typeof__(f[0]),c)),y=*(i64*)((char*)b+offsetof(__typeof__(f[0]),c)); return x<y?1:x>y?-1:0; }
int main(int c,char**v){ FILE*o=fopen(v[1],"rb"); int n=fread(b,1,sizeof b,o); fclose(o); NES*e=nes_new(b,n); o=fopen(v[2],"r"); while(fscanf(o,"%d %x %39s",&f[nf].g,&f[nf].a,f[nf].n)==3)nf++; for(int i=0;i<6;i++){own[i]=malloc(131072);memset(own[i],-1,131072);}
 for(int i=0;i<nf;i++)for(int a=f[i].a;a<65536;a++){int q=own[f[i].g][a]; if(q<0||f[q].a<=f[i].a)own[f[i].g][a]=i;} memset(hookat,1,65536); static const char k[]="absTudlr";
 for(int i=3;i<c;i++){ char*s=v[i]; if(s[0]>='0'&&s[0]<='9'){nes_step(e,atoi(s));continue;} int p=s[0]=='='; int bit=128>>(strchr(k,s[p])-k); if(p){on=1;last=e->cyc;cur=-1;} nes_pad(e,bit);nes_step(e,3);nes_pad(e,0);nes_step(e,p?(getenv("LEN")?atoi(getenv("LEN")):17):5); if(p){on=0; static __typeof__(f[0]) h[2000]; memcpy(h,f,sizeof f); qsort(h,nf,sizeof h[0],cmp); i64 t=0; for(int j=0;j<nf;j++)t+=h[j].c; printf("%s:",s); for(int j=0;j<16;j++)printf(" %s %lld,",h[j].n,(long long)h[j].c); printf(" of %lld\n",(long long)t); for(int j=0;j<nf;j++)f[j].c=0;} } }
