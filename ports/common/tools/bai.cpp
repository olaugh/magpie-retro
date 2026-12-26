// bai TABLE..: replays ways of choosing which play to sample, from host/bai.c's tables; how good the play chosen is (win% lost against the best by all samples)
#include <cstdio>
#include <vector>
#include <cmath>
#include <cstring>
using namespace std; struct Pos{int n0; vector<vector<double>> w,e;}; 
int main(int c,char**v){ vector<Pos> P; for(int i=1;i<c;i++){ FILE*f=fopen(v[i],"r"); char l[400]; while(fgets(l,400,f)){ if(l[0]=='P'){Pos p;int g;sscanf(l,"P %d %d",&g,&p.n0);p.w.resize(5);p.e.resize(5);P.push_back(p);} else {char*q=l;int k;for(int a=0;a<5;a++){int x,y;sscanf(q,"%d %d%n",&x,&y,&k);q+=k;P.back().w[a].push_back(x);P.back().e[a].push_back(y);}} } fclose(f);} 
 int B[]={5,10,15,25,40,60,100,200}; printf("%zu positions. win%% lost (and how often the best play is found) after N samples in all\n%-22s",P.size(),"");for(int b:B)printf("%14d",b);puts("");
 for(int rule=0;rule<4;rule++){ static const char*nm[]={"all alike","top two, 2 first","top two, 3 first","top two, 5 first"}; double lost[8]={0},hit[8]={0},sq[8]={0}; long n=0; for(auto&p:P){ int N=p.w[0].size(),lap=p.n0/7; double tr[5],te[5]; int bt=0; for(int a=0;a<5;a++){tr[a]=te[a]=0;for(int k=0;k<N;k++)tr[a]+=p.w[a][k],te[a]+=p.e[a][k]; tr[a]/=N*2.5;te[a]/=N;if(tr[a]>tr[bt])bt=a;}
   int step=(100+lap-1)/lap*lap; double pl[8]={0},ph[8]={0};int reps=0; for(int st=0;st+200<=N;st+=step,reps++){ double W[5]={0},E[5]={0};int m[5]={0}; int F=rule==1?2:rule==2?3:5; for(int s=1,bi=0;s<=200;s++){ auto best=[&]{int j=0;for(int i=1;i<5;i++)if(m[i]){double x=W[i]/m[i],y=W[j]/m[j];if(x>y||(x==y&&E[i]/m[i]>E[j]/m[j]))j=i;}return j;}; int a=0; for(int i=0;i<5;i++)if(m[i]<m[a])a=i;
       if(rule&&m[a]>=F){int b=best();double lz=1e99;int ch=0;for(int i=0;i<5;i++)if(i!=b){double d=floor(W[b]*16/m[b])-floor(W[i]*16/m[i]);if(d<0)d=0;double z=d*d*m[b]*m[i]/(m[b]+m[i]);if(z<lz)lz=z,ch=i;}a=m[ch]<m[b]?ch:b;}
       W[a]+=p.w[a][st+m[a]];E[a]+=p.e[a][st+m[a]];m[a]++; if(s==B[bi]){int j=best();pl[bi]+=tr[bt]-tr[j];ph[bi]+=j==bt;bi++;} } }
   for(int b=0;b<8;b++){lost[b]+=pl[b]/reps;sq[b]+=pow(pl[b]/reps,2);hit[b]+=ph[b]/reps;} n++; }
  printf("%-22s",nm[rule]);for(int b=0;b<8;b++)printf("  %5.2f (%3.0f%%)",lost[b]/n,100*hit[b]/n);puts(""); } }
