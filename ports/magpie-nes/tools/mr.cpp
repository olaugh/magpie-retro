#include "pch.h"
#include "Shared/Emulator.h"
#include "Shared/EmuSettings.h"
#include "Shared/NotificationManager.h"
#include "Shared/BaseControlManager.h"
#include "Shared/BaseControlDevice.h"
#include "Shared/KeyManager.h"
#include "Shared/Interfaces/INotificationListener.h"
#include "Shared/Interfaces/IInputProvider.h"
#include "Shared/Interfaces/IConsole.h"
#include "Utilities/FolderUtilities.h"
#include "Utilities/VirtualFile.h"
#include <mutex>
#include <unistd.h>
#include <condition_variable>
#include <map>
#include "/Users/john/sources/dec24-consoles/common/tools/robot.h"
using namespace std; extern long g_late,g_lateinfo; extern int g_worst;
static mutex mu; static condition_variable cv; static long frames, allowed; static int pad; static vector<uint16_t> pic(256*240);
struct L:INotificationListener{ Emulator*e; void ProcessNotification(ConsoleNotificationType t,void*)override{ if(t!=ConsoleNotificationType::PpuFrameDone)return; PpuFrameInfo f=e->GetConsoleUnsafe()->GetPpuFrame(); unique_lock<mutex> g(mu); if(f.FrameBuffer&&f.FrameBufferSize>=256*240*2)memcpy(pic.data(),f.FrameBuffer,256*240*2); frames++; { static FILE*fr_=getenv("FR")?fopen(getenv("FR"),"wb"):0; if(fr_)fwrite(pic.data(),2,61440,fr_); } cv.notify_all(); cv.wait(g,[]{return frames<allowed;}); } };
struct I:IInputProvider{ bool SetInput(BaseControlDevice*d)override{ if(d->GetPort()!=0)return false; for(int i=0;i<8;i++)d->SetBitValue(i,pad>>i&1); return true; } };
static void go(int k){ if(k<1)return; unique_lock<mutex> g(mu); allowed+=k; cv.notify_all(); long w=allowed; cv.wait(g,[w]{return frames>=w;}); }
static uint8_t*wr_,*ir_;
#define SYN 0x100000
static int rd(unsigned a){ if(a<0x800)return ir_[a]; if(a<SYN)return wr_[a-0x6000]; if(a<2*SYN){a-=SYN;return wr_[5*8192+(a&3)*512+(a>>2)];} if(a<3*SYN)return wr_[8192+a-2*SYN]; return wr_[2*8192+0x15A4+a-3*SYN]; }
static void wrt(unsigned a,int v){ if(a<0x800)ir_[a]=v; else if(a<SYN)wr_[a-0x6000]=v; }
static void ppm(const char*n){ static const uint32_t P[64]={0x666666,0x002A88,0x1412A7,0x3B00A4,0x5C007E,0x6E0040,0x6C0600,0x561D00,0x333500,0x0B4800,0x005200,0x004F08,0x00404D,0,0,0,0xADADAD,0x155FD9,0x4240FF,0x7527FE,0xA01ACC,0xB71E7B,0xB53120,0x994E00,0x6B6D00,0x388700,0x0C9300,0x008F32,0x007C8D,0,0,0,0xFFFEFF,0x64B0FF,0x9290FF,0xC676FF,0xF36AFF,0xFE6ECC,0xFE8170,0xEA9E22,0xBCBE00,0x88D800,0x5CE430,0x45E082,0x48CDDE,0x4F4F4F,0,0,0xFFFEFF,0xC0DFFF,0xD3D2FF,0xE8C8FF,0xFBC2FF,0xFEC4EA,0xFECCC5,0xF7D8A5,0xE4E594,0xCFEF96,0xBDF4AB,0xB3F3CC,0xB5EBF2,0xB8B8B8,0,0};
 FILE*f=fopen(n,"wb"); fprintf(f,"P6\n256 240\n255\n"); for(auto x:pic){uint32_t q=P[x&63]; fputc(q>>16,f);fputc(q>>8,f);fputc(q,f);} fclose(f); }
static void press(int k,int n){ static const uint8_t m[8]={8,4,2,1,64,32,128,16}; /* U D L R B SEL A START as n5's bits, MSB=A */ int p=0; for(int i=0;i<8;i++)if(k>>i&1)p|=m[i]; int q=0; static const int o[8]={7,6,5,4,3,2,1,0}; /* n5 bit7=A: Mesen's BitValue order below */
  extern int mapbits(int); pad=mapbits(p); go(n); if(k){pad=0;go(n);} }
int mapbits(int p){ static int b[8]={0},ok=0; if(!ok){ const char*s=getenv("BITS"); ok=1; int d[8]={128,64,32,16,1,2,4,8}; memcpy(b,d,sizeof d); } /* mesen.py K: a b s T u d l r = pad bits given to nx */ int q=0; if(p&128)q|=b[0]; if(p&64)q|=b[1]; if(p&32)q|=b[2]; if(p&16)q|=b[3]; if(p&8)q|=b[4]; if(p&4)q|=b[5]; if(p&2)q|=b[6]; if(p&1)q|=b[7]; return q; }
static long fr(){return frames;}
static void status(){ printf("[Mesen: %ld frames; writes to the PPU while it draws: %ld (last %lx); latest write %d dots after the blank began; hz %d]\n",frames,g_late,g_lateinfo,g_worst,0); }
int main(int c,char**v){ setvbuf(stdout,0,_IOLBF,0); FolderUtilities::SetHomeFolder(getenv("NXHOME")); static unique_ptr<Emulator> e(new Emulator()); e->Initialize(false); auto*s=e->GetSettings(); s->SetFlag(EmulationFlags::MaximumSpeed); { EmulationConfig q=s->GetEmulationConfig(); q.EmulationSpeed=0; s->SetEmulationConfig(q); }
 NesConfig n=s->GetNesConfig(); n.Port1.Type=ControllerType::NesController; bool hard=getenv("HARD"); n.RamPowerOnState=getenv("ZERO")?RamState::AllZeros:RamState::Random; n.RandomizeMapperPowerOnState=n.RandomizeCpuPpuAlignment=n.RestrictPpuAccessOnFirstFrame=hard; n.EnableOamDecay=getenv("DECAY")!=0; n.EnablePpuOamRowCorruption=getenv("ROWCOR")!=0; n.EnablePpu2000ScrollGlitch=n.EnablePpu2006ScrollGlitch=n.EnablePpuSpriteEvalBug=hard; if(getenv("PAL"))n.Region=ConsoleRegion::Pal; s->SetNesConfig(n);
 static auto l=make_shared<L>(); l->e=e.get(); e->GetNotificationManager()->RegisterNotificationListener(l); allowed=1; static I in; if(!e->LoadRom((VirtualFile)string(v[1]),VirtualFile())){puts("cannot load");return 1;} e->RegisterInputProvider(&in); go(1);
 ir_=(uint8_t*)e->GetMemory(MemoryType::NesInternalRam).Memory; wr_=(uint8_t*)e->GetMemory(MemoryType::NesSaveRam).Memory;
 if(getenv("RAM")){ /* a battery, then power on again */ }
 if(!strcmp(v[3],"script")){ /* ROM SYM script [FRAMES:buttons or name.ppm, @=soft reset]...: buttons in n5 bits */
   auto look=[&](unsigned a){return wr_[a-0x6000];}; for(int i=4;i<c;i++){ int a,b; if(v[i][0]=='@'){ thread t([&]{e->Reset();}); allowed+=5; cv.notify_all(); t.join(); } else if(sscanf(v[i],"%d:%d",&a,&b)==2){ pad=mapbits(b); go(3); pad=0; go(a); } else if(isdigit(v[i][0]))go(atoi(v[i])); else if(v[i][0]=='='){ unsigned x=strtoul(v[i]+1,0,16); printf("%s: %02x\n",v[i],rd(x)); } else ppm(v[i]); } status(); fflush(stdout); _exit(0); }
 char sy[400]; sprintf(sy,"%s/sym.%s.%s",getenv("NXHOME"),v[3],v[5]); { FILE*f=fopen(v[2],"r"),*o=fopen(sy,"w"); char q[200]; while(fgets(q,200,f))fputs(q,o); fprintf(o,"crs %x\nbests %x\nkepts %x\n",SYN,2*SYN,3*SYN); fclose(f); fclose(o); }
 press(0,65+atoi(v[5])*7); Robot R={rd,press,fr,0,0,ppm,wrt}; int r=robot_run(&R,sy,v[3],v[3],atoi(v[4]),atoi(v[5]),0); status(); fflush(stdout); _exit(r!=0); }
