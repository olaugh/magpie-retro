// prof ROM POSITIONS LISTING N [blanks]: ticks by label, from cc65's listing of src/sweep.s
#include "../emu/emu.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;
int main(int c,char**v){ emu_open(v[1]); uint8_t*r=emu_ram(); while(r[0x1FFE]!=0x55)emu_step(1000); int base=0x27A; { FILE*f=fopen("build/trial.map","r"); char s[200]; bool in=false; while(fgets(s,200,f)){ if(strstr(s,"sweep.o"))in=true; int o; if(in&&sscanf(s," CODE Offs=%x",&o)==1){base=0x27A+o;break;} } fclose(f); }
 vector<pair<int,string>> lab; FILE*f=fopen(v[3],"r"); char s[300]; bool code=false; while(fgets(s,300,f)){ unsigned a; if(strstr(s,".code"))code=true; else if(strstr(s,".rodata")||strstr(s,".bss")||strstr(s,".zeropage")||strstr(s,"LOWCODE"))code=false; if(!code||sscanf(s,"%6xr",&a)!=1)continue; char*p=s+24; if(strlen(s)>24&&*p!=' '&&*p!=';'&&*p!='.'&&strchr(p,':')){ string q=p; lab.push_back({(int)a+base,q.substr(0,q.find(':'))}); } }
 f=fopen(v[2],"rb"); int n=atoi(v[4]),bl=c>5?atoi(v[5]):-1; static uint8_t b[12288]; int16_t h[4]; vector<double> t(65536); double all=0; while(n>0&&fread(h,2,4,f)==4&&fread(b,1,sizeof b,f)==sizeof b){ if(bl>=0&&h[0]!=bl)continue; n--; memcpy(r+0x2000,b,sizeof b); r[0x1FFE]=1; while(r[0x1FFE]!=2){ int p=emu_pc(); uint64_t a=emu_ticks(); emu_step(1); t[p]+=emu_ticks()-a; all+=emu_ticks()-a; } }
 vector<pair<double,string>> o; string glob; for(size_t i=0;i<lab.size();i++){ if(lab[i].second[0]!='@')glob=lab[i].second; double x=0; int e=i+1<lab.size()?lab[i+1].first:lab[i].first+100; for(int p=lab[i].first;p<e;p++)x+=t[p]; o.push_back({x,glob+(lab[i].second[0]=='@'?lab[i].second:"")}); } sort(o.rbegin(),o.rend()); double sum=0; for(auto&x:o)sum+=x.first; printf("%.2f s, %.0f%% found\n",all/16e6,100*sum/all); for(size_t i=0;i<34&&i<o.size();i++)printf("%5.1f%% %s\n",100*o[i].first/all,o[i].second.c_str()); }
