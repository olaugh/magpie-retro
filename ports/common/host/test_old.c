/* the shared engine against magpie-retro's: same best equity at every turn of games; every play laid by hand scores the same */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../engine.h"
#undef BLANK
#include "../../magpie-retro/inc/scrabble.h"
#include "../../magpie-retro/inc/kwg.h"
#include "../../magpie-retro/inc/klv.h"
extern s16 lval[128];
extern const uint32_t kwg_data[]; extern const uint8_t klv_data[]; static uint32_t wc[2500]; static KLV klv; static GameState G; static MoveList ML;
void draw_char(int x,int y,char c,int p){} void draw_number(int x,int y,int n,int p){}
u8 *lexmem,*lvsmem; static u8*rdf(const char*n){FILE*f=fopen(n,"rb"); if(!f){perror(n);exit(1);} fseek(f,0,SEEK_END); long z=ftell(f); rewind(f); u8*b=malloc(z); fread(b,1,z,f); fclose(f); return b;}
s16 leave6(const u8*t,u8 skip){ Rack r; memset(&r,0,sizeof r); for(int i=0;i<7;i++)if(i!=skip){r.counts[t[i]]++;r.total++;} return klv_get_leave_value(&klv,&r); }
int main(int c,char**v){ lexmem=rdf(v[1]); lvsmem=rdf(v[2]); int a=atoi(v[3]),b=atoi(v[4]); klv_init(&klv,klv_data,wc); long turns=0,bad=0,badl=0,badc=0,badtop=0,laidn=0,st=0,mx=0;
 for(int g=a;g<b;g++){ rng_seed(g); game_init(&G); board_update_cross_sets(&G.board,kwg_data); board_clear();
  for(int t=0;t<100&&!game_is_over(&G);t++){ Player*p=&G.players[G.current_player],*o=&G.players[1-G.current_player]; generate_moves(&G.board,&p->rack,&o->rack,kwg_data,&klv,&G.bag,&ML);
   inbag=G.bag.count; memcpy(orack,o->rack.counts,27); rack_set(p->rack.counts); { u8 rt[7],n=0; for(int z=0;z<27;z++)for(int y=0;y<p->rack.counts[z];y++)rt[n++]=z; for(int k=1;k<(1<<n);k++){ Rack r; memset(&r,0,sizeof r); for(int i=0;i<n;i++)if(!(k>>i&1)){r.counts[rt[i]]++;r.total++;} int e=klv_get_leave_value(&klv,&r); if(e!=lval[k]&&inbag){ if(badl++<4)printf("leave of %d tiles: klv %d mine %d:",r.total,e,lval[k]),({for(int i=0;i<n;i++)printf(" %d%s",rt[i],k>>i&1?"x":"");}),puts(""); } } }
   wanted=1; generate(); turns++; st+=steps; if(steps>mx)mx=steps; Move*m=&ML.moves[0]; Play q=top[0]; int oe=ML.count?m->equity:-32000; if(ML.count&&m->move_type==GAME_EVENT_EXCHANGE){ /* the old engine leaves an exchange's equity unset */ Rack r=p->rack; for(int k=0;k<m->tiles_played;k++){r.counts[m->tiles[k]]--;r.total--;} oe=klv_get_leave_value(&klv,&r); }
   if(oe!=q.eq){ if(bad++<3)printf("game %d turn %d: old %d (score %d type %d at %d,%d dir %d len %d), mine %d (score %d dir %d sq %02x len %d) bag %d\n",g,t,oe,m->score>>3,m->move_type,m->row_start,m->col_start,m->dir,m->tiles_length,q.eq,q.score,q.dir,q.sq,q.len,inbag);}
   /* the best 10, each laid by hand */
   wanted=10; generate(); if(top[0].eq!=q.eq)badtop++; for(int i=0;i<ntop;i++){ if(i&&top[i].eq>top[i-1].eq)badtop++; Play x=top[i],y; if(x.dir>DOWN)continue; u8 sq[7],tl[7],n=0; for(int k=0;k<x.len;k++)if(x.t[k]){sq[n]=x.dir?x.sq+k*16:x.sq+k;tl[n++]=x.t[k];} u8 r=check_play(sq,tl,n,&y); laidn++; if(r||y.score!=x.score||y.eq!=x.eq){ if(badc++<2)printf("laid: game %d turn %d error %d score %d/%d eq %d/%d n %d dir %d/%d sq %02x/%02x\n",g,t,r,y.score,x.score,y.eq,x.eq,n,y.dir,x.dir,y.sq,x.sq);} }
   if(!ML.count){game_pass(&G);continue;} if(m->move_type==GAME_EVENT_EXCHANGE){ if(!game_exchange(&G,m->tiles,m->tiles_played))game_pass(&G); continue;}
   Play z; memset(&z,0,sizeof z); z.dir=m->dir; z.sq=m->row_start<<4|m->col_start; z.len=m->tiles_length; for(int i=0;i<z.len;i++)z.t[i]=m->tiles[i]==0xFF?0:m->tiles[i]; if(!game_play_move(&G,m)){puts("refused");break;} board_update_cross_sets_for_move(&G.board,kwg_data,m); board_play(&z);
   for(int d=0;d<2;d++)for(int r=0;r<15;r++)for(int q=0;q<15;q++){ int i=r*15+q,j=r<<4|q; if(let[d][j])continue; uint32_t x=(d?G.board.v_cross_sets:G.board.h_cross_sets)[i]&ALL_LETTERS; if(x!=crs[d][j]){ if(bad++<3)printf("cross set d%d %02x old %x mine %x\n",d,j,x,crs[d][j]); } } } }
 printf("%ld turns, %ld differ, %ld leaves; %ld plays laid by hand, %ld differ; lists out of order %ld; nodes a turn %ld, most %ld\n",turns,bad,badl,laidn,badc,badtop,st/turns,mx); return bad||badc||badtop; }
