#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct NES NES; NES*nes_new(const unsigned char*,int); void nes_step(NES*,int); void nes_pic(NES*,unsigned char*); int nes_bad(NES*); long long nes_cycles(NES*);
int main(int c,char**v){ static unsigned char b[3<<20],p[61440]; FILE*f=fopen(v[1],"rb"); int n=fread(b,1,sizeof b,f); fclose(f); NES*e=nes_new(b,n); if(!e){puts("no");return 1;} nes_step(e,atoi(v[2])); nes_pic(e,p); f=fopen(v[3],"wb"); fwrite(p,1,61440,f); fclose(f); printf("bad %d cycles %lld\n",nes_bad(e),nes_cycles(e)); }
