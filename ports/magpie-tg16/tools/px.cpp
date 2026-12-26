// px ROM.pce FRAMES [FRAME:buttons ..] [-v VRAM] [-r RAM] [-b BRAM] [-o OUT.ppm] [-cd]: Mesen's PC Engine core, no window, no sound. Buttons as in h6.c. -cd: a console with a CD unit, so with backup RAM. The picture is what the filter keeps of a line, in the VDC's own points
#include "pch.h"
#include "Shared/Emulator.h"
#include "Shared/EmuSettings.h"
#include "Shared/NotificationManager.h"
#include "Shared/BaseControlManager.h"
#include "Shared/BaseControlDevice.h"
#include "Shared/Interfaces/INotificationListener.h"
#include "Shared/Interfaces/IInputProvider.h"
#include "Shared/Interfaces/IConsole.h"
#include "PCE/PceConstants.h"
#include "Utilities/FolderUtilities.h"
#include "Utilities/VirtualFile.h"
#include <mutex>
#include <unistd.h>
#include <condition_variable>
#include <map>
using namespace std; static mutex mu; static condition_variable cv; static long frames, allowed; static int pad; static const int MW=PceConstants::MaxScreenWidth, SH=PceConstants::ScreenHeight; static vector<uint16_t> pic(MW*(SH+1));
struct L:INotificationListener{ void ProcessNotification(ConsoleNotificationType t,void*p)override{ if(t!=ConsoleNotificationType::PpuFrameDone)return; unique_lock<mutex> g(mu); if(p)memcpy(pic.data(),p,pic.size()*2); frames++; cv.notify_all(); cv.wait(g,[]{return frames<allowed;}); } };
// Mesen's order: up down left right select run I II
struct I:IInputProvider{ bool SetInput(BaseControlDevice*d)override{ static const int m[8]={16,64,128,32,4,8,1,2}; if(d->GetPort()!=0)return false; for(int i=0;i<8;i++)d->SetBitValue(i,(pad&m[i])!=0); return true; } };
static void go(int k){ unique_lock<mutex> g(mu); allowed+=k; cv.notify_all(); long w=allowed; cv.wait(g,[w]{return frames>=w;}); }
static void dump(Emulator*e,MemoryType t,const char*n){ auto m=e->GetMemory(t); FILE*f=fopen(n,"wb"); if(m.Memory)fwrite(m.Memory,1,m.Size,f); fclose(f); }
int main(int c,char**v){ map<int,int> ev; const char*out=0,*vr=0,*ra=0,*br=0,*bi=0; bool cd=false; int N=atoi(v[2]); for(int i=3;i<c;i++){ int a,b; string s=v[i]; if(sscanf(v[i],"%d:%d",&a,&b)==2)ev[a]=b; else if(s=="-cd")cd=true; else if(s=="-v")vr=v[++i]; else if(s=="-r")ra=v[++i]; else if(s=="-b")br=v[++i]; else if(s=="-B")bi=v[++i]; else if(s=="-o")out=v[++i]; }
 FolderUtilities::SetHomeFolder(getenv("PXHOME")?getenv("PXHOME"):"/private/tmp/claude-501/tg16/pxhome"); unique_ptr<Emulator> e(new Emulator()); e->Initialize(false); auto*s=e->GetSettings(); s->SetFlag(EmulationFlags::MaximumSpeed); { EmulationConfig q=s->GetEmulationConfig(); q.EmulationSpeed=0; s->SetEmulationConfig(q); }
 PcEngineConfig p=s->GetPcEngineConfig(); p.Port1.Type=ControllerType::PceController; p.EnableCdRomForHuCardGames=cd; p.ConsoleType=PceConsoleType::TurboGrafx; s->SetPcEngineConfig(p);
 auto l=make_shared<L>(); e->GetNotificationManager()->RegisterNotificationListener(l); allowed=1; I in; if(!e->LoadRom((VirtualFile)string(v[1]),VirtualFile())){puts("cannot load");_exit(1);} e->RegisterInputProvider(&in); if(bi){auto m=e->GetMemory(MemoryType::PceSaveRam); FILE*f=fopen(bi,"rb"); fread(m.Memory,1,2048,f); fclose(f);}
 auto t0=chrono::steady_clock::now(); for(int f=1;f<N;f++){ if(ev.count(f))pad=ev[f]; go(1); } double dt=chrono::duration<double>(chrono::steady_clock::now()-t0).count(); printf("mesen: %d frames in %.2f s (%.0f a second)\n",N,dt,N/dt);
 if(vr)dump(e.get(),MemoryType::PceVideoRam,vr); if(ra)dump(e.get(),MemoryType::PceWorkRam,ra); if(br)dump(e.get(),MemoryType::PceSaveRam,br);
 if(out){ int d=pic[MW*SH+100]; if(d<2||d>4)d=4; int x0=PceConstants::GetLeftOverscan(d),w=PceConstants::GetRowWidth(d); FILE*f=fopen(out,"wb"); fprintf(f,"P6\n%d %d\n255\n",w,SH); for(int y=0;y<SH;y++)for(int x=0;x<w;x++){ int q=pic[y*MW+x0+x]&511; fputc((q>>3&7)*255/7,f); fputc((q>>6&7)*255/7,f); fputc((q&7)*255/7,f); } fclose(f); }
 fflush(stdout); _exit(0); }
