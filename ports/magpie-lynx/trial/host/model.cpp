// model D68 TRACE: what the trace's list visits would cost over a cartridge port, for several layouts and caches. Ticks of 1/16 us
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <list>
using namespace std; typedef unsigned u32;
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); vector<unsigned char> d; {int x; while((x=fgetc(f))!=EOF)d.push_back(x);} fclose(f); u32 n=d[1]<<16|d[2]<<8|d[3]; auto let=[&](u32 a){return d[4+a];};
 vector<u32> t; f=fopen(v[2],"rb"); { static u32 b[1<<20]; size_t k; while((k=fread(b,4,1<<20,f))>0)t.insert(t.end(),b,b+k);} fclose(f);
 struct Turn{ int bl,bag; vector<u32> l; long arcs; }; vector<Turn> T; Turn cur; cur.arcs=0; u32 prev=~0u-5;
 for(size_t i=0;i<t.size();i++){ if(t[i]==~0u){ cur.bl=t[i+1]; cur.bag=t[i+2]; i+=2; T.push_back(cur); cur.l.clear(); cur.arcs=0; prev=~0u-5; continue; } cur.arcs++; if(t[i]!=prev+1||(let(prev)&0x40))cur.l.push_back(t[i]); prev=t[i]; }
 vector<double> freq(n,0); size_t half=T.size()/2; for(size_t i=0;i<half;i++){ unordered_set<u32> s; for(u32 a:T[i].l)if(s.insert(a).second)freq[a]+=1; }   // from the first half of the games, used on the second
 auto len=[&](u32 a){ int k=1; while(!(let(a)&0x40)){a++;k++;} return k; };
 for(int bl=0;bl<3;bl++){ double V=0,A=0,D=0,N=0; vector<double> ds; for(size_t i=half;i<T.size();i++)if(T[i].bl==bl&&T[i].bag){ unordered_set<u32> s(T[i].l.begin(),T[i].l.end()); V+=T[i].l.size(); A+=T[i].arcs; D+=s.size(); N++; } printf("blanks %d: %.0f turns, arcs %.0f, list visits %.0f, different lists %.0f\n",bl,N,A/N,V/N,D/N); }
 // layout H: lists by frequency, dealt over 200 blocks from the front of each; bytes 2.4 an arc
 vector<u32> starts; for(u32 a=0;a<n;a++)if(freq[a]>0)starts.push_back(a); stable_sort(starts.begin(),starts.end(),[&](u32 a,u32 b){return freq[a]/len(a)>freq[b]/len(b);}); unordered_map<u32,int> off; vector<double> fill(200,0); int b=0; for(u32 a:starts){ off[a]=(int)fill[b]; fill[b]+=2.4*len(a); b=(b+1)%200; } printf("lists ever read %zu, blocks filled to %.0f\n",starts.size(),fill[0]);
 for(int kb:{0,8,16,24}) for(int bl=0;bl<3;bl++){ double tick=0,N=0,miss=0,worst=0,sk=0; for(size_t i=half;i<T.size();i++)if(T[i].bl==bl&&T[i].bag){ N++; double x=0; // LRU by bytes, a new turn starts empty
   list<u32> q; unordered_map<u32,list<u32>::iterator> in; double used=0; for(u32 a:T[i].l){ auto it=in.find(a); double z=2.4*len(a)+4; if(it!=in.end()){ q.splice(q.begin(),q,it->second); x+=150; continue; } int o=off.count(a)?off[a]:1300; miss++; sk+=o; x+=650+o*25+z*50; if(kb){ q.push_front(a); in[a]=q.begin(); used+=z; while(used>kb*1024){ u32 e=q.back(); q.pop_back(); in.erase(e); used-=2.4*len(e)+4; } } }
   tick+=x; worst=max(worst,x); }
  printf("cache %2d KB blanks %d: misses %.0f, skipped %.0f bytes each, port and copying %.2f s mean, %.2f worst\n",kb,bl,miss/N,sk/miss,tick/N/16e6,worst/16e6); }
}
