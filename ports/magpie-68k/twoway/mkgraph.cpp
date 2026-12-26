// mkgraph WORDS.csv OUT f|b [MAXLEN]: a minimal word graph for twoway.c, forward or of the words reversed. u32 count, then arcs: child << 8 | 0x40 last | 0x20 word | letter; list 1 is the root's
// Lists that are the tail of another share its arcs. MAXLEN: only words that long
#include <cstdio>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
using namespace std; typedef vector<unsigned> V; static map<V,int> reg; static vector<V> L;
static int build(const vector<string>&w,size_t a,size_t b,size_t d){ V v; while(a<b&&w[a].size()==d)a++; if(a==b)return 0; while(a<b){ size_t e=a; char c=w[a][d]; while(e<b&&w[e][d]==c)e++; unsigned end=w[a].size()==d+1,k=build(w,a,e,d+1); v.push_back((unsigned)(c-64)|end<<5|k<<8); a=e; } auto it=reg.find(v); if(it!=reg.end())return it->second; L.push_back(v); return reg[v]=L.size(); }
int main(int c,char**v){ vector<string> w; char b[256]; size_t mx=c>4?atoi(v[4]):15; FILE*f=fopen(v[1],"r"); while(fgets(b,256,f)){ string s=b; s.resize(s.find_first_of(",\r\n")); if(s.size()>1&&s.size()<=mx&&s[0]>='A'&&s[0]<='Z'){ if(v[3][0]=='b')reverse(s.begin(),s.end()); w.push_back(s);} } fclose(f); sort(w.begin(),w.end()); int root=build(w,0,w.size(),0); size_t n=L.size();
 map<V,pair<int,int>> tail; for(size_t i=0;i<n;i++)for(size_t k=1;k<L[i].size();k++)tail.insert({V(L[i].begin()+k,L[i].end()),{(int)i,(int)k}}); vector<unsigned> at(n,0),out(1,0); auto put=[&](size_t i){ at[i]=out.size(); for(size_t k=0;k<L[i].size();k++)out.push_back(L[i][k]|(k+1==L[i].size()?0x40:0)); }; put(root-1);
 for(size_t i=0;i<n;i++)if(!at[i]&&!tail.count(L[i]))put(i); for(;;){ bool more=false; for(size_t i=0;i<n;i++)if(!at[i]){ auto p=tail[L[i]]; if(at[p.first])at[i]=at[p.first]+p.second; else more=true; } if(!more)break; }
 for(size_t i=1;i<out.size();i++){ unsigned k=out[i]>>8; out[i]=(out[i]&255)|(k?at[k-1]:0)<<8; } unsigned N=out.size(); f=fopen(v[2],"wb"); fwrite(&N,4,1,f); fwrite(out.data(),4,N,f); fclose(f); printf("%s: %zu words, %zu lists, %u arcs\n",v[2],w.size(),n,N-1); }
