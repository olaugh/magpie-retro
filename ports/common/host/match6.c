/* small leave table against the full one: game pairs with the same bag */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../engine.h"
u8*lexmem,*lvsmem; int full6; static u8*rdf(const char*n){FILE*f=fopen(n,"rb"); if(!f){perror(n);exit(1);} fseek(f,0,SEEK_END); long z=ftell(f); rewind(f); u8*b=malloc(z); fread(b,1,z,f); fclose(f); return b;}
/* full 6-tile leaves, from the .klv16, by sorted key */
typedef unsigned long long U; static U*key; static s16*val; static long nk; static int KN; static u32*K; static const s16*V; static long vi;
static void walk(u32 i,U p,int n){ for(;;i++){ u32 x=K[i]; U q=p<<5|x>>24; if(x>>23&1){ if(n==5){key[nk]=q;val[nk++]=V[vi];} vi++; } if(x&0x3fffff)walk(x&0x3fffff,q,n+1); if(x>>22&1)return; } }
s16 leave6(const u8*t,u8 s){ U q=0; for(int i=0;i<7;i++)if(i!=s)q=q<<5|t[i]; long a=0,b=nk-1; while(a<b){long m=(a+b)/2; if(key[m]<q)a=m+1; else b=m;} return key[a]==q?val[a]:0; }
static const u8 dist[27]={2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
static unsigned long long rs; static unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs>>20;}
static int game(int seed,int who){ /* spread of the player with the small table, who = its seat */
 u8 bag[100],nb=0,r[2][27]={{0}},cnt[2]={0}; int sc[2]={0},zero=0,p=0; rs=seed*0x9E3779B97F4A7C15ull+1; for(int i=0;i<27;i++)for(int j=0;j<dist[i];j++)bag[nb++]=i; for(int i=99;i;i--){int j=rnd()%(i+1);u8 t=bag[i];bag[i]=bag[j];bag[j]=t;} board_clear();
 for(int q=0;q<2;q++)while(cnt[q]<7){r[q][bag[--nb]]++;cnt[q]++;}
 for(;;p^=1){ full6=p!=who; inbag=nb; memcpy(orack,r[!p],27); rack_set(r[p]); wanted=1; generate(); Play x=top[0]; if(x.dir==PASS||x.dir==EXCHANGE){ if(x.dir==EXCHANGE){ for(int i=0;i<x.n;i++){r[p][x.t[i]]--;cnt[p]--;} while(cnt[p]<7){r[p][bag[--nb]]++;cnt[p]++;} for(int i=0;i<x.n;i++){bag[nb++]=x.t[i]; int j=rnd()%nb;u8 t=bag[nb-1];bag[nb-1]=bag[j];bag[j]=t;} } if(++zero==6)break; continue; }
  zero=0; sc[p]+=x.score; board_play(&x); for(int i=0;i<x.len;i++)if(x.t[i]){r[p][x.t[i]&BLANK?0:x.t[i]]--;cnt[p]--;} while(cnt[p]<7&&nb){r[p][bag[--nb]]++;cnt[p]++;} if(!cnt[p]){for(int i=0;i<27;i++)sc[p]+=2*r[!p][i]*points[i];break;} }
 return sc[who]-sc[!who]; }
int main(int c,char**v){ lexmem=rdf(v[1]);lvsmem=rdf(v[2]); u8*d=rdf(v[3]); KN=*(u32*)d; K=(u32*)(d+4); long m=*(u32*)(d+4+KN*4); V=(s16*)(d+8+KN*4); key=malloc(m*8);val=malloc(m*2); walk(K[0]&0x3fffff,0,0); int a=atoi(v[4]),b=atoi(v[5]); double s=0,q=0; int n=0; for(int g=a;g<b;g++){ double x=(game(g,0)+game(g,1))/2.0; s+=x;q+=x*x;n++; } printf("%d pairs: small table %+.2f points a game, +-%.2f\n",n,s/n,1.96*sqrt((q/n-s*s/n/n)/n)); }
