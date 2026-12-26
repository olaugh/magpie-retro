/* games through game.c: every turn's review finds the engine's own play first with nothing lost, and going back leaves the board as it was */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../game.h"
u8*lexmem,*lvsmem; static u8*rdf(const char*n){FILE*f=fopen(n,"rb"); if(!f){perror(n);exit(1);} fseek(f,0,SEEK_END); long z=ftell(f); rewind(f); u8*b=malloc(z); fread(b,1,z,f); fclose(f); return b;}
int main(int c,char**v){ lexmem=rdf(v[1]);lvsmem=rdf(v[2]); long turns=0,bad=0,sum=0,mx=0; for(int g=atoi(v[3]);g<atoi(v[4]);g++){ game_new(g,g&1); while(!G.over){ game_ready(); wanted=1; generate(); Play x=top[0]; game_commit(&x); } u8 L[2][256]; u32 X[2][256]; memcpy(L,let,512); memcpy(X,crs,sizeof X); if(G.n>mx)mx=G.n; sum+=G.score[0]+G.score[1];
  int tiles=G.nbag+onboard; for(int i=0;i<27;i++)tiles+=G.rack[0][i]+G.rack[1][i]; if(tiles!=100){bad++;printf("game %d: %d tiles\n",g,tiles);}
  for(int n=0;n<G.n;n++){ game_analyze(n,10); turns++; if(G.t[n].lost||G.t[n].rank!=1){ if(bad++<5)printf("game %d turn %d of %d: rank %d lost %d (dir %d)\n",g,n,G.n,G.t[n].rank,G.t[n].lost,G.t[n].p.dir);} }
  game_goto(G.n); if(memcmp(L,let,512)||memcmp(X,crs,sizeof X)){bad++;puts("board differs");} }
 printf("%ld turns, %ld bad; longest game %ld turns, points a player %.1f\n",turns,bad,mx,(double)sum/2/(atoi(v[4])-atoi(v[3]))); return bad!=0; }
