#include <cstdio>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
using namespace std; typedef unsigned u32;
static vector<string> W; static map<vector<u32>,int> ids; static vector<vector<u32>> L;
static int build(size_t a,size_t b,size_t k){ vector<u32> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; u32 acc=W[a].size()==k+1; v.push_back((u32)(build(a,e,k+1)+1)<<6|acc<<5|(ch-64)); a=e; } if(v.empty())return -1; auto p=ids.insert({v,(int)L.size()}); if(p.second)L.push_back(v); return p.first->second; }
int main(int c,char**v){ FILE*f=fopen(v[1],"r"); char b[64]; while(fscanf(f,"%63s",b)==1)W.push_back(b); fclose(f); int root=build(0,W.size(),0); int N=L.size(); long A=0,none=0,ac=0; map<int,long> ind; vector<long> in(N,0); vector<int> h(N,0); for(int i=0;i<N;i++){ for(u32 a:L[i]){ A++; int t=(int)(a>>6)-1; if(t<0)none++; else {in[t]++; h[i]=max(h[i],h[t]+1);} if(a&32)ac++; } }
 printf("%d lists, %ld arcs, %ld without a child, %ld a word ends\n",N,A,none,ac); vector<long> s=in; sort(s.rbegin(),s.rend()); long t=0; for(int i=0;i<4096&&i<N;i++){ t+=s[i]; if(i==63||i==127||i==191||i==255||i==511||i==1023||i==4095)printf("popular %d: %.1f%% of all arcs\n",i+1,100.*t/A); }
 long one=0; for(int i=0;i<N;i++)one+=in[i]==1; printf("lists with one parent %ld; lists of one arc %ld\n",one,(long)count_if(L.begin(),L.end(),[](const vector<u32>&x){return x.size()==1;})); map<int,int> hh; for(int x:h)hh[x]++; for(auto&p:hh)printf("%d:%d ",p.first,p.second); puts(""); }
