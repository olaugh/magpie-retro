// mkdawg2 WORDS.txt OUT.g2 [1]: the word graphs for the two-way search on a 68000, forward and backward (1: forward alone)
//   file, big endian: u32 bytes in all, u32 first list forward, u32 first list backward (0: none), then the arcs. A place is counted in bytes from the file's start
//   arc, 4 bytes: end acc nochild lllll | place of the child's list (24 bits). Once the loader has added where the file lies, the arc read as a long is an address:
//   a 68000 (and a 68EC020) has 24 address lines and does not see the letter.
//   end is the byte's sign, so the move that reads it tests it, and btst leaves that flag alone
// Lists overlap as in mkdawg68.cpp: one whose arcs all stand in another may be that one's end; the order in a list is free
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
using namespace std; typedef uint32_t u32;
static map<vector<u32>,int> ids; static vector<vector<u32>> L; static vector<string> W; static vector<u32> out(3,0);
static int build(size_t a,size_t b,size_t k){ vector<u32> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; u32 acc=W[a].size()==k+1; v.push_back((u32)(build(a,e,k+1)+1)<<6|acc<<5|(ch-64)); a=e; } if(v.empty())return -1; sort(v.begin(),v.end()); auto it=ids.find(v); if(it!=ids.end())return it->second; int id=L.size(); ids[v]=id; L.push_back(v); return id; }
static void spell(u32 at,string s,vector<string>&S){ for(;;at+=4){ u32 a=out[at/4],o=a>>24; string t=s+char(64+(o&31)); if(o&64)S.push_back(t); if(!(o&32))spell(a&0xFFFFFF,t,S); if(o&128)return; } }
static u32 graph(vector<string> w,const char*name){ ids.clear(); L.clear(); W=w; sort(W.begin(),W.end()); int root=build(0,W.size(),0),N=L.size(); size_t raw=0; for(auto&l:L)raw+=l.size();
 map<u32,vector<int>> with; for(int i=0;i<N;i++)for(u32 a:L[i])with[a].push_back(i); vector<int> ord(N),guest(N,-1),host(N,-1); for(int i=0;i<N;i++)ord[i]=i; stable_sort(ord.begin(),ord.end(),[&](int a,int b){return L[a].size()>L[b].size();});
 for(auto&p:with)stable_sort(p.second.begin(),p.second.end(),[&](int a,int b){return L[a].size()<L[b].size();});
 for(int i:ord){ const vector<int>*r=0; for(u32 a:L[i]){auto&x=with[a]; if(!r||x.size()<r->size())r=&x;} for(int h:*r)if(guest[h]<0&&L[h].size()>L[i].size()&&includes(L[h].begin(),L[h].end(),L[i].begin(),L[i].end())){guest[h]=i;host[i]=h;break;} }
 vector<u32> at(N); u32 p=out.size(),first=p; for(int i=0;i<N;i++)if(host[i]<0){ u32 n=L[i].size(); for(int j=i;j>=0;j=guest[j])at[j]=p+n-L[j].size(); p+=n; } out.resize(p);
 for(int i=0;i<N;i++)if(host[i]<0)for(int j=i;j>=0;j=guest[j]){ vector<u32> own=L[j]; int g=guest[j]; if(g>=0){ vector<u32> d; set_difference(own.begin(),own.end(),L[g].begin(),L[g].end(),back_inserter(d)); own=d; }
   for(size_t m=0;m<own.size();m++){ u32 a=own[m],t=a>>6,o=(a&31)|(a&32)<<1; if(g<0&&m+1==own.size())o|=0x80; out[at[j]+m]=t?o<<24|at[t-1]*4:(o|0x20)<<24; } }
 vector<string> S; spell(at[root]*4,"",S); sort(S.begin(),S.end()); printf("%s: %zu words, %d lists, %zu arcs, %u with overlaps, %u bytes. %s\n",name,W.size(),N,raw,p-first,(p-first)*4,S==W?"All words check":"WRONG"); if(S!=W)exit(1); return at[root]*4; }
int main(int c,char**v){ FILE*f=fopen(v[1],"r"); char b[64]; vector<string> w; while(fscanf(f,"%63s",b)==1){string s=b; if(s.size()<=15&&s.size()>=2)w.push_back(s);} fclose(f); u32 a=graph(w,"forward"),z=0; if(c<4){ for(auto&s:w)reverse(s.begin(),s.end()); z=graph(w,"backward"); } out[0]=out.size()*4; out[1]=a; out[2]=z;
 f=fopen(v[2],"wb"); for(u32 x:out){fputc(x>>24,f);fputc(x>>16&255,f);fputc(x>>8&255,f);fputc(x&255,f);} fclose(f); printf("%s: %zu bytes\n",v[2],out.size()*4); }
