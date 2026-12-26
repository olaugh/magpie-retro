#include <stdio.h>
#include <stdlib.h>
#include "../game.h"
u8*lexmem,*lvsmem; static u8*rdf(const char*n){FILE*f=fopen(n,"rb"); if(!f){perror(n);exit(1);} fseek(f,0,SEEK_END); long z=ftell(f); rewind(f); u8*b=malloc(z); fread(b,1,z,f); fclose(f); return b;}
int main(int c,char**v){ lexmem=rdf(v[1]);lvsmem=rdf(v[2]); u32 lost=0; for(int g=0;g<4;g++){ game_new(g+1,0); while(!G.over){ game_ready(); wanted=1; generate(); if(c>3)printf("%d.%d steps %u plays %u blank %d\n",g,G.n,steps,plays_seen,rk[0]); game_commit(&top[0]); } lost+=G.score[0]*1000+G.score[1]; printf("game %d turns %d sum %08x\n",g+1,G.n,lost);} }
