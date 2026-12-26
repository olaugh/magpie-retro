// mkdawg WORDS.txt OUT.dwg [MAXLEN] [MINLEN]: the word graph for the 5150, a minimal DAWG in two planes
//   file: u16 regions, then for each region u16 arcs, that many letter bytes, that many u16 children (little endian)
//   letter byte: lllll end acc hi   letter 1-26, end: last arc of its list, acc: a word ends here, hi: the child is in the next region (cyclic)
//   child: its first arc's number in that region, 0 none. Region 0's arc 1 is the root list's first. Arc 0 of a region is empty
// Lists overlap: one whose arcs all stand in another may be that one's end. Arcs of a list are in any order.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <map>
#include <array>
#include <algorithm>
using namespace std; typedef uint32_t u32; typedef uint64_t u64;
static map<vector<u32>,int> ids; static vector<vector<u32>> L; static vector<string> W; // arc: (child+1)<<6 | acc<<5 | letter
static int build(size_t a,size_t b,size_t k){ vector<u32> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; u32 acc=W[a].size()==k+1; v.push_back((u32)(build(a,e,k+1)+1)<<6|acc<<5|(ch-64)); a=e; } if(v.empty())return -1; sort(v.begin(),v.end()); auto it=ids.find(v); if(it!=ids.end())return it->second; int id=L.size(); ids[v]=id; L.push_back(v); return id; }
int main(int c,char**v){ size_t mx=c>3?atoi(v[3]):15,mn=c>4?atoi(v[4]):2; FILE*f=fopen(v[1],"r"); char b[64]; while(fscanf(f,"%63s",b)==1){string s=b; if(s.size()<=mx&&s.size()>=mn)W.push_back(s);} fclose(f); int root=build(0,W.size(),0); int N=L.size();
 // who hosts whom: the largest lists first, each at the end of the smallest list that holds it and hosts none
 map<u32,vector<int>> with; for(int i=0;i<N;i++)for(u32 a:L[i])with[a].push_back(i); vector<int> ord(N),guest(N,-1),host(N,-1); for(int i=0;i<N;i++)ord[i]=i; stable_sort(ord.begin(),ord.end(),[&](int a,int b){return L[a].size()>L[b].size();}); size_t raw=0; for(auto&l:L)raw+=l.size();
 for(auto&p:with)stable_sort(p.second.begin(),p.second.end(),[&](int a,int b){return L[a].size()<L[b].size();});
 for(int i:ord){ if(i==root)continue; const vector<int>*r=0; for(u32 a:L[i]){auto&x=with[a]; if(!r||x.size()<r->size())r=&x;} for(int h:*r)if(guest[h]<0&&L[h].size()>L[i].size()&&includes(L[h].begin(),L[h].end(),L[i].begin(),L[i].end())){guest[h]=i;host[i]=h;break;} }
 // chains: the outermost list, then what its guest leaves over, and so on
 struct Chain{vector<int> m; size_t n;}; vector<Chain> ch; vector<int> of(N),at(N); for(int i=0;i<N;i++)if(host[i]<0){ Chain q; q.n=L[i].size(); for(int j=i;j>=0;j=guest[j]){of[j]=ch.size(); at[j]=q.n-L[j].size(); q.m.push_back(j);} ch.push_back(q); } size_t tot=0; for(auto&q:ch)tot+=q.n;
 // regions of 65535 arcs, in order of first use, depth first. Two need no care: next of one is the other. With three, a list wanted from the wrong one is copied
 int R=tot<=2*65535u?(tot<=65535?1:2):3; struct Reg{vector<unsigned char>l;vector<uint16_t>p;vector<array<int,2>> todo; map<int,int> pos;}; 
 struct G{ vector<unsigned char> l; vector<uint16_t> p; map<int,int> pos; }; vector<G> g(R); for(auto&x:g){x.l.push_back(0);x.p.push_back(0);}
 vector<pair<int,int>> q; size_t copies=0; vector<char> placed(ch.size());
 auto place=[&](int r,int k){ G&x=g[r]; int s=x.l.size(); x.pos[k]=s; if(placed[k])copies+=ch[k].n; placed[k]=1; x.l.resize(s+ch[k].n); x.p.resize(s+ch[k].n); q.push_back({r,k}); };
 auto room=[&](int r,int k){return g[r].l.size()+ch[k].n<=65536;};
 place(0,of[root]); if(at[root]!=0||g[0].pos[of[root]]!=1){puts("root");return 1;}
 for(size_t i=0;i<q.size();i++){ int r=q[i].first; Chain&k=ch[q[i].second]; int s=g[r].pos[q[i].second]; for(size_t m=0;m<k.m.size();m++){ vector<u32> own=L[k.m[m]]; if(m+1<k.m.size()){ vector<u32> d; set_difference(own.begin(),own.end(),L[k.m[m+1]].begin(),L[k.m[m+1]].end(),back_inserter(d)); own=d; } int w=s+at[k.m[m]];
    for(size_t j=0;j<own.size();j++,w++){ u32 a=own[j]; int t=(int)(a>>6)-1; unsigned char o=(a&31)<<3|(a>>5&1)<<1; bool last=m+1==k.m.size()&&j+1==own.size(); if(last)o|=4; uint16_t p=0;
     if(t>=0){ int k2=of[t],n=(r+1)%R; bool hi; if(g[r].pos.count(k2))hi=false; else if(R>1&&g[n].pos.count(k2))hi=true; else if(room(r,k2)){place(r,k2);hi=false;} else if(R>1&&room(n,k2)){place(n,k2);hi=true;} else {printf("no room: %zu arcs with overlaps\n",tot);return 1;} G&y=g[hi?n:r]; p=y.pos[k2]+at[t]; if(hi)o|=1; } g[r].l[w]=o; g[r].p[w]=p; } } }
 f=fopen(v[2],"wb"); auto w16=[&](unsigned x){fputc(x&255,f);fputc(x>>8,f);}; w16(R); size_t n=0; for(auto&x:g){ w16(x.l.size()&65535); fwrite(x.l.data(),1,x.l.size(),f); for(auto p:x.p)w16(p); n+=x.l.size(); } fclose(f);
 // check: spell every word out of what was written
 vector<string> S; vector<pair<int,int>> dummy; struct Rec{ static void go(vector<G>&g,int r,int i,string s,vector<string>&S){ int R=g.size(); for(;;i++){ int o=g[r].l[i]; string t=s+char(64+(o>>3)); if(o&2)S.push_back(t); if(g[r].p[i])go(g,(r+(o&1))%R,g[r].p[i],t,S); if(o&4)return; } } }; Rec::go(g,0,1,"",S); sort(S.begin(),S.end()); vector<string> T=W; sort(T.begin(),T.end());
 printf("%s, %zu to %zu letters: %zu words, %d lists, %zu arcs, %zu with overlaps, %zu copied, %d regions of",v[2],mn,mx,W.size(),N,raw,tot,copies,R); for(auto&x:g)printf(" %zu",x.l.size()); printf(": %zu bytes. %s\n",n*3,S==T?"All words check":"WRONG"); return S!=T; }
