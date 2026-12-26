// Gearsystem (tools-dl/sms-gearsystem) behind the same calls
#include "gearsystem.h"
#include "SegaMemoryRule.h"
#include "emu.h"
#include <vector>
const char*emu_name="Gearsystem"; bool g_mcp_stdio_mode=false; static GearsystemCore*C; static u8*fb; static int ggear;
int emu_load(const char*rom,int gg,int pal){ C=new GearsystemCore; C->Init(GS_PIXEL_RGBA8888); fb=new u8[320*300*4](); ggear=gg; FILE*f=fopen(rom,"rb"); if(!f)return 0; std::vector<u8> b(4<<20); int n=fread(b.data(),1,b.size(),f); fclose(f);
 Cartridge::ForceConfiguration k; k.type=Cartridge::CartridgeSegaMapper; k.zone=gg?Cartridge::CartridgeExportGG:Cartridge::CartridgeExportSMS; k.region=pal?Cartridge::CartridgePAL:Cartridge::CartridgeNTSC; k.system=gg?Cartridge::CartridgeGG2ASIC:Cartridge::CartridgeSMS; return C->LoadROMFromBuffer(b.data(),n,&k); }
void emu_reset(void){ C->ResetROMPreservingRAM(); }
void emu_frame(int d,int p){ static const int from[7]={P_U,P_D,P_L,P_R,P_1,P_2,P_S}; static const GS_Keys to[7]={Key_Up,Key_Down,Key_Left,Key_Right,Key_1,Key_2,Key_Start}; static int o; for(int i=0;i<7;i++)if((p^o)&from[i]){ if(p&from[i])C->KeyPressed(Joypad_1,to[i]); else C->KeyReleased(Joypad_1,to[i]); } o=p; static s16 s[GS_AUDIO_BUFFER_SIZE*4]; int n=0; C->RunToVBlank(fb,s,&n,NULL,d); }
int emu_read(unsigned a){return C->GetMemory()->Read(a);} void emu_write(unsigned a,int v){C->GetMemory()->Write(a,v);}
unsigned char*emu_sram(void){ return C->GetMemory()->GetCurrentRule()->GetRamBanks(); }
int emu_pic(unsigned char*q,int*h){ GS_RuntimeInfo r; C->GetRuntimeInfo(r); *h=r.screen_height; for(int i=0;i<r.screen_width*r.screen_height;i++)for(int j=0;j<3;j++)*q++=fb[i*4+j]; return r.screen_width; }
#include "Processor.h"
int emu_pc(void){ return C->GetProcessor()->GetState()->PC->GetValue(); }
