// sx ROM [commands]: a Super NES without a window (the snes9x library in magpie-snes). f N; k BUTTONS N (U D L R A B X=C S); s FILE.ppm; b/w/d ADDR (hex, offset in work RAM); u ADDR VAL MAX; R ...
#include "libretro.h"
#include "robot.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
union Pr{struct{uint8_t l,h;}B;uint16_t W;}; struct SRegisters{uint8_t DB;Pr P,A,D,S,X,Y;union{struct{uint16_t xPC;uint8_t xPB,z;}B;uint32_t xPBPC;}PC;}; extern SRegisters Registers;
static int keys; static long nfr; static std::vector<unsigned char> pic; static unsigned pw,ph; static int fmt; static unsigned char*W;
static void lg(enum retro_log_level l,const char*f,...){}
static int av=11; /* 1 draw, 2 sound on, 8 no sound chip at all */
static bool env(unsigned c,void*d){ switch(c){ case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE: *(int*)d=av; return true; case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: fmt=*(int*)d; return true; case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char**)d="/private/tmp"; return true; case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((retro_log_callback*)d)->log=lg; return true; case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*)d=false; return true; } return false; }
static void video(const void*d,unsigned w,unsigned h,size_t p){ if(!d||!(av&1))return; pw=w;ph=h;pic.resize(w*h*3); for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){ unsigned v=((const uint16_t*)((const char*)d+y*p))[x]; unsigned char*o=&pic[(y*w+x)*3]; if(fmt==RETRO_PIXEL_FORMAT_RGB565){o[0]=(v>>11)*255/31;o[1]=(v>>5&63)*255/63;}else{o[0]=(v>>10&31)*255/31;o[1]=(v>>5&31)*255/31;} o[2]=(v&31)*255/31; } }
static void aud(int16_t,int16_t){} static size_t audb(const int16_t*,size_t n){return n;} static void poll(){}
static int16_t inp(unsigned port,unsigned dev,unsigned ix,unsigned id){ if(port||dev!=RETRO_DEVICE_JOYPAD)return 0; static const int m[8]={RETRO_DEVICE_ID_JOYPAD_UP,RETRO_DEVICE_ID_JOYPAD_DOWN,RETRO_DEVICE_ID_JOYPAD_LEFT,RETRO_DEVICE_ID_JOYPAD_RIGHT,RETRO_DEVICE_ID_JOYPAD_B,RETRO_DEVICE_ID_JOYPAD_X,RETRO_DEVICE_ID_JOYPAD_A,RETRO_DEVICE_ID_JOYPAD_START}; if(id==RETRO_DEVICE_ID_JOYPAD_MASK){int r=0;for(int i=0;i<8;i++)if(keys>>i&1)r|=1<<m[i];return r;} for(int i=0;i<8;i++)if((int)id==m[i])return keys>>i&1; return 0; }
static bool all=getenv("DRAW"); 
static unsigned NMI; /* the interrupt's address, from the ROM */
static FILE*pcl=getenv("PCLOG")?fopen(getenv("PCLOG"),"w"):0; static void run(int n){while(n-->0){av=8|(n==0||all);retro_run();nfr++;if(pcl){ unsigned x=Registers.PC.xPBPC&0xFFFFFF,s=Registers.S.W; if(x<0x10000&&(x&0xFFFF)==(NMI&0xFFFF))x=W[(s+2)&0x1FFF]|W[(s+3)&0x1FFF]<<8|W[(s+4)&0x1FFF]<<16; /* the interrupt just taken: what it interrupted */ fprintf(pcl,"%x\n",x); }}} /* only the last frame is drawn */ static int rd(unsigned a){return W[a&0x1FFFF];} static long rfr(){return nfr;}
static void press(int k,int n){keys=k;run(n);if(k){keys=0;run(n);}}
static void rwr(unsigned a,int v){W[a&0x1FFFF]=v;}
static void rpic(const char*f){FILE*o=fopen(f,"wb");fprintf(o,"P6 %u %u 255\n",pw,ph);fwrite(pic.data(),1,pic.size(),o);fclose(o);}
static int rpix(int x,int y){const unsigned char*o=&pic[(y*pw+x)*3];return o[0]<<16|o[1]<<8|o[2];}
/* the battery RAM. old: as it was before the last write */
static unsigned char*B,old[32768]; void sx_wrote(unsigned a){ unsigned o=((a&0x7fff)-0x6000+((a&0x1f0000)>>3))&0x7fff,p=(o+1)&0x7fff; if(!B)return; if(robot_wrote)robot_wrote(o,2,old[p]); old[o]=B[o]; old[p]=B[p]; }
void S9xReset(void); static void rbat(unsigned char*o){memcpy(o,B,32768);}
static void rboot(const unsigned char*b){ if(!b){retro_reset();return;} S9xReset(); memcpy(B,b,32768); memcpy(old,b,32768); for(int i=0;i<0x20000;i++)W[i]=rand(); }
int main(int c,char**v){ retro_set_environment(env); retro_set_video_refresh(video); retro_set_audio_sample(aud); retro_set_audio_sample_batch(audb); retro_set_input_poll(poll); retro_set_input_state(inp); retro_init(); { extern int sx_nosound; sx_nosound=!getenv("SOUND"); } FILE*f=fopen(v[1],"rb"); if(!f)return 1; fseek(f,0,SEEK_END); std::string r(ftell(f),0); rewind(f); fread(&r[0],1,r.size(),f); fclose(f); retro_game_info g={v[1],r.data(),r.size(),0}; if(!retro_load_game(&g)){puts("cannot load");return 1;} NMI=0xC00000|(unsigned char)r[0xFFEA]|(unsigned char)r[0xFFEB]<<8; W=(unsigned char*)retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); if(retro_get_memory_size(RETRO_MEMORY_SAVE_RAM)==32768){B=(unsigned char*)retro_get_memory_data(RETRO_MEMORY_SAVE_RAM); memcpy(old,B,32768);}
 auto A=[&](int i){return (unsigned)strtoul(v[i],0,16);};
 for(int i=2;i<c;i++)switch(v[i][0]){ case'f':run(atoi(v[++i]));break; case'k':{static const char*nm="UDLRBCAS";int k=0;for(char*p=v[++i];*p;p++)k|=1<<(strchr(nm,*p)-nm);keys=k;run(atoi(v[++i]));keys=0;run(4);}break;
  case's':{FILE*o=fopen(v[++i],"wb");fprintf(o,"P6 %u %u 255\n",pw,ph);fwrite(pic.data(),1,pic.size(),o);fclose(o);}break;
  case'r':for(int j=0;j<atoi(v[i+1]);j++){run(1);printf("pc %06x a %04x x %04x y %04x s %04x d %04x db %02x p %04x\n",Registers.PC.xPBPC&0xFFFFFF,Registers.A.W,Registers.X.W,Registers.Y.W,Registers.S.W,Registers.D.W,Registers.DB,Registers.P.W);}i++;break;
  case'b':printf("%02x\n",rd(A(++i)));break; case'd':{unsigned a=A(++i);int n=atoi(v[++i]);while(n--){printf("%d ",rd(a)|rd(a+1)<<8);a+=2;}puts("");}break;
  case'u':{unsigned a=A(i+1);int x=A(i+2),m=atoi(v[i+3]),n=0;i+=3;while(rd(a)!=x&&n<m){run(1);n++;}printf("until: %d\n",n);}break;
  case'P':{int n=atoi(v[++i]);FILE*o=fopen(v[++i],"w");while(n--){run(1);fprintf(o,"%x\n",Registers.PC.xPBPC&0xFFFFFF);}fclose(o);}break;
  case'W':{FILE*o=fopen(v[++i],"wb");fwrite(B,1,32768,o);fclose(o);}break; case'L':{unsigned char b[32768];FILE*o=fopen(v[++i],"rb");if(!o||fread(b,1,32768,o)!=32768)return 1;fclose(o);rboot(b);}break; /* W FILE, L FILE: the battery RAM saved; the machine started anew with it */
  case'R':{Robot q={rd,press,rfr,0,0,rpic,rwr,B?rbat:0,rboot,rpix};i+=5;{ int x=robot_run(&q,v[i-4],v[i-3],v[i-2],atoi(v[i-1]),atoi(v[i]),0); if(i+1>=c||x)return x; break; }} }
 return 0; }
