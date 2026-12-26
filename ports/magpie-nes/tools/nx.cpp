// nx ROM.nes FRAMES [FRAME:buttons ...] [OUT.ppm]: Mesen's NES core with no window, no sound, frame by frame. A first version, for checking pictures and the RAM map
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
using namespace std; static mutex mu; static condition_variable cv; static long frames, allowed; static int pad; static vector<uint16_t> pic(256*240);
struct L:INotificationListener{ Emulator*e; void ProcessNotification(ConsoleNotificationType t,void*)override{ if(t!=ConsoleNotificationType::PpuFrameDone)return; PpuFrameInfo f=e->GetConsoleUnsafe()->GetPpuFrame(); unique_lock<mutex> g(mu); if(f.FrameBuffer&&f.FrameBufferSize>=256*240*2)memcpy(pic.data(),f.FrameBuffer,256*240*2); frames++; cv.notify_all(); cv.wait(g,[]{return frames<allowed;}); } };
struct I:IInputProvider{ bool SetInput(BaseControlDevice*d)override{ if(d->GetPort()!=0)return false; for(int i=0;i<8;i++)d->SetBitValue(i,pad>>i&1); return true; } };
static void go(int k){ unique_lock<mutex> g(mu); allowed+=k; cv.notify_all(); long w=allowed; cv.wait(g,[w]{return frames>=w;}); }
int main(int c,char**v){ FolderUtilities::SetHomeFolder(getenv("NXHOME")?getenv("NXHOME"):"/private/tmp/claude-501/nes/mesen/home"); unique_ptr<Emulator> e(new Emulator()); e->Initialize(false); auto*s=e->GetSettings(); s->SetFlag(EmulationFlags::MaximumSpeed); { EmulationConfig q=s->GetEmulationConfig(); q.EmulationSpeed=0; s->SetEmulationConfig(q); } NesConfig n=s->GetNesConfig(); n.Port1.Type=ControllerType::NesController; n.RamPowerOnState=RamState::AllZeros; s->SetNesConfig(n);
 auto l=make_shared<L>(); l->e=e.get(); e->GetNotificationManager()->RegisterNotificationListener(l); allowed=1; I in; if(!e->LoadRom((VirtualFile)string(v[1]),VirtualFile())){puts("cannot load");return 1;} e->RegisterInputProvider(&in);
 int N=atoi(v[2]); map<int,int> ev; const char*out=0; for(int i=3;i<c;i++){int a,b; if(sscanf(v[i],"%d:%d",&a,&b)==2)ev[a]=b; else out=v[i];} auto t0=chrono::steady_clock::now(); for(int f=1;f<N;f++){ if(ev.count(f))pad=ev[f]; go(1); } double dt=chrono::duration<double>(chrono::steady_clock::now()-t0).count();
 auto m=e->GetMemory(MemoryType::NesSaveRam); auto w=e->GetMemory(MemoryType::NesWorkRam); printf("%d frames in %.2f s (%.0f a second); save RAM %u, work RAM %u bytes\n",N,dt,N/dt,m.Size,w.Size);
 if(out){ static const uint32_t P[64]={0x666666,0x002A88,0x1412A7,0x3B00A4,0x5C007E,0x6E0040,0x6C0600,0x561D00,0x333500,0x0B4800,0x005200,0x004F08,0x00404D,0,0,0,0xADADAD,0x155FD9,0x4240FF,0x7527FE,0xA01ACC,0xB71E7B,0xB53120,0x994E00,0x6B6D00,0x388700,0x0C9300,0x008F32,0x007C8D,0,0,0,0xFFFEFF,0x64B0FF,0x9290FF,0xC676FF,0xF36AFF,0xFE6ECC,0xFE8170,0xEA9E22,0xBCBE00,0x88D800,0x5CE430,0x45E082,0x48CDDE,0x4F4F4F,0,0,0xFFFEFF,0xC0DFFF,0xD3D2FF,0xE8C8FF,0xFBC2FF,0xFEC4EA,0xFECCC5,0xF7D8A5,0xE4E594,0xCFEF96,0xBDF4AB,0xB3F3CC,0xB5EBF2,0xB8B8B8,0,0};
  FILE*f=fopen(out,"wb"); fprintf(f,"P6\n256 240\n255\n"); for(auto x:pic){uint32_t q=P[x&63]; fputc(q>>16,f);fputc(q>>8,f);fputc(q,f);} fclose(f); }
 fflush(stdout); _exit(0); }
