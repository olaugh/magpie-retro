// mklex IN.kwg IN.klv16 OUT.lex OUT.lvs FORMAT : the word graph and leave values, as the consoles read them
//
// Word graph (GADDAG only): lists of nodes, letters ascending, the separator (0) first. A node is one or two 16-bit words:
//   F E A lllll oooooooo           F far, E last of its list, A a word ends here, letter 1-26 or 0
//   F=0: the child list is o words further on (0: none)      F=1: o is the high byte, and the next word the low 16 bits, of its address
// FORMAT  gen BASE  : addresses are absolute, big endian (a far node read as a long is a 68000 pointer)
//         snes BASE : absolute 24 bit, little endian words, no list or near arc crosses 64 KB
//         snesx BASE: the same for a 6 MB cartridge: banks $FC up are used, so what would be there is at $41 up
//         gb BANK   : o = ROM bank, address $4000-$7FFF little endian; byte order flags, o, low, high; no list or near arc crosses 16 KB
// The first node of the file is a far one: the root. Leave values: 16-bit eighths of a point for every multiset of 1 to 5 tiles,
// multisets of n in order of sum C(t_i+i, i+1), i = 0..n-1, tiles ascending
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
using namespace std; typedef uint32_t u32; typedef uint8_t u8;
static vector<u8> file(const char*n){FILE*f=fopen(n,"rb"); if(!f){perror(n);exit(1);} vector<u8> d; int c; while((c=getc(f))!=EOF)d.push_back(c); fclose(f); return d;}
static long C(int n,int k){ if(k<0||n<k)return 0; long r=1; for(int i=0;i<k;i++)r=r*(n-i)/(i+1); return r; }
int main(int c,char**v){ if(c<7){puts("mklex IN.kwg IN.klv16 OUT.lex OUT.lvs gen|snes|snesx|gb BASE");return 1;}
 string fmt=v[5]; u32 base=strtoul(v[6],0,0),bw= fmt=="gen"?0:fmt.substr(0,4)=="snes"?32768:8192; bool big=fmt=="gen", ex=fmt=="snesx"; if(ex)fmt="snes";
 vector<u8> d=file(v[1]); vector<u32> K(d.size()/4); memcpy(K.data(),d.data(),K.size()*4); u32 N=K.size();
 auto arc=[&](u32 i){return K[i]&0x3fffff;}; auto end=[&](u32 i){return K[i]>>22&1;};
 vector<u32> start(N); u32 s=2; for(u32 i=2;i<N;i++){start[i]=s; if(end(i))s=i+1;}
 vector<u32> order; vector<char> done(N); { vector<u32> st={arc(1)}; while(!st.empty()){ u32 l=start[st.back()]; st.pop_back(); if(done[l])continue; done[l]=1; order.push_back(l); vector<u32> ch;
   for(u32 j=l;;j++){ if(j>l)if((K[j]>>24)<=(K[j-1]>>24)){puts("letters not ascending");return 1;} if(arc(j))ch.push_back(arc(j)); if(end(j))break; } for(size_t k=ch.size();k-->0;)if(!done[start[ch[k]]])st.push_back(ch[k]); } }
 // places: words from the start of the file. Nodes turn far until nothing changes; a list that would cross a bank moves to the next
 vector<char> far(N); vector<u32> pos(N); u32 total=0; for(;;){ u32 p=2,b0=fmt=="gb"?0:(base>>1)%(bw?bw:1); for(u32 l:order){ if(bw){ u32 n=0; for(u32 j=l;;j++){n+=1+far[j]; if(end(j))break;} if((p+b0)/bw!=(p+b0+n-1)/bw)p=(p+b0+n-1)/bw*bw-b0; } for(u32 j=l;;j++){pos[j]=p;p+=1+far[j]; if(end(j))break;} } total=p;
   u32 ch=0; for(u32 l:order)for(u32 j=l;;j++){ if(arc(j)&&!far[j]){ long a=pos[j],b=pos[arc(j)]; if(b-a<1||b-a>255||(bw&&(a+b0)/bw!=(b+b0)/bw)){far[j]=1;ch++;} } if(end(j))break; } if(!ch)break; }
 vector<u8> out(total*2); auto addr=[&](u32 w)->u32{ if(fmt=="gb")return (base+w/8192)<<16|(0x4000+w%8192*2); u32 a=base+w*2; if(ex&&a>=0xFC0000)a-=0xBB0000; return a; };
 auto put=[&](u32 w,u8 flags,u8 o){ if(fmt=="snes"){out[w*2]=o;out[w*2+1]=flags;} else {out[w*2]=flags;out[w*2+1]=o;} }; auto putw=[&](u32 w,u32 x){ out[w*2+big]=x; out[w*2+!big]=x>>8; };
 { u32 r=addr(pos[arc(1)]); put(0,0xC0,r>>16); putw(1,r); }
 for(u32 l:order)for(u32 j=l;;j++){ u8 f=(K[j]>>24)|(K[j]>>23&1)<<5|(K[j]>>22&1)<<6; if(far[j]){u32 a=addr(pos[arc(j)]); put(pos[j],f|0x80,a>>16); putw(pos[j]+1,a);} else put(pos[j],f,arc(j)?pos[arc(j)]-pos[j]:0); if(end(j))break; }
 FILE*o=fopen(v[3],"wb"); fwrite(out.data(),1,out.size(),o); fclose(o);
 // leaves
 d=file(v[2]); u32 n,m; memcpy(&n,&d[0],4); vector<u32> W(n); memcpy(W.data(),&d[4],n*4); memcpy(&m,&d[4+n*4],4); const u8*V=&d[8+n*4]; u32 off[7]={0},k=0; for(int i=1;i<=6;i++)off[i]=off[i-1]+(i>1?C(27+i-2,i-1):0);
 vector<int16_t> T(off[6]); function<void(u32,vector<int>)> walk=[&](u32 i,vector<int> p){ for(;;i++){ u32 x=W[i]; vector<int> q=p; q.push_back(x>>24); if(x>>23&1){ int16_t val; memcpy(&val,V+2*k++,2); if(q.size()<6){ u32 ix=off[q.size()]; for(size_t t=0;t<q.size();t++)ix+=C(q[t]+t,t+1); T[ix]=val; } } if(x&0x3fffff)walk(x&0x3fffff,q); if(x>>22&1)return; } }; walk(W[0]&0x3fffff,{}); if(k!=m){puts("leave count");return 1;}
 vector<u8> lo(T.size()*2); for(size_t i=0;i<T.size();i++){lo[2*i+big]=T[i]; lo[2*i+!big]=(uint16_t)T[i]>>8;} o=fopen(v[4],"wb"); fwrite(lo.data(),1,lo.size(),o); fclose(o);
 u32 F=0; for(char x:far)F+=x; printf("%s %s: graph %zu bytes (%u far nodes), leaves %zu bytes\n",v[1],v[5],out.size(),F,lo.size()); }
