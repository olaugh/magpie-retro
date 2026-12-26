// How small is a KWG as 16-bit words? node: E A F letter(5) | low byte. F=0: low byte = forward offset in words to the child list (0 none);
// F=1: a second word follows; 24-bit word index of the child list.
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
using namespace std; typedef uint32_t u32;
vector<u32> K; 
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); u32 x; while(fread(&x,4,1,f)==1)K.push_back(x); u32 N=K.size();
 auto arc=[&](u32 i){return K[i]&0x3fffff;}; auto end=[&](u32 i){return K[i]>>22&1;};
 // maximal lists: a list starts at i if i==2 or previous is end
 vector<u32> start(N); u32 s=2; for(u32 i=2;i<N;i++){start[i]=s; if(end(i))s=i+1;}
 vector<char> reach(N); { vector<u32> st={arc(0),arc(1)}; while(!st.empty()){u32 i=st.back();st.pop_back(); i=start[i]; if(!i||reach[i])continue; for(u32 j=i;;j++){reach[j]=1; if(arc(j))st.push_back(arc(j)); if(end(j))break;}} }
 u32 R=0,Z=0; for(u32 i=2;i<N;i++)if(reach[i]){R++;Z+=!arc(i);} printf("%s: nodes %u, without children %u\n",v[1],R,Z);
 for(int mode=0;mode<3;mode++){ vector<u32> order; vector<char> done(N); order.reserve(N/2);
  auto emit=[&](u32 l){done[l]=1;order.push_back(l);};
  vector<u32> st; for(int r=1;r>=0;r--){ st.push_back(start[arc(r)]);
   while(!st.empty()){ u32 l=st.back();st.pop_back(); if(mode==0){ if(done[l])continue; emit(l); vector<u32> ch; for(u32 j=l;;j++){if(arc(j))ch.push_back(start[arc(j)]); if(end(j))break;} for(int k=ch.size()-1;k>=0;k--)if(!done[ch[k]])st.push_back(ch[k]);}
    else { // cluster: breadth first from l until the cluster is full, then its open lists are new roots
     if(done[l])continue; vector<u32> q={l}; emit(l); size_t h=0; u32 w=0,cap=mode==1?160:400; while(h<q.size()&&w<cap){u32 a=q[h++]; for(u32 j=a;;j++){w++; if(arc(j)){u32 t=start[arc(j)]; if(!done[t]){emit(t);q.push_back(t);}} if(end(j))break;}}
     for(size_t k=q.size();k-->h;) for(u32 j=q[k];;j++){ if(arc(j)&&!done[start[arc(j)]])st.push_back(start[arc(j)]); if(end(j))break;} } } }
  vector<char> far(N); vector<u32> pos(N); u32 total=0; for(int it=0;it<60;it++){ u32 p=2; for(u32 l:order)for(u32 j=l;;j++){pos[j]=p;p+=1+far[j]; if(end(j))break;} total=p; u32 ch=0; for(u32 l:order)for(u32 j=l;;j++){ if(arc(j)&&!far[j]){long d=(long)pos[arc(j)]-pos[j]; if(d<1||d>255){far[j]=1;ch++;}} if(end(j))break;} if(!ch)break; }
  u32 F=0; for(u32 i=0;i<N;i++)F+=far[i]; printf(" layout %d: far %u, bytes %u (%.2f MB)\n",mode,F,total*2,total*2/1048576.0); } }
