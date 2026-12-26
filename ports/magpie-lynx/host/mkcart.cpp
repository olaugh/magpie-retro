// mkcart WORDS.txt OUT.lyw [P]: the words for a Lynx cartridge, to be read forwards only. Every list stands before the lists it leads to, and none crosses a block of 2048 bytes.
//  An arc is a code byte, and 0, 1 or 2 more. The code byte is looked up in tables: LET letter 1-26, KIND: 0x80 last of its list, 0x40 a word ends here, low bits:
//   0 no child; 1 the child follows this list at once (only in the last arc); 2 one byte c: c < P the popular child c, else it starts c-P+1 bytes after this arc's end;
//   3 two bytes: a block, and the number of a chunk in it. Before them 255 may stand: a word ends here.
//  A block: the number of its chunks, the size of each in a byte, then the chunks one after another. A list that stands in a chunk after the one that leads to it is reached by 1 and 2.
//  File: u8 P, u8 blocks, LET[256], KIND[256], popular block[256], popular number[256]; from byte 2048 on the blocks. The root is block 0, chunk 0.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
using namespace std; typedef unsigned u32; typedef unsigned char u8;
static vector<string> W; static map<vector<u32>,int> ids; static vector<vector<u32>> L;
static int build(size_t a,size_t b,size_t k){ vector<u32> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; u32 acc=W[a].size()==k+1; v.push_back((u32)(build(a,e,k+1)+1)<<6|acc<<5|(ch-64)); a=e; } if(v.empty())return -1; auto p=ids.insert({v,(int)L.size()}); if(p.second)L.push_back(v); return p.first->second; }
static int P=150; static vector<int> pop, in; static vector<char> anchor;   // anchor: a list that starts a chunk
struct Chunk{ int root; vector<int> lists; vector<int> at; int size; set<int> to; };
static int code_of[12][27]; static u8 LET[256],KIND[256]; static long esc=0;
// kinds of an arc in the byte's meaning: 0 none, 1 next, 2 one byte, 3 two bytes; times end, acc
static int kidx(int kind,bool end,bool acc){ return kind*4+end*2+acc; }
static int CODE[16][27];
static int arcsize(int kind,bool end,bool acc,int l){ int n=kind==2?2:kind==3?3:1; if(CODE[kidx(kind,end,acc)][l]<0)n++; return n; }
int main(int c,char**v){ FILE*f=fopen(v[1],"r"); char b[64]; while(fscanf(f,"%63s",b)==1)W.push_back(b); fclose(f); if(c>3)P=atoi(v[3]); int root=build(0,W.size(),0), N=L.size(); in.assign(N,0); for(auto&l:L)for(u32 a:l)if(a>>6)in[(a>>6)-1]++;
 vector<int> o(N); for(int i=0;i<N;i++)o[i]=i; stable_sort(o.begin(),o.end(),[&](int a,int b){return in[a]>in[b];}); pop.assign(N,-1); for(int i=0;i<P;i++)pop[o[i]]=i; anchor.assign(N,0); for(int i=0;i<N;i++)anchor[i]=in[i]!=1; anchor[root]=1; int G=255-P;   // gaps 1..G, c up to 254; 255 escapes
 // codes: which kinds have a byte of their own
 memset(CODE,-1,sizeof CODE); { int n=0; auto give=[&](int k,bool e,bool a,int l){ if(n<256){ CODE[kidx(k,e,a)][l]=n; LET[n]=l; KIND[n]=(e?0x80:0)|(a?0x40:0)|k; n++; } };
  int need[][3]={{0,1,1},{1,1,0},{1,1,1},{2,0,0},{2,0,1},{2,1,0},{2,1,1},{3,0,0},{3,1,0}}; for(auto&k:need)for(int l=1;l<27;l++)give(k[0],k[1],k[2],l); const char*com="SEDRYTANLIOHKMCPGBFUWXZVJQ"; for(int i=0;n<256;i++)give(3,1,1,com[i]-64); }
 // a list's arcs in the order they are written: the last is the one whose child follows at once
 vector<vector<u32>> ord=L; vector<int> sub(N,0); // bytes of a list with the lists it holds inside its chunk
 vector<char> done(N,0); vector<vector<int>> kids(N); struct R{ };
 vector<int> post; { vector<char> s(N,0); vector<pair<int,size_t>> st; st.push_back({root,0}); s[root]=1; while(!st.empty()){ auto&t=st.back(); if(t.second<L[t.first].size()){ int k=(int)(L[t.first][t.second++]>>6)-1; if(k>=0&&!s[k]){s[k]=1; st.push_back({k,0});} } else { post.push_back(t.first); st.pop_back(); } } }
 auto kindof=[&](int i,size_t j,bool&end,bool&acc){ u32 a=ord[i][j]; int k=(int)(a>>6)-1; end=j+1==ord[i].size(); acc=a>>5&1; if(k<0)return 0; if(anchor[k])return pop[k]>=0?2:3; if(end&&!kids[i].empty()&&kids[i][0]==k)return 1; return 2; };
 auto own=[&](int i){ int n=0; bool e,a; for(size_t j=0;j<ord[i].size();j++){ int k=kindof(i,j,e,a); n+=arcsize(k,e,a,ord[i][j]&31); } return n; };   // a last arc without a child has a code; elsewhere c=254 says none
 for(int i:post){ vector<pair<int,int>> k; for(u32 a:L[i]){ int t=(int)(a>>6)-1; if(t>=0&&!anchor[t])k.push_back({sub[t],t}); } sort(k.begin(),k.end()); kids[i].clear(); for(auto&x:k)kids[i].push_back(x.second);
  if(!k.empty()){ int t=k[0].second; stable_partition(ord[i].begin(),ord[i].end(),[&](u32 a){return (int)(a>>6)-1!=t;}); }
  else stable_partition(ord[i].begin(),ord[i].end(),[&](u32 a){return a>>6;});      // one without a child last: it needs no more bytes
  // gaps: from the arc's end to the child. Those too far away get a chunk of their own
  for(;;){ int n=own(i), p=0; vector<int> arcend(ord[i].size()); bool e,a; for(size_t j=0;j<ord[i].size();j++){ int q=kindof(i,j,e,a); p+=arcsize(q,e,a,ord[i][j]&31); arcend[j]=p; } int at=n; bool ok=true; for(size_t x=0;x<kids[i].size()&&ok;x++){ int t=kids[i][x]; if(x){ for(size_t j=0;j<ord[i].size();j++)if((int)(ord[i][j]>>6)-1==t&&at-arcend[j]>G-2){ ok=false; } } if(ok&&at+sub[t]>255)ok=false; if(!ok){ anchor[t]=1; kids[i].erase(kids[i].begin()+x); if(!x&&!kids[i].empty()){ int t2=kids[i][0]; stable_partition(ord[i].begin(),ord[i].end(),[&](u32 a){return (int)(a>>6)-1!=t2;}); } break; } at+=sub[t]; } if(ok){ sub[i]=at; break; } } }
 // chunks, and which lead to which
 vector<int> chunk, rel; vector<Chunk> C; int M,B,p; vector<int> blk,off,num; long pad; { chunk.assign(N,-1); rel.assign(N,0); C.clear(); for(int i=0;i<N;i++)if(anchor[i]){ Chunk q; q.root=i; q.size=0; int id=C.size(); vector<int> st; auto put=[&](auto&&self,int x)->void{ chunk[x]=id; rel[x]=q.size; q.lists.push_back(x); q.size+=own(x); for(int k:kids[x])self(self,k); }; put(put,i); C.push_back(q); }
 M=C.size(); vector<int> wait(M,0); for(int i=0;i<M;i++){ for(int x:C[i].lists)for(u32 a:L[x])if(a>>6){ int t=chunk[(a>>6)-1]; if(t!=i)C[i].to.insert(t); } for(int t:C[i].to)wait[t]++; }
 // blocks: among the chunks whose parents all stand, the largest that fits or the smallest, so that each block has its share of small ones. num: a chunk's number in its block; chunks stand in the order of their numbers
 blk.assign(M,0); off.assign(M,0); num.assign(M,0); set<pair<int,int>> ready; auto add=[&](int i){ready.insert({-C[i].size,i});}; add(chunk[root]); B=0; p=1; pad=0; vector<int> now; int placed=0; long left=0; for(auto&q:C)left+=q.size+1; auto shut=[&](){ int q=1+now.size(); for(int i:now){off[i]=q;q+=C[i].size;} pad+=2048-q; now.clear(); B++; p=1; };
 while(placed<M){ auto it=ready.lower_bound({-(2047-p),-1}); if(it==ready.end()||now.size()==254){ shut(); continue; } if((long)(p-1)*(M-placed)>(long)now.size()*left&&2047-p>300)it=prev(ready.end()); int i=it->second; ready.erase(it); left-=C[i].size+1; blk[i]=B; num[i]=now.size(); now.push_back(i); p+=C[i].size+1; placed++; for(int t:C[i].to)if(!--wait[t])add(t); } shut(); }
 vector<u8> out(2048+B*2048,0); out[0]=P; out[1]=B; memcpy(&out[2],LET,256); memcpy(&out[258],KIND,256); for(int i=0;i<N;i++)if(pop[i]>=0){ out[514+pop[i]]=blk[chunk[i]]; out[770+pop[i]]=num[chunk[i]]; }
 { vector<int> cnt(B,0); for(int i=0;i<M;i++){ out[2048+blk[i]*2048+1+num[i]]=C[i].size; cnt[blk[i]]++; } for(int i=0;i<B;i++)out[2048+i*2048]=cnt[i]; int m=*max_element(cnt.begin(),cnt.end()); printf("at most %d chunks a block, ",m); } long nk[4]={0},bytes=0; for(int i=0;i<N;i++){ int ci=chunk[i], at=2048+blk[ci]*2048+off[ci]+rel[i]; bool e,a; for(size_t j=0;j<ord[i].size();j++){ u32 x=ord[i][j]; int t=(int)(x>>6)-1,l=x&31,k=kindof(i,j,e,a); nk[k]++; int n0=at; if(!k&&!e){ out[at++]=CODE[kidx(2,0,1)][l]; out[at++]=254; } else { int z=CODE[kidx(k,e,a)][l]; if(z<0){ esc++; out[at++]=CODE[kidx(k,e,0)][l]; if(out[at-1]==255&&CODE[kidx(k,e,0)][l]<0)abort(); out[at++]=255; } else out[at++]=z; if(k==2){ if(pop[t]>=0&&anchor[t])out[at++]=pop[t]; else { int g=2048+blk[ci]*2048+off[ci]+rel[t]-(at+1); if(g<0||g>=G-1){printf("gap %d\n",g);return 1;} out[at++]=P+g; } } if(k==3){ out[at++]=blk[chunk[t]]; out[at++]=num[chunk[t]]; } if(k==1&&2048+blk[ci]*2048+off[ci]+rel[t]!=at){puts("next");return 1;} } bytes+=at-n0; } }
 f=fopen(v[2],"wb"); fwrite(out.data(),1,out.size(),f); fclose(f);
 // read every word back out of the file, and check that nothing leads backwards or over the end of a block
 long nw=0; bool good=true; set<string>*seen=0; vector<string> S; auto place=[&](int b,int n){ int o=2048+b*2048, z=b*2048+1+out[o]; for(int i=0;i<n;i++)z+=out[o+1+i]; return z; }; auto go=[&](auto&&self,int at,string s)->void{ for(;;){ int o0=at; u8 x=out[2048+at++]; int k=KIND[x]&7; bool acc=KIND[x]>>6&1; int ch=-1; if(k==1)ch=at; else if(k==2){ u8 g=out[2048+at++]; if(g==254)ch=-1; else if(g<P)ch=place(out[514+g],out[770+g]); else ch=at+g-P; } else if(k==3){ int q=out[2048+at++]; if(q==255){acc=1;q=out[2048+at++];} ch=place(q,out[2048+at++]); } if((o0>>11)!=((at-1)>>11)||(ch>=0&&ch<at))good=false; string t=s+char(64+LET[x]); if(acc){S.push_back(t);nw++;} if(ch>=0)self(self,ch,t); if(KIND[x]&0x80)break; } }; go(go,place(0,0),""); sort(S.begin(),S.end()); sort(W.begin(),W.end());
 printf("%s: %zu words, %d lists, %d chunks, %d blocks = %d bytes, padding %ld; arcs: none %ld, next %ld, a byte %ld, two %ld (%ld escaped); %s\n",v[2],W.size(),N,M,B,B*2048,pad,nk[0],nk[1],nk[2],nk[3],esc,S==W&&good?"every word read back, all forwards":"WRONG"); return 0; }
