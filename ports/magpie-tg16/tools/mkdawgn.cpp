// mkdawg68 WORDS.txt OUT.d68: the word graph of the 68000 machines, a minimal DAWG read left to right, in two planes
//   file: u32 n (big endian), n letter bytes (one more if n is odd), n children (u16, big endian)
//   letter byte: hi end acc lllll   letter 1-26, acc: a word ends here, end: last arc of its list, hi: the child is in the next region
//   An arc's number is region << 16 | place; its child is the list that starts at the same region (hi: the next one, after the last the first) << 16 | child; child 0: none
//   Arc 1 is the root's first. It is the format of magpie-dos/pc5150 (host/mkdawg.cpp, whose first half this is) with the regions joined up and the words turned round.
// Lists overlap: one whose arcs all stand in another may be that one's end. Arcs of a list are in any order.
// A list may have to stand in two regions: only if lists that lead to it stand in all three. Annealing looks for the places with the least of that.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <random>
using namespace std; typedef uint32_t u32;
static map<vector<u32>,int> ids; static vector<vector<u32>> L; static vector<string> W; // arc: (child+1)<<6 | acc<<5 | letter
static int build(size_t a,size_t b,size_t k){ vector<u32> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; u32 acc=W[a].size()==k+1; v.push_back((u32)(build(a,e,k+1)+1)<<6|acc<<5|(ch-64)); a=e; } if(v.empty())return -1; sort(v.begin(),v.end()); auto it=ids.find(v); if(it!=ids.end())return it->second; int id=L.size(); ids[v]=id; L.push_back(v); return id; }
struct Chain{vector<int> m; size_t n;};
int main(int c,char**v){ FILE*f=fopen(v[1],"r"); char b[64]; while(fscanf(f,"%63s",b)==1){string s=b; if(s.size()<=15&&s.size()>=2)W.push_back(s);} fclose(f); sort(W.begin(),W.end()); int root=build(0,W.size(),0); int N=L.size();
 map<u32,vector<int>> with; for(int i=0;i<N;i++)for(u32 a:L[i])with[a].push_back(i); vector<int> ord(N),guest(N,-1),host(N,-1); for(int i=0;i<N;i++)ord[i]=i; stable_sort(ord.begin(),ord.end(),[&](int a,int b){return L[a].size()>L[b].size();}); size_t raw=0; for(auto&l:L)raw+=l.size();
 for(auto&p:with)stable_sort(p.second.begin(),p.second.end(),[&](int a,int b){return L[a].size()<L[b].size();});
 for(int i:ord){ if(i==root)continue; const vector<int>*r=0; for(u32 a:L[i]){auto&x=with[a]; if(!r||x.size()<r->size())r=&x;} for(int h:*r)if(guest[h]<0&&L[h].size()>L[i].size()&&includes(L[h].begin(),L[h].end(),L[i].begin(),L[i].end())){guest[h]=i;host[i]=h;break;} }
 vector<Chain> ch; vector<int> of(N),at(N); for(int i=0;i<N;i++)if(host[i]<0){ Chain q; q.n=L[i].size(); for(int j=i;j>=0;j=guest[j]){of[j]=ch.size(); at[j]=q.n-L[j].size(); q.m.push_back(j);} ch.push_back(q); } size_t tot=0; for(auto&q:ch)tot+=q.n;
 int M=ch.size(); // chains and what they lead to; every arc of a chain's outermost list is all it holds
 vector<vector<int>> kid(M); for(int k=0;k<M;k++){ auto&q=kid[k]; for(u32 a:L[ch[k].m[0]])if(a>>6)q.push_back(of[(a>>6)-1]); sort(q.begin(),q.end()); q.erase(unique(q.begin(),q.end()),q.end()); }
 int R=tot<65536?1:tot+tot/50<2*65535?2:3; vector<unsigned char> in(M,0); // in: a bit for each region it stands in
 if(R==1)fill(in.begin(),in.end(),1);
 else { // regions fill to the brim but the last. Two: any place does. Three: annealing, a chain with parents in all three regions has two copies
  vector<int> home(M,-1),o; { vector<char> s(M); vector<int> st={of[root]}; while(!st.empty()){int k=st.back(); st.pop_back(); if(s[k])continue; s[k]=1; o.push_back(k); for(size_t i=kid[k].size();i-->0;)st.push_back(kid[k][i]);} }
  size_t cap=64750,n=0; int r=0; for(int k:o){ if(n+ch[k].n>cap&&r+1<R){r++;n=0;} home[k]=r; n+=ch[k].n; }
  if(R==2)for(int k=0;k<M;k++)in[k]=1<<home[k];
  else { // a state is the set of regions a chain stands in. Cost: all arcs, six times those a region's lists cannot reach, and what a region holds over its room. The first two are to fill up
   for(int k=0;k<M;k++)in[k]=1<<home[k]; vector<array<int,3>> par(M); for(auto&p:par)p={0,0,0}; for(int k=0;k<M;k++)for(int x:kid[k])par[x][home[k]]++; long siz[3]={0,0,0}; for(int k=0;k<M;k++)siz[home[k]]+=ch[k].n;
   auto lost=[&](int x,int s){ int z=0; for(int r=0;r<3;r++)z+=par[x][r]&&!(s>>r&1)&&!(s>>(r+1)%3&1); return z; }; const long lim=64480; mt19937_64 g(1); long steps=80000000; double T=0;
   for(long i=0;i<steps;i++){ if(!(i&65535))T=6*pow(0.02,(double)i/steps); int k=g()%M,a=in[k],y=1+g()%7; if(y==a||y==7||k==of[root])continue; long z=ch[k].n; double d=(__builtin_popcount(y)-__builtin_popcount(a))*z+6*(lost(k,y)-lost(k,a))*z; for(int r=0;r<3;r++){ int e=(y>>r&1)-(a>>r&1); if(e){ d+=8*(max(0L,siz[r]+e*z-lim)-max(0L,siz[r]-lim)); if(r==2)d+=0.3*e*z; } }
     if(d>T*25)continue; for(int x:kid[k]){ int w=lost(x,in[x]); for(int r=0;r<3;r++)par[x][r]+=(y>>r&1)-(a>>r&1); d+=6*(lost(x,in[x])-w)*(long)ch[x].n; }
     if(d<=0||exp(-d/T)>(g()>>11)*0x1p-53){in[k]=y;for(int r=0;r<3;r++)siz[r]+=((y>>r&1)-(a>>r&1))*z;} else for(int x:kid[k])for(int r=0;r<3;r++)par[x][r]-=(y>>r&1)-(a>>r&1); }
   long bad=0; for(int k=0;k<M;k++)bad+=lost(k,in[k])>0; fprintf(stderr,"annealed: regions %ld %ld %ld, %ld chains out of reach\n",siz[0],siz[1],siz[2],bad);
   vector<pair<int,int>> todo; auto out=[&](int x,int r){return !(in[x]>>r&1)&&!(in[x]>>(r+1)%3&1);}; for(int k=0;k<M;k++)for(int r=0;r<3;r++)if(in[k]>>r&1)for(int x:kid[k])if(out(x,r))todo.push_back({x,r});
   while(!todo.empty()){ auto [x,r]=todo.back(); todo.pop_back(); if(!out(x,r))continue; long w[2]={0,0}; for(int e=0;e<2;e++)for(int y:kid[x])if(out(y,(r+e)%3))w[e]+=ch[y].n; int q=w[1]<w[0]?(r+1)%3:r; in[x]|=1<<q; siz[q]+=ch[x].n; for(int y:kid[x])if(out(y,q))todo.push_back({y,q}); } }
 }
 // the root in region 0; then the fullest regions first, so that only the last has a gap after it
 int perm[3]={0,1,2}; { int r0=__builtin_ctz(in[of[root]]); for(int r=0;r<R;r++)perm[r]=(r-r0+R)%R; } vector<unsigned char> I2(M,0); for(int k=0;k<M;k++)for(int r=0;r<R;r++)if(in[k]>>r&1)I2[k]|=1<<perm[r]; in=I2;
 vector<vector<int>> where(R,vector<int>(M,-1)); vector<size_t> fill_(R,0); size_t cop=0; for(int r=0;r<R;r++){ size_t p=1; auto put=[&](int k){if((p&255)+ch[k].n>256)p=(p|255)+1;where[r][k]=p;p+=ch[k].n;}; if(in[of[root]]>>r&1)put(of[root]); p=256; /* no list but the root's in the first page: a child's high byte is 0 only when there is none */ for(int k=0;k<M;k++)if(k!=of[root]&&in[k]>>r&1)put(k); fill_[r]=p; if(p>65536){printf("region %d too full: %zu\n",r,p);return 1;} } for(int k=0;k<M;k++)cop+=(__builtin_popcount(in[k])-1)*ch[k].n;
 if(where[0][of[root]]!=1||at[root]){puts("root");return 1;}
 // the last region's length counts; the others are padded to 65536
 size_t n=(R-1)*65536+fill_[R-1]; vector<unsigned char> l(n,0x40); vector<uint16_t> p(n,0); long hop=0;
 for(int r=0;r<R;r++)for(int k=0;k<M;k++)if(in[k]>>r&1)for(size_t m=0;m<ch[k].m.size();m++){ vector<u32> own=L[ch[k].m[m]]; if(m+1<ch[k].m.size()){ vector<u32> d; set_difference(own.begin(),own.end(),L[ch[k].m[m+1]].begin(),L[ch[k].m[m+1]].end(),back_inserter(d)); own=d; } size_t w=(size_t)r<<16|(where[r][k]+at[ch[k].m[m]]);
    for(size_t j=0;j<own.size();j++,w++){ u32 a=own[j]; int t=(int)(a>>6)-1; unsigned char o=(a&31)|(a>>5&1)<<5; if(m+1==ch[k].m.size()&&j+1==own.size())o|=0x40; if(t>=0){ int q=r; if(where[r][of[t]]<0){q=(r+1)%R;o|=0x80;hop++;} if(where[q][of[t]]<0){puts("lost");return 1;} p[w]=where[q][of[t]]+at[t]; } l[w]=o; } }
 f=fopen(v[2],"wb"); fputc(0,f);fputc(n>>16,f);fputc(n>>8&255,f);fputc(n&255,f); fwrite(l.data(),1,n,f); if(n&1)fputc(0,f); for(auto x:p){fputc(x>>8,f);fputc(x&255,f);} long bytes=ftell(f); fclose(f);
 vector<string> S; struct Rec{ static void go(vector<unsigned char>&l,vector<uint16_t>&p,int R,size_t i,string s,vector<string>&S){ for(;;i++){ int o=l[i]; string t=s+char(64+(o&31)); if(o&32)S.push_back(t); if(p[i])go(l,p,R,((i>>16)+(o>>7))%R<<16|p[i],t,S); if(o&64)return; } } }; Rec::go(l,p,R,1,"",S); sort(S.begin(),S.end());
 printf("%s: %zu words, %d lists, %zu arcs, %zu with overlaps, %zu copied, %d regions of",v[2],W.size(),N,raw,tot,cop,R); for(auto x:fill_)printf(" %zu",x); printf(", %ld arcs to the next region: %ld bytes. %s\n",hop,bytes,S==W?"All words check":"WRONG"); return S!=W; }
