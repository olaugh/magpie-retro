// size WORDS.txt [MAXLEN]: exact sizes of a minimal DAWG of the words, in several packings
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <functional>
#include <set>
using namespace std; typedef uint32_t u32;
struct Arc{int l; bool acc; int to;}; // to: list id, -1 none
static map<vector<u32>,int> ids; static vector<vector<Arc>> lists; static vector<string> W; static vector<int> perm(27);
static int build(size_t a,size_t b,size_t k){ vector<Arc> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; Arc r; r.l=ch-64; r.acc=W[a].size()==k+1; r.to=build(a,e,k+1); v.push_back(r); a=e; } if(v.empty())return -1;
 sort(v.begin(),v.end(),[](const Arc&x,const Arc&y){return perm[x.l]<perm[y.l];}); vector<u32> key; for(auto&r:v)key.push_back((u32)(r.to+1)<<6|r.acc<<5|r.l); auto it=ids.find(key); if(it!=ids.end())return it->second; int id=lists.size(); ids[key]=id; lists.push_back(v); return id; }
// tails shared: a list that is the end of another needs no room of its own
static size_t shared(){ map<vector<u32>,int> s; vector<vector<u32>> ks; for(auto&p:ids)ks.push_back(p.first); sort(ks.begin(),ks.end(),[](const vector<u32>&a,const vector<u32>&b){return a.size()>b.size();}); set<vector<u32>> tails; size_t n=0; for(auto&k:ks){ if(tails.count(k))continue; n+=k.size(); for(size_t i=1;i<k.size();i++)tails.insert(vector<u32>(k.begin()+i,k.end())); } return n; }
int main(int c,char**v){ size_t mx=c>2?atoi(v[2]):15; FILE*f=fopen(v[1],"r"); char b[64]; while(fscanf(f,"%63s",b)==1)if(string(b).size()<=mx)W.push_back(b); fclose(f);
 for(int o=0;o<2;o++){ ids.clear(); lists.clear(); if(!o)for(int i=0;i<27;i++)perm[i]=i; else { /* rare in arcs first, so that common ones end lists */ const char*q="QJXZWVKFYHBPGMUOCADNLTRISE"; for(int i=0;i<26;i++)perm[q[i]-64]=i; const char*z=c>3?v[3]:0; if(z)for(int i=0;i<26;i++)perm[z[i]-64]=i; }
  build(0,W.size(),0); size_t arcs=0; map<int,size_t> len; vector<size_t> refs(lists.size()); size_t none=0,acc=0; for(auto&l:lists){arcs+=l.size(); len[l.size()]++; for(auto&a:l){ if(a.to<0)none++; else refs[a.to]++; acc+=a.acc;} }
  size_t sh=shared(); printf("%s to %zu letters, %s: %zu words, %zu lists, %zu arcs, %zu with tails shared; %zu arcs lead nowhere, %zu end a word\n",v[1],mx,o?"rare first":"alphabet",W.size(),lists.size(),arcs,sh,none,acc);
  printf("   list lengths:"); for(auto&p:len)if(p.first<8)printf(" %d:%zu",p.first,p.second); puts("");
  // entropy of the child reference: how much a variable length code could save
  { map<int,size_t> m; for(auto&l:lists)for(auto&a:l)m[a.to]++; double h=0; for(auto&p:m)h-=p.second*log2((double)p.second/arcs); double hl=0; map<int,size_t> q; for(auto&l:lists)for(size_t i=0;i<l.size();i++)q[l[i].l<<2|l[i].acc<<1|(i+1==l.size())]++; for(auto&p:q)hl-=p.second*log2((double)p.second/arcs);
    printf("   entropy an arc: child %.2f bits, letter and flags %.2f bits: %.0f KB\n",h/arcs,hl/arcs,(h+hl)/8/1024);
    vector<size_t> r; for(auto&p:m)r.push_back(p.second); sort(r.rbegin(),r.rend()); size_t t=0,i=0; for(;i<r.size()&&i<4096;i++){ t+=r[i]; if(i==255||i==511||i==1023||i==4095)printf("   the %zu commonest children: %.1f%% of arcs\n",i+1,100.*t/arcs);} }
 } }
