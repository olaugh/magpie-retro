// r68 [options] PROG.bin [FILE@HEX ...]: a bare 68000 with memory, for timing: Moira (github.com/dirkwhoffmann/Moira, MIT), exact to the clock and to the place of every bus access in an instruction
//  PROG is loaded and started at $1000; the stack is below $F00000 unless -m. Ports: byte to $FF0000 prints; long to $FF0004 ends with that code; long from $FF0008: clocks so far
//  -st        the Atari ST: every access waits for the next multiple of four clocks
//  -am N      the Amiga: 640 pixels across, 256 lines, N bitplanes, PAL; all memory shares the chips' bus ($C00000 "slow" memory does too). Slots as in the Hardware Manual: planes 4 2 3 1
//  -m KB      memory ends there: anything above stops the run
//  -p FILE    samples of the program counter, clocks by symbol of FILE (nm -n)
//  -d FILE    a file for the program to read, as from a disk that takes no time: the first is number 0. Long to $FF0010: where to, to $FF0014: number << 24 | place in the file, to $FF0018: how many bytes,
//             which does it; long from $FF0018: how many it got
//  -g LO-HI   (hex) memory that is somebody else's: touching it stops the run. As often as wanted
//  -cpu N     68000 as it is, 68020, 68030: with all their address lines, so that an address with something in its top byte stops the run (clocks are then not to be relied on)
//  -w         counts of clocks waited, at the end
#include "Moira.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
using namespace moira; using namespace std;
static u8 mem[1<<24]; static int st,am=-1; static u32 top=0xF00000; static long waited; static bool wide; static u32 rg[4]; static vector<pair<u32,u32>> guard; static vector<vector<u8>> disk; static int done=-1;
class Cpu:public Moira{ public:
 void bus()const{ i64&k=const_cast<Cpu*>(this)->clock; if(st){ if((k-2)&3){k+=2;waited+=2;} } else if(am>2){ for(;;){ long cc=k/2,f=cc%(312*227),x=f%227,y=f/227; if(y<44||y>=300||x<0x3C||x>=0xDC)break; int s=x&3; if(!(s==0?am>3:s==1?am>1:s==2?am>2:am>0))break; k+=2; waited+=2; } } }
 void chk(u32 a)const{ bool g=false; for(auto&r:guard)if(a>=r.first&&a<r.second)g=true; if((a>=top&&(a>>16)!=0xFF)||g||(wide&&a>>24)){ fprintf(stderr,"r68: address %06x at pc %06x\n",a,getPC0()); done=99; } }
 u8 read8(u32 a)const override{ bus(); chk(a); a&=0xFFFFFF; return mem[a]; }
 u16 read16(u32 a)const override{ bus(); chk(a); a&=0xFFFFFF; if(a==0xFF0018)return rg[3]>>16; if(a==0xFF001A)return rg[3]; if(a>>16==0xFF){ if(a==0xFF0008)return getClock()>>16; if(a==0xFF000A)return getClock(); return 0; } return mem[a]<<8|mem[a+1]; }
 u32 read32(u32 a)const override{ return (u32)read16(a)<<16|read16(a+2); }
 void write8(u32 a,u8 v)const override{ bus(); chk(a); a&=0xFFFFFF; if(a==0xFF0000){putchar(v);return;} mem[a]=v; }
 void write16(u32 a,u16 v)const override{ bus(); chk(a); a&=0xFFFFFF; if(a>>16==0xFF){ if(a==0xFF0006)done=v; if(a>=0xFF0010&&a<0xFF001C){ u32&r=rg[(a-0xFF0010)/4]; r=a&2?(r&0xFFFF0000)|v:(r&0xFFFF)|(u32)v<<16; if(a==0xFF001A){ auto&f=disk.at(rg[1]>>24); u32 p=rg[1]&0xFFFFFF,n=rg[2],k=0; for(;k<n&&p+k<f.size();k++){ chk(rg[0]+k); mem[(rg[0]+k)&0xFFFFFF]=f[p+k]; } rg[3]=k; } } return; } mem[a]=v>>8; mem[a+1]=v; }
 void write32(u32 a,u32 v)const override{ write16(a,v>>16); write16(a+2,v); }
 void didEnterException(M68kException e,u8 n)const { }
};
int main(int c,char**v){ const char*prof=0; int i=1,model=68000; bool w=false; for(;i<c&&v[i][0]=='-';i++){ string o=v[i]; if(o=="-st")st=1; else if(o=="-am")am=atoi(v[++i]); else if(o=="-m")top=atoi(v[++i])*1024; else if(o=="-p")prof=v[++i]; else if(o=="-w")w=true; else if(o=="-cpu")model=atoi(v[++i]); else if(o=="-g"){ unsigned x,y; if(sscanf(v[++i],"%x-%x",&x,&y)!=2)return 1; guard.push_back({x,y}); } else if(o=="-d"){ FILE*f=fopen(v[++i],"rb"); if(!f){perror(v[i]);return 1;} vector<u8> b; int x; while((x=fgetc(f))!=EOF)b.push_back(x); fclose(f); disk.push_back(b); } else {puts("option?");return 1;} }
 auto load=[&](string n){ u32 a=0x1000; size_t q=n.find('@'); if(q!=string::npos){a=strtoul(n.c_str()+q+1,0,16); n=n.substr(0,q);} FILE*f=fopen(n.c_str(),"rb"); if(!f){perror(n.c_str());exit(1);} size_t k=fread(mem+a,1,sizeof mem-a,f); fclose(f); if(a+k>top){printf("%s does not fit: ends at %zx\n",n.c_str(),a+k);exit(1);} };
 for(;i<c;i++)load(v[i]); auto pl=[&](u32 a,u32 x){mem[a]=x>>24;mem[a+1]=x>>16;mem[a+2]=x>>8;mem[a+3]=x;}; u32 t=top; pl(0,t); for(int k=1;k<64;k++)pl(k*4,k==1?0x1000:0x800); mem[0x800]=0x4E; mem[0x801]=0x72; mem[0x802]=0x27; // stop
 static Cpu cpu; cpu.setModel(model==68020?CPUModel::M68020:model==68030?CPUModel::M68030:CPUModel::M68000); wide=model!=68000; cpu.reset(); cpu.setClock(0); vector<long> h; if(prof)h.resize(1<<19);
 static u32 ring[64]; unsigned rp=0; while(done<0){ u32 pc=cpu.getPC0(); ring[rp++&63]=pc; if(pc==0x800||!(mem[pc]|mem[pc+1]|mem[pc+2]|mem[pc+3])){ u32 s=cpu.getSP(); fprintf(stderr,"r68: exception, stack:"); for(int k=0;k<14;k+=2)fprintf(stderr," %04x",mem[s+k]<<8|mem[s+k+1]); fprintf(stderr,"\nlast places:"); for(int k=0;k<64;k++)fprintf(stderr," %x",ring[(rp+k)&63]); fprintf(stderr,"\n"); done=98; break; } i64 k=cpu.getClock(); cpu.execute(); if(prof&&pc<1<<20)h[pc>>1]+=cpu.getClock()-k; }
 fflush(stdout); if(w)fprintf(stderr,"%lld clocks, %ld of them waited (%.1f%%)\n",(long long)cpu.getClock(),waited,100.*waited/(cpu.getClock()-waited));
 if(prof){ FILE*f=fopen(prof,"r"); vector<pair<u32,string>> s; char b[200],ty; unsigned a; while(fscanf(f,"%x %c %199s",&a,&ty,b)==3)if(ty=='T'||ty=='t')s.push_back({a,b}); fclose(f); sort(s.begin(),s.end()); map<string,long> m; long tot=0; for(size_t p=0;p<h.size();p++)if(h[p]){ auto it=upper_bound(s.begin(),s.end(),make_pair((u32)(p*2),string("~"))); m[it==s.begin()?"?":(it-1)->second]+=h[p]; tot+=h[p]; } vector<pair<long,string>> r; for(auto&x:m)r.push_back({x.second,x.first}); sort(r.rbegin(),r.rend()); for(size_t k=0;k<r.size()&&k<28;k++)fprintf(stderr,"%5.1f%% %12ld %s\n",100.*r[k].first/tot,r[k].first,r[k].second.c_str()); }
 return done; }
