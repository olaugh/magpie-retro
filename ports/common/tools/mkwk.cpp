// mkwk IN.kwg WORDFEATS.csv twl|csw OUT.wk OUT.h : how well known each word is, for the weaker players, and their tables
// The model is the nerfed player of MAGPIE (branch nerfed-player-poc, src/impl/nerfed_player.c), made small: each word's playability,
// frequency and absence from English become one of 16 levels, kept in 2^18 half bytes (2^19 for CSW24); a word's level is the exclusive or of the three
// its hash points at. Everything else is tables: logits in 32nds, points in eighths.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <array>
#include <string>
#include <map>
#include <algorithm>
#include <functional>
using namespace std; typedef uint32_t u32; typedef uint8_t u8;
static const double CT[2][17]={{0.805,-0.656,-0.749,-0.149,0.584,0.531,0.523,0.610,-0.056,-0.226,0.456,-0.329,0.082,0.049,0.050,0.097,-0.246},{0.810,-0.624,-0.700,-0.330,0.671,0.478,0.527,0.466,-0.120,-0.281,0.311,-0.281,0.083,0.118,0.077,0.041,-0.261}};
static const double EX[8]={-2.344,-0.661,0.157,-0.149,0.182,0.176,0.215,0.319};
int main(int c,char**v){ if(c<6){puts("mkwk IN.kwg FEATS.csv twl|csw OUT.wk OUT.h");return 1;} const double*C=CT[v[3][0]=='c'];
 FILE*f=fopen(v[1],"rb"); vector<u32> K; u32 x; while(fread(&x,4,1,f)==1)K.push_back(x); fclose(f);
 struct F{double p,l;int a;}; map<string,F> m; f=fopen(v[2],"r"); char b[128]; while(fgets(b,128,f)){ char w[64]; F q; if(sscanf(b,"%63[A-Z],%lf,%lf,%d",w,&q.p,&q.l,&q.a)==4)m[w]=q; } fclose(f);
 vector<string> W; function<void(u32,string)> walk=[&](u32 i,string p){ for(;;i++){ string q=p+char(K[i]>>24); if(K[i]>>23&1&&q.size()<16)W.push_back(q); if(K[i]&0x3fffff)walk(K[i]&0x3fffff,q); if(K[i]>>22&1)return; } }; walk(K[0]&0x3fffff,"");
 vector<F> ft; vector<double> s; int miss=0; for(auto&w:W){ string t; for(char ch:w)t+=char(64+ch); auto it=m.find(t); F q={-2,-1,0}; if(it!=m.end())q=it->second; else miss++; ft.push_back(q); s.push_back(C[2]*q.p+C[3]*q.l+C[4]*q.a); }
 // 16 levels, finer where words are played: level 0 the best known. Boundaries by share of the range, the ends clipped at 0.1%
 vector<double> o=s; sort(o.begin(),o.end()); double lo=o[o.size()/1000],hi=o[o.size()-1-o.size()/1000]; vector<int> lev; double sp[16]={0},sl[16]={0},sa[16]={0}; int n[16]={0}; for(size_t i=0;i<s.size();i++){ int k=(int)((s[i]-lo)/(hi-lo)*16); k=max(0,min(15,k)); lev.push_back(k); sp[k]+=ft[i].p; sl[k]+=ft[i].l; sa[k]+=ft[i].a; n[k]++; }
 int B=W.size()*13/10<(1<<18)?18:19; u32 M=1u<<(B-16); const u32 Z=1u<<B; u8 P[256]; for(int i=0;i<256;i++)P[i]=i; u32 sd=12345; auto rn=[&]{sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return sd;}; vector<u8> T(Z); int tries=0; for(;;tries++){ for(int i=255;i;i--)swap(P[i],P[rn()%(i+1)]);
   vector<array<u32,3>> E; for(auto&w:W){ u8 h[7]; for(int j=0;j<7;j++){ u8 a=j*37; for(char ch:w)a=P[a^(u8)ch]; h[j]=a; } E.push_back({(u32)(h[0]|h[1]<<8|(h[6]&(M-1))<<16),(u32)(h[2]|h[3]<<8|(h[6]>>2&(M-1))<<16),(u32)(h[4]|h[5]<<8|(h[6]>>4&(M-1))<<16)}); }
   vector<u32> deg(Z),xr(Z); bool bad=false; for(u32 i=0;i<E.size();i++){ auto&e=E[i]; if(e[0]==e[1]||e[1]==e[2]||e[0]==e[2]){ // two the same cancel: the third alone decides
       u32 t=e[0]==e[1]?e[2]:e[1]==e[2]?e[0]:e[1]; deg[t]++; xr[t]^=i; } else for(u32 a:e){deg[a]++;xr[a]^=i;} }
   vector<u32> st,ord,at; for(u32 i=0;i<Z;i++)if(deg[i]==1)st.push_back(i); auto cells=[&](u32 i){ auto e=E[i]; vector<u32> r; if(e[0]==e[1])r={e[2]}; else if(e[1]==e[2])r={e[0]}; else if(e[0]==e[2])r={e[1]}; else r={e[0],e[1],e[2]}; return r; };
   while(!st.empty()){ u32 a=st.back(); st.pop_back(); if(deg[a]!=1)continue; u32 i=xr[a]; ord.push_back(i); at.push_back(a); for(u32 q:cells(i)){ deg[q]--; xr[q]^=i; if(deg[q]==1)st.push_back(q); } }
   if(ord.size()<E.size())bad=true; if(bad){ if(tries>50){puts("no table");return 1;} continue; } fill(T.begin(),T.end(),0); for(size_t k=ord.size();k-->0;){ u8 z=lev[ord[k]]; for(u32 q:cells(ord[k]))if(q!=at[k])z^=T[q]; T[at[k]]=z; } break; }
 f=fopen(v[4],"wb"); for(int i=0;i<(int)Z;i+=2)fputc(T[i]|T[i+1]<<4,f); fclose(f);
 f=fopen(v[5],"w"); auto row=[&](const char*fmt,vector<double> r){ fprintf(f," {"); for(size_t i=0;i<r.size();i++)fprintf(f,i?",%ld":"%ld",lround(r[i])); fprintf(f,"}%s\n",fmt); };
 fprintf(f,"/* made by tools/mkwk.cpp */\n#define WKM %d\n",M-1); fprintf(f,"static const u8 P[256] = {"); for(int i=0;i<256;i++)fprintf(f,i?",%d":"%d",P[i]); fprintf(f,"};\n");
 double R[4]={2200,1800,1400,1000}; vector<double> z; for(double r:R)z.push_back((r-1500)/300);
 fprintf(f,"/* the logit of missing a play, by its least known word */\nstatic const s16 KN[4][16] = {\n"); for(double q:z){ vector<double> r; for(int k=0;k<16;k++){ double t=n[k]?n[k]:1,p=sp[k]/t,l=sl[k]/t,a=sa[k]/t; r.push_back(32*(C[0]+C[1]*q+(C[2]+C[12]*q)*p+(C[3]+C[13]*q)*l+C[4]*a)); } row(",",r); } fprintf(f,"};\n");
 fprintf(f,"/* and what else adds to it: each word beyond the first, a blank, board tiles in it, 2 letters, 7 or more, each letter past 8, each board tile bridged there */\nstatic const s16 GE[4][7] = {\n"); for(double q:z){ double tp=min(1.,max(.25,1-.12*q)); row(",",{16*C[5],32*(C[6]+C[14]*q),32*C[7],32*(C[10]+C[15]*q),32*(C[11]+C[16]*q),32*tp*.35,32*tp*.7}); } fprintf(f,"};\nstatic const s8 NT[8] = {"); for(int i=0;i<8;i++)fprintf(f,"%ld,",lround(32*C[8]*i/7)); fprintf(f,"};\n");
 fprintf(f,"static const s16 LU[256] = {"); for(int i=0;i<256;i++){double u=(i+.5)/256; fprintf(f,"%ld,",lround(32*log(u/(1-u))));} fprintf(f,"};\n");
 for(int kind=0;kind<2;kind++){ fprintf(f,"static const s16 %s[4][128] = {\n",kind?"KS":"PS"); for(double q:z){ double sg=kind?exp(1.045-.229*q):exp(1.59233-.17506*q); vector<double> r; for(int i=0;i<128;i++)r.push_back(8*sg*-log(-log((i+.5)/128))); row(",",r); } fprintf(f,"};\n"); }
 fprintf(f,"/* exchanging: the constant, then 256ths for each eighth of a point the best play is ahead, vowels off 3, doubles, Q without U, a blank */\nstatic const s16 XC[4][2] = {\n"); for(double q:z)row(",",{32*(EX[0]+EX[2]*q),256*32*(EX[1]+EX[3]*q)/80}); fprintf(f,"};\n#define XV %ld\n#define XD %ld\n#define XQ %ld\n#define XB %ld\n",lround(32*EX[4]),lround(32*EX[5]),lround(32*EX[6]),lround(32*EX[7])); fclose(f);
 printf("%zu words, %d without data, table found in %d tries; levels:",W.size(),miss,tries+1); for(int k=0;k<16;k++)printf(" %d",n[k]); puts(""); }
