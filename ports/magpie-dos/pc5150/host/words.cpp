// words IN.gen.lex OUT.txt [CHECK.txt]: the word list held in a console word graph (the reversed-from-the-start paths, words spelled backwards), sorted of at most 15 letters
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
using namespace std; typedef uint32_t u32;
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); vector<unsigned char> d; int x; while((x=getc(f))!=EOF)d.push_back(x); fclose(f);
 auto RD=[&](u32 a)->u32{return d[a]<<8|d[a+1];}; auto fix=[&](u32 a){return a-0x20000;};
 auto child=[&](u32 a,u32 w)->u32{ return w&0x8000?fix((w&255)<<16|RD(a+2)):w&255?a+(w&255)*2:0; };
 vector<string> W; function<void(u32,string)> go=[&](u32 a,string p){ for(;;){ u32 w=RD(a),l=w>>8&31; if(l){ string q=char(64+l)+p; if(w&0x2000)W.push_back(q); u32 ch=(w&0x80ff)?child(a,w):0; if(ch)go(ch,q);} if(w&0x4000)return; a+=w&0x8000?4:2; } };
 go(child(0,RD(0)),""); W.erase(remove_if(W.begin(),W.end(),[](const string&w){return w.size()>15;}),W.end()); sort(W.begin(),W.end()); W.erase(unique(W.begin(),W.end()),W.end()); f=fopen(v[2],"w"); size_t n=0; for(auto&w:W){fprintf(f,"%s\n",w.c_str());n+=w.size();} fclose(f); printf("%s: %zu words, %zu letters\n",v[1],W.size(),n); }
