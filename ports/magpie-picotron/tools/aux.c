// per node (sibling list from it): M letters, AM accepting letters, SU letters anywhere below, LN possible remaining lengths
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static uint32_t *K,*M,*AM,*SU,*LN; static char*dn; static long n;
static void go(uint32_t i){ if(dn[i])return; uint32_t x=K[i],a=x&0x3fffff,t=1u<<(x>>24),m=t,am=0,su=t,ln=0;
 if(x&0x800000){am=t;ln=2;} if(a){go(a);su|=SU[a];ln|=LN[a]<<1;}
 if(!(x&0x400000)&&i+1<n){go(i+1);m|=M[i+1];am|=AM[i+1];su|=SU[i+1];ln|=LN[i+1];}
 M[i]=m;AM[i]=am;SU[i]=su;LN[i]=ln&0xffff;dn[i]=1;}
static void wr(const char*d,const char*f,uint32_t*a){char p[999];snprintf(p,999,"%s/%s.bin",d,f);FILE*h=fopen(p,"wb");fwrite(a,4,n,h);fclose(h);}
int main(int c,char**v){char p[999];snprintf(p,999,"%s/kwg.bin",v[1]);FILE*h=fopen(p,"rb");fseek(h,0,2);n=ftell(h)/4;rewind(h);
 K=malloc(4*n);fread(K,4,n,h);M=calloc(n,4);AM=calloc(n,4);SU=calloc(n,4);LN=calloc(n,4);dn=calloc(n,1);
 for(long i=2;i<n;i++)go(i);
 wr(v[1],"m",M);wr(v[1],"am",AM);wr(v[1],"su",SU);wr(v[1],"ln",LN);return 0;}
