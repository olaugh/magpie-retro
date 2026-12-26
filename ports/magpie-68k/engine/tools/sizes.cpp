// sizes IN.d68 [OUT.p4]: what the same graph takes in other shapes; OUT.p4: 4 byte arcs, each its byte and its child's address (from the file's start; the bench adds where it stands)
#include <cstdio>
#include <cstdint>
#include <vector>
using namespace std; typedef uint32_t u32;
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); vector<unsigned char> d; int x; while((x=getc(f))!=EOF)d.push_back(x); fclose(f); u32 n=d[1]<<16|d[2]<<8|d[3]; const unsigned char*l=&d[4],*p=l+n+(n&1); u32 R=(n+65535)>>16;
 auto kid=[&](u32 a)->u32{ u32 w=p[2*a]<<8|p[2*a+1]; return w?(((a>>16)+(l[a]>>7))%R)<<16|w:0; }; vector<u32> run(n),order; { u32 s=1; for(u32 i=1;i<n;i++){run[i]=s; if(l[i]&64)s=i+1;} } vector<char> done(n); vector<u32> st={1}; while(!st.empty()){ u32 r=run[st.back()]; st.pop_back(); if(done[r])continue; done[r]=1; order.push_back(r); vector<u32> k; for(u32 j=r;;j++){ if(kid(j))k.push_back(kid(j)); if(l[j]&64)break; } for(size_t i=k.size();i-->0;)st.push_back(k[i]); }
 size_t arcs=0; for(u32 r:order)for(u32 j=r;;j++){arcs++; if(l[j]&64)break;}
 // 2 bytes when the child is within 255 words ahead, else 4 (a 68000 pointer): the consoles' format
 vector<char> far(n); vector<u32> pos(n); u32 tot; for(;;){ u32 q=0,ch=0; for(u32 r:order)for(u32 j=r;;j++){pos[j]=q;q+=1+far[j]; if(l[j]&64)break;} tot=q; for(u32 r:order)for(u32 j=r;;j++){ u32 k=kid(j); if(k&&!far[j]){ long g=(long)pos[k]-pos[j]; if(g<1||g>255){far[j]=1;ch++;} } if(l[j]&64)break; } if(!ch)break; }
 // the same with the 2 byte arcs also reaching a table of 128 popular lists: count the children
 vector<u32> cnt(n); for(u32 r:order)for(u32 j=r;;j++){ if(kid(j))cnt[kid(j)]++; if(l[j]&64)break; } vector<char> pop(n); for(int i=0;i<128;i++){u32 b=1; for(u32 a=1;a<n;a++)if(cnt[a]>cnt[b])b=a; pop[b]=1;cnt[b]=0;} vector<char> f2(n); u32 t2; for(;;){ u32 q=0,ch=0; for(u32 r:order)for(u32 j=r;;j++){pos[j]=q;q+=1+f2[j]; if(l[j]&64)break;} t2=q; for(u32 r:order)for(u32 j=r;;j++){ u32 k=kid(j); if(k&&!f2[j]&&!pop[k]){ long g=(long)pos[k]-pos[j]; if(g<1||g>127){f2[j]=1;ch++;} } if(l[j]&64)break; } if(!ch)break; }
 printf("%s: %zu arcs. 3 bytes %zu; 4 bytes %zu; 2 or 4 bytes %u; the same with 128 popular lists %u\n",v[1],arcs,arcs*3,arcs*4,tot*2,t2*2+512);
 if(c>2){ f=fopen(v[2],"wb"); vector<u32> at(n); u32 q=1; for(u32 r:order)for(u32 j=r;;j++){at[j]=q++; if(l[j]&64)break;} auto w=[&](u32 z){fputc(z>>24,f);fputc(z>>16&255,f);fputc(z>>8&255,f);fputc(z&255,f);}; w(q); for(u32 r:order)for(u32 j=r;;j++){ w((u32)(l[j]&127)<<24|(kid(j)?at[kid(j)]*4:0)); if(l[j]&64)break; } fclose(f); } }
