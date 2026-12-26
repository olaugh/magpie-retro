// mkpack WORDS.txt OUT.pdw [MAXLEN [COUNTS SHARE]]: the word graph with its children packed for bytes, not bits
//   Every arc has a letter byte, lllll end acc far, and a code byte. far 0: code 0 no child; 1..P the P commonest children; then gaps 1..F forward from the arc
//   itself. far 1: the child's place is 18 bits: low 8 in the code byte, the next 8 and the top 2 in two arrays read at the arc's rank among far arcs, which is a count
//   kept for every 32 arcs and a look at the letter bytes from there. A place is region << 15 | number: the arcs are in up to 6 regions of D, D a multiple of 32, and no
//   list or gap crosses from one to the next.
//   COUNTS: how often the search followed each arc, u32 by arc, from host/check.sh's count_ program run on what mkpack makes without them. Then children are put within reach, and among
//   the commonest, so that the arcs much followed are not far ones, SHARE (100) saying how much that counts against size
//   file: u32 arcs, u32 fars, u16 P, F, D, 1 (the root); P x u32 places; for each region its letters, then its codes; counts (u16 for every 32 arcs); far middles; far tops, 4 to a byte
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <functional>
using namespace std; typedef uint32_t u32; typedef uint8_t u8;
static map<vector<u32>,int> ids; static vector<vector<u32>> L; static vector<string> W;
static int build(size_t a,size_t b,size_t k){ vector<u32> v; while(a<b){ if(W[a].size()==k){a++;continue;} char ch=W[a][k]; size_t e=a; while(e<b&&W[e][k]==ch)e++; u32 acc=W[a].size()==k+1; v.push_back((u32)(build(a,e,k+1)+1)<<6|acc<<5|(ch-64)); a=e; } if(v.empty())return -1; sort(v.begin(),v.end()); auto it=ids.find(v); if(it!=ids.end())return it->second; int id=L.size(); ids[v]=id; L.push_back(v); return id; }
int main(int c,char**v){ size_t mx=c>3?atoi(v[3]):15; FILE*f=fopen(v[1],"r"); char b[64]; while(fscanf(f,"%63s",b)==1){string s=b; if(s.size()<=mx)W.push_back(s);} fclose(f); int root=build(0,W.size(),0),N=L.size();
 map<u32,vector<int>> with; for(int i=0;i<N;i++)for(u32 a:L[i])with[a].push_back(i); vector<int> ord(N),guest(N,-1),host(N,-1); for(int i=0;i<N;i++)ord[i]=i; stable_sort(ord.begin(),ord.end(),[&](int a,int b){return L[a].size()>L[b].size();});
 for(auto&p:with)stable_sort(p.second.begin(),p.second.end(),[&](int a,int b){return L[a].size()<L[b].size();});
 for(int i:ord){ if(i==root)continue; const vector<int>*r=0; for(u32 a:L[i]){auto&x=with[a]; if(!r||x.size()<r->size())r=&x;} for(int h:*r)if(guest[h]<0&&L[h].size()>L[i].size()&&includes(L[h].begin(),L[h].end(),L[i].begin(),L[i].end())){guest[h]=i;host[i]=h;break;} }
 vector<vector<int>> ch; vector<int> of(N),at(N); for(int i=0;i<N;i++)if(host[i]<0){ vector<int> m; for(int j=i;j>=0;j=guest[j]){of[j]=ch.size(); at[j]=L[i].size()-L[j].size(); m.push_back(j);} ch.push_back(m); }
 // the arcs of each chain in order: what each list has beyond its guest, then the guest's. Within that, arcs of the commonest children first
 vector<u32> ref(N); for(auto&l:L)for(u32 a:l)if(a>>6)ref[(a>>6)-1]++;
 vector<vector<u32>> arcs(ch.size()); for(size_t k=0;k<ch.size();k++)for(size_t m=0;m<ch[k].size();m++){ vector<u32> own=L[ch[k][m]]; if(m+1<ch[k].size()){vector<u32> d; auto&g=L[ch[k][m+1]]; set_difference(own.begin(),own.end(),g.begin(),g.end(),back_inserter(d)); own=d;} auto r=[&](u32 a){return a>>6?ref[(a>>6)-1]:1u<<30;}; stable_sort(own.begin(),own.end(),[&](u32 x,u32 y){return r(x)>r(y);}); arcs[k].insert(arcs[k].end(),own.begin(),own.end()); }
 // order: depth first, a chain's children after it, the least wanted last arc's first
 vector<int> pos(ch.size(),-1),seq; u32 p=0; vector<int> st={of[root]}; vector<char> seen(ch.size()); while(!st.empty()){ int k=st.back(); st.pop_back(); if(seen[k])continue; seen[k]=1; seq.push_back(k); for(size_t j=0;j<arcs[k].size();j++){u32 a=arcs[k][j]; if(a>>6&&!seen[of[(a>>6)-1]])st.push_back(of[(a>>6)-1]);} }
 size_t total=0; for(auto&a:arcs)total+=a.size(); u32 nr=(total+total/2000)/32768+1, D=(total/nr+31)&~31u, M=nr<<15; auto fit=[&](size_t n){if((p&32767)+n>D)p=((p>>15)+1)<<15;};
 for(;;D+=32){ if(D>32768){puts("regions");return 1;} p=1; for(int k:seq){ fit(arcs[k].size()); pos[k]=p; p+=arcs[k].size(); } if((p-1)>>15<nr)break; } auto place=[&](int l){return pos[of[l]]+at[l];};
 // with counts: the same again, chain after chain, each time the one that the arcs just written want most for its length
 vector<double> dyn(M,1.); if(c>5){ FILE*g=fopen(v[4],"rb"); vector<u32> n(M); if(!g||fread(n.data(),4,M,g)!=M){puts("counts");return 1;} fclose(g); double tot=0; for(u32 x:n)tot+=x; double la=atof(v[5])/100*M/tot; vector<vector<double>> wt(ch.size()); for(size_t k=0;k<ch.size();k++)for(size_t j=0;j<arcs[k].size();j++)wt[k].push_back(1+la*n[pos[k]+j]);
  vector<int> old=seq; struct Rq{u32 i;int k,at;double w;}; for(;;D+=32){ if(D>32768){puts("regions");return 1;} size_t next=0; vector<char> done(ch.size()); seq.clear(); vector<Rq> win; p=1; auto put=[&](int k){ fit(arcs[k].size()); pos[k]=p; done[k]=1; seq.push_back(k); for(size_t j=0;j<arcs[k].size();j++){u32 a=arcs[k][j]; if(a>>6)win.push_back({(u32)(p+j),of[(a>>6)-1],at[(a>>6)-1],wt[k][j]});} p+=arcs[k].size(); };
  put(of[root]); for(;;){ vector<Rq> w2; map<int,double> gain; for(auto&x:win)if(p-x.i<95&&p>>15==x.i>>15&&!done[x.k]){w2.push_back(x); if(p+x.at-x.i<=95)gain[x.k]+=x.w;} win=w2; int b=-1; double bs=0; for(auto&g:gain){double s=g.second/(arcs[g.first].size()+1); if(s>bs){bs=s;b=g.first;}} if(b<0){while(next<old.size()&&done[old[next]])next++; if(next==old.size())break; b=old[next];} put(b); } if((p-1)>>15<nr)break; }
  dyn.assign(M,1.); for(size_t k=0;k<ch.size();k++)for(size_t j=0;j<arcs[k].size();j++)dyn[pos[k]+j]=wt[k][j]; }
 // codes
 map<u32,u32> cnt; map<int,u32> gap; struct A{u32 i; u32 a;}; vector<A> all; for(int k:seq)for(size_t j=0;j<arcs[k].size();j++)all.push_back({(u32)(pos[k]+j),arcs[k][j]});
 size_t best=1e9; int bP=0,bF=0,bB=0; vector<u32> pop; map<u32,double> cw; for(auto&x:all)if(x.a>>6){ u32 t=place((x.a>>6)-1); int g=(int)t-(int)x.i; if(c<=5||g<=0||g>95||t>>15!=x.i>>15)cw[t]+=dyn[x.i]; } for(auto&q:cw)cnt[q.first]=(u32)(q.second*16); vector<pair<u32,u32>> o; for(auto&q:cnt)o.push_back({q.second,q.first}); sort(o.rbegin(),o.rend());
 for(int P=c>5?160:0;P<=(c>5?160:240);P+=16)for(int B=0;B<1;B++){ int F=255-P-B; if(F<0)continue; map<u32,int> pi; for(int i=0;i<P&&i<(int)o.size();i++)pi[o[i].second]=i; size_t far=0; for(auto&x:all)if(x.a>>6){ u32 t=place((x.a>>6)-1); int g=(int)t-(int)x.i; if(t>>15!=x.i>>15)g=999; if(!(pi.count(t)||(g>0&&g<=F)||(g<0&&-g<=B)))far++; } size_t s=2*M+far+(far+3)/4+(M+31)/32*2+4*P; if(s<best){best=s;bP=P;bF=F;bB=B;} }
 map<u32,int> pi; for(int i=0;i<bP;i++)pi[o[i].second]=i; vector<u8> l(M),k(M),mid,top; vector<u32> far; for(auto&x:all){ u8 y=(x.a&31)<<3|(x.a>>5&1)<<1; u8 z=0; if(x.a>>6){ u32 t=place((x.a>>6)-1); int g=(int)t-(int)x.i; if(t>>15!=x.i>>15)g=999; if(pi.count(t))z=1+pi[t]; else if(g>0&&g<=bF)z=bP+g; else if(g<0&&-g<=bB)z=bP+bF-g; else {y|=1; z=t&255; far.push_back(t);} } l[x.i]=y; k[x.i]=z; } for(int q:seq)l[pos[q]+arcs[q].size()-1]|=4;
 vector<uint16_t> dir; u32 r=0; for(u32 i=0;i<M;i++)if((i&32767)<D){ if(!(i&31))dir.push_back(r); r+=l[i]&1; } for(size_t i=0;i<far.size();i++){ mid.push_back(far[i]>>8&255); if(!(i&3))top.push_back(0); top.back()|=(far[i]>>16)<<(i&3)*2; }
 f=fopen(v[2],"wb"); auto w=[&](u32 x,int n){while(n--){fputc(x&255,f);x>>=8;}}; w(nr*D,4); w(far.size(),4); w(bP,2); w(bF,2); w(D,2); w(place(root),2); for(int i=0;i<bP;i++)w(o[i].second,4); for(u32 g=0;g<nr;g++){fwrite(&l[g<<15],1,D,f); fwrite(&k[g<<15],1,D,f);} for(auto x:dir)w(x,2); fwrite(mid.data(),1,mid.size(),f); fwrite(top.data(),1,top.size(),f); long bytes=ftell(f); fclose(f);
 // spell the words out of it
 vector<string> S; function<u32(u32)> kid=[&](u32 i)->u32{ u8 z=k[i]; if(l[i]&1){ u32 q=dir[(i>>15)*(D/32)+((i&32767)>>5)]; for(u32 j=i&~31u;j<i;j++)q+=l[j]&1; return z|mid[q]<<8|(top[q>>2]>>(q&3)*2&3)<<16; } if(!z)return 0; if(z<=bP)return o[z-1].second; if(z<=bP+bF)return i+z-bP; return i-(z-bP-bF); };
 function<void(u32,string)> go=[&](u32 i,string s){ for(;;i++){ string t=s+char(64+(l[i]>>3)); if(l[i]&2)S.push_back(t); u32 q=kid(i); if(q)go(q,t); if(l[i]&4)return; } }; go(place(root),""); sort(S.begin(),S.end()); vector<string> T=W; sort(T.begin(),T.end());
 printf("%s: %zu words, %u arcs, %zu far (%.0f%%), %d common, gaps +%d -%d: %ld bytes, %.1f KB. %s\n",v[2],W.size(),nr*D,far.size(),100.*far.size()/M,bP,bF,bB,bytes,bytes/1024.,S==T?"All words check":"WRONG"); return S!=T; }
