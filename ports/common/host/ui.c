/* the whole game on the host: a robot that plays through the buttons, or random buttons. ui LEX LVS SEED FRAMES robot|fuzz [PICTURE EVERY] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app.h"
#ifndef GBVIEW
#include "../big.h"
#include "screen.h"
#endif
u8*lexmem,*lvsmem; u8 *wkmem; static u8*rdf(const char*n){FILE*f=fopen(n,"rb"); if(!f){perror(n);exit(1);} fseek(f,0,SEEK_END); long z=ftell(f); rewind(f); u8*b=malloc(z); fread(b,1,z,f); fclose(f); return b;}
static Best bb[MAXTURNS]; Best*best_of(u8 n){ if(n>=MAXTURNS){puts("best_of range");abort();} return bb+n; }
static long fr,lim,from; static int robot,every; static const char*pic; static u32 rs=1; static u32 R(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
long games,plays,refused,reviews,sums;
#ifndef GBVIEW
static u8 px[224][SCRW];
void g_fill(u16 x,u8 y,u16 w,u8 h,u8 c){ if(x+w>SCRW||y+h>224){printf("fill outside %d %d %d %d\n",x,y,w,h);abort();} for(int j=0;j<h;j++)memset(px[y+j]+x,c,w); }
void g_bits(u16 x,u8 y,const u8*r,u8 h,u8 c){ for(int j=0;j<h;j++)for(int i=0;i<8;i++)if(r[j]<<i&0x80){ if(x+i>=SCRW||y+j>=224){extern char line[]; extern u8 best,at; printf("bits outside %d %d: \"%s\" side %d best %d at %d\n",x,y,line,side,best,at);abort();} px[y+j][x+i]=c;} }
static void save(int n){ char f[200]; sprintf(f,"%s%02d.ppm",pic,n); FILE*o=fopen(f,"wb"); fprintf(o,"P6 %d 224 255\n",SCRW); for(int y=0;y<224;y++)for(int x=0;x<SCRW;x++){u32 c=colors[light*2+(x>=PANX)][px[y][x]]; fputc(c>>16,o);fputc(c>>8,o);fputc(c,o);} fclose(o); }
static Kept kk[KEPTS]; void v_kept(Kept*k,u8 at,u8 save){ if(at>=KEPTS){if(!save)k->n=0;return;} if(save)kk[at]=*k; else *k=kk[at]; } static u32 R(void); u8 v_held(void){ return R()%400==0?1<<R()%8:0; }
void best_keep(u8 n){} u8 v_saved(void){return 0;} void v_keep(void){} void v_theme(void){} void v_busy(u8 on){} void v_work(void){} static u16 ht; u16 v_ticks(void){return ht+=7;}
#else
void save(int n);
#endif
static Play want; static int wn,phase_=-1; static u8 wsq[7],wt[7]; static int lastn=-1,tries;
static u8 think(void){ /* the next button */
 if(side==P_TITLE)return R()%20?0:(msel==0?K_A:K_U); if(side==P_SUM){ if(phase==2){sums++; return R()%6==0?K_S:R()%2?K_D:K_A;} return R()%30?0:K_A; }
 if(side==P_MOVES){reviews++; return R()%25==0?K_B:(R()&1)?K_R:(R()&1)?K_D:K_A;} 
 if(side==P_UNSEEN)return K_B;
 if(WATCHED){ static int calls; if(side==P_MENU)return R()%9==0?K_B:R()%3?K_D:K_A; if(G.over)return 0; calls++; return R()%60==0?1<<R()%8:halt&&R()%20==0?K_A:0; }     /* MAGPIE against itself: now and then any button */
 if(side==P_MENU){ int w=-1; for(int i=0;i<mn;i++){ if(!strcmp(mitem[i],"YES"))w=i; if(want.dir<=DOWN&&!strcmp(mitem[i],"PLAY"))w=i; if(want.dir==EXCHANGE&&!strcmp(mitem[i],"EXCHANGE"))w=i; if(want.dir==PASS&&!strcmp(mitem[i],"PASS"))w=i; } if(w<0)return K_B; return msel==w?K_A:msel<w?K_D:K_U; }
 if(G.turn!=you||G.over)return 0;
 if(focus==F_SWAP){ u8 c[27]={0}; for(int i=0;i<want.n;i++)c[want.t[i]]++; for(int i=0;i<7;i++)if(slotused[i])c[slot[i]]--; int need=0; for(int i=0;i<27;i++)need+=c[i]; if(!need)return K_S; if(slot[sel]!=255&&!slotused[sel]&&c[slot[sel]])return K_A; return K_R; }
 if(focus==F_BAG)return R()%3?K_A:K_L;
 if(focus!=F_BOARD&&focus!=F_RACK)return 0;
 if(lastn!=G.n){ lastn=G.n; tries=0; plays++; wanted=8; game_ready(); generate(); want=top[R()%3?0:R()%ntop]; if(R()%25==0){want=top[0]; want.dir=PASS; want.len=want.n=0;} wn=0; if(want.dir<=DOWN)for(int i=0;i<want.len;i++)if(want.t[i]){wsq[wn]=want.sq+(want.dir?16*i:i);wt[wn++]=want.t[i];} }
 if(want.dir>DOWN)return K_S;
 if(++tries>3000){printf("stuck: game turn %d, level %d, focus %d, cur %d, sel %d, side %d; want dir %d sq %d len %d tiles",G.n,level,focus,cur,sel,side,want.dir,want.sq,want.len); for(int q=0;q<want.len;q++)printf(" %d",want.t[q]); printf("; slots"); for(int q=0;q<7;q++)printf(" %d/%d",slot[q],slotused[q]); extern char line[]; printf("; pend"); for(int q=0;q<wn;q++)printf(" %d:%d",wsq[q],wt[q]); printf("; line %s; on the board:",line); for(int q=0;q<wn;q++){look(wsq[q]);printf(" %d/%d",kind,let[0][wsq[q]]);} extern Play pv; printf("; pv sq %d dir %d:",pv.sq,pv.dir); for(int q=0;q<pv.len;q++)printf(" %d",pv.t[q]); printf("; bad:"); for(int q=0;q<16&&badword[q];q++)printf("%c",64+badword[q]); printf("\n");abort();}
 if(focus==F_BOARD&&(cur&15)==14&&R()%4==0)return K_R;
 int k=0; for(;k<wn;k++){ look(wsq[k]); if(kind!=Q_PEND)break; } if(k==wn){refused+=tries>2900; return K_S;}
 if(cur!=wsq[k]){ if(focus==F_RACK)return K_U; int r=cur>>4,c=cur&15,wr=wsq[k]>>4,wc=wsq[k]&15; return r<wr?K_D:r>wr?K_U:c<wc?K_R:K_L; }
 if(focus==F_BOARD)return K_A; if(slot[sel]==(wt[k]&BLANK?0:wt[k])&&!slotused[sel])return K_A; return K_R; }
static char msg[64]; 
u8 v_pad(void){ static u8 up; static int shots; if(++fr>=lim){ printf("%ld frames: %ld games, %ld plays by the robot, %ld review steps\n",fr,games,plays,reviews); exit(0);} if(pic&&fr>=from&&fr%every==0&&shots<60)save(shots++); up^=1; if(up)return 0; if(!robot)return R()%3?1<<R()%8:0;
 extern volatile u8 asking; if(asking){ int c=asking; for(int k=0;k<wn;k++){look(wsq[k]); if(kind!=Q_PEND){ return c==(wt[k]&31)?K_A:K_R; }} }
 static int was; if(G.n<was&&G.n==0)games++; was=G.n; return think(); }
int main(int c,char**v){ lexmem=rdf(v[1]);lvsmem=rdf(v[2]); { static char wn[200]; strcpy(wn,v[2]); strcpy(strstr(wn,".gen.lvs"),".wk"); wkmem=rdf(wn); } rs=atoi(v[3])*2654435761u+1; lim=atol(v[4]); robot=v[5][0]=='r'; if(c>7){pic=v[6];every=atoi(v[7]);} if(c>8)from=atol(v[8]); level=atoi(v[3])%5; if(getenv("LIGHT"))light=1; if(getenv("NOLAB"))nolabels=1; if(getenv("NOPTS"))nopoints=1; if(getenv("VOW"))vowels=1; if(getenv("WATCH")){watch=1;lev1=atoi(getenv("WATCH"));} if(getenv("PACE"))pace=atoi(getenv("PACE")); if(getenv("CLK"))clk=atoi(getenv("CLK")); app(); }
