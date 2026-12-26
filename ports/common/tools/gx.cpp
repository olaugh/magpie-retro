// gx ROM [commands]: run a Genesis ROM without a window. f N = frames, k BUTTONS N = hold for N frames then release 4, s FILE.ppm = picture,
// u ADDR VAL MAX = until byte equals, w/b/l ADDR = print word/byte/long, t N = N times: frames between changes of a word at ADDR (t ADDR N)
#include "gxtest.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
extern "C" { 
#include "shared.h"
extern t_bitmap bitmap;
}
#include <zlib.h>
#include "robot.h"
static GX::Emulator*E; static long nfr;
/* n frames; only the last one is drawn (DRAW=1: all of them) */
static bool all=getenv("DRAW"); static int padbits;
static void setpad(const GX::Input&q){ padbits=(q.up?INPUT_UP:0)|(q.down?INPUT_DOWN:0)|(q.left?INPUT_LEFT:0)|(q.right?INPUT_RIGHT:0)|(q.a?INPUT_A:0)|(q.b?INPUT_B:0)|(q.c?INPUT_C:0)|(q.start?INPUT_START:0); }
static FILE*pcl=getenv("PCLOG")?fopen(getenv("PCLOG"),"w"):0;   /* PCLOG=FILE: the program counter after every frame, for hot.py */
static void frames(int n){ input.pad[0]=padbits; input.pad[1]=0; while(n-->0){system_frame_gen(n&&!all); if(pcl)fprintf(pcl,"%x\n",m68k_get_reg(M68K_REG_PC));} }
static int rread(unsigned a){return E->ReadByte(a)&255;} static long rfr(void){return nfr;}
static void rpress(int k,int n){ GX::Input q; q.up=k&1;q.down=k>>1&1;q.left=k>>2&1;q.right=k>>3&1;q.b=k>>4&1;q.c=k>>5&1;q.a=k>>6&1;q.start=k>>7&1; setpad(q); frames(n); nfr+=n; if(k){q.Clear();setpad(q);frames(n);nfr+=n;} }
static uint32_t mycrc(const std::string&q){uint32_t c=~0u; for(unsigned char b:q){c^=b; for(int k=0;k<8;k++)c=c>>1^(c&1?0xEDB88320u:0);} return ~c;}
static void png(const char*name,const std::string&raw,int w,int h){ FILE*o=fopen(name,"wb"); auto be=[&](uint32_t x){unsigned char b[4]={(unsigned char)(x>>24),(unsigned char)(x>>16),(unsigned char)(x>>8),(unsigned char)x}; return std::string((char*)b,4);};
 auto ch=[&](std::string t,std::string d){ std::string q=t+d; std::string l=be(d.size())+q+be(mycrc(q)); fwrite(l.data(),1,l.size(),o);};
 fwrite("\x89PNG\r\n\x1a\n",1,8,o); ch("IHDR",be(w)+be(h)+std::string("\x08\x02\0\0\0",5)); uLongf n=compressBound(raw.size()); std::string z(n,0); compress((Bytef*)z.data(),&n,(const Bytef*)raw.data(),raw.size()); z.resize(n); ch("IDAT",z); ch("IEND",""); fclose(o); }
static void rwr(unsigned a,int v){E->WriteByte(a,v);}
static void rpic(const char*f){ std::string raw; int w=bitmap.viewport.w,h=bitmap.viewport.h; for(int y=0;y<h;y++){ raw+='\0'; uint16_t*r=(uint16_t*)(bitmap.data+(y+bitmap.viewport.y)*bitmap.pitch)+bitmap.viewport.x; for(int x=0;x<w;x++){int p=r[x]; raw+=char((p>>11)*255/31); raw+=char((p>>5&63)*255/63); raw+=char((p&31)*255/31);} } png(f,raw,w,h); }
static int rpix(int x,int y){ int p=((uint16_t*)(bitmap.data+(y+bitmap.viewport.y)*bitmap.pitch))[bitmap.viewport.x+x]; return (p>>11)<<19|(p>>5&63)<<10|(p&31)<<3; }
/* the battery RAM: the odd bytes of sram.sram */
extern "C" void gx_sram_byte(unsigned a,unsigned d){ sram_write_byte(a,d); if(robot_wrote&&(a&1))robot_wrote((a&0xffff)>>1,1,0); }
extern "C" void gx_sram_word(unsigned a,unsigned d){ sram_write_word(a,d); if(robot_wrote)robot_wrote((a&0xffff)>>1,1,0); }
static std::string rom; static void start(void){ if(!E->LoadRom((const uint8_t*)rom.data(),rom.size())){puts("cannot load");exit(1);} input.system[0]=SYSTEM_GAMEPAD; input_init(); io_init(); system_reset(); /* gxtest never connects a pad */ }
static void rbat(unsigned char*o){ for(int i=0;i<32768;i++)o[i]=sram.sram[2*i+1]; }
static void rboot(const unsigned char*b){ if(!b){ gen_reset(0); E->WriteByte(0xA130F1,1); /* RESET while it was writing */ return; } start(); for(int i=0;i<32768;i++){sram.sram[2*i+1]=b[i];sram.sram[2*i]=0xFF;} for(int i=0;i<0x10000;i++)work_ram[i]=rand(); }
int main(int c,char**v){ GX::Emulator e; E=&e; { FILE*f=fopen(v[1],"rb"); if(!f){puts("cannot load");return 1;} fseek(f,0,SEEK_END); rom.resize(ftell(f)); rewind(f); fread(&rom[0],1,rom.size(),f); fclose(f); } start(); auto A=[&](int i){return (uint32_t)strtoul(v[i],0,16);};
 for(int i=2;i<c;i++){ char k=v[i][0];
  if(k=='R'){ E=&e; Robot r={rread,rpress,rfr,1,1,rpic,rwr,rbat,rboot,rpix}; i+=5; { int x=robot_run(&r,v[i-4],v[i-3],v[i-2],atoi(v[i-1]),atoi(v[i]),0); if(i+1>=c||x)return x; continue; } }
  if(k=='W'){ unsigned char b[32768]; rbat(b); FILE*o=fopen(v[++i],"wb"); fwrite(b,1,32768,o); fclose(o); }   /* W FILE, L FILE: the battery RAM saved; the machine started anew with it */
  else if(k=='L'){ unsigned char b[32768]; FILE*o=fopen(v[++i],"rb"); if(!o||fread(b,1,32768,o)!=32768)return 1; fclose(o); rboot(b); }
  else if(k=='f')frames(atoi(v[++i]));
  else if(k=='P'){ int n=atoi(v[++i]); FILE*o=fopen(v[++i],"w"); while(n--){ frames(1); fprintf(o,"%x\n",e.GetPC()); } fclose(o); }
  else if(k=='k'){ GX::Input n; for(char*p=v[++i];*p;p++)switch(*p){case'U':n.up=1;break;case'D':n.down=1;break;case'L':n.left=1;break;case'R':n.right=1;break;case'A':n.a=1;break;case'B':n.b=1;break;case'C':n.c=1;break;case'S':n.start=1;break;}
   int f=atoi(v[++i]); setpad(n); frames(f); n.Clear(); setpad(n); frames(4); }
  else if(k=='h'){ GX::Input n; for(char*p=v[++i];*p;p++)switch(*p){case'U':n.up=1;break;case'D':n.down=1;break;case'A':n.a=1;break;case'S':n.start=1;break;} setpad(n); frames(atoi(v[++i])); }
  else if(k=='s'){ std::string raw; int w=bitmap.viewport.w,h=bitmap.viewport.h; for(int y=0;y<h;y++){ raw+='\0'; uint16_t*r=(uint16_t*)(bitmap.data+(y+bitmap.viewport.y)*bitmap.pitch)+bitmap.viewport.x; for(int x=0;x<w;x++){int p=r[x]; raw+=char((p>>11)*255/31); raw+=char((p>>5&63)*255/63); raw+=char((p&31)*255/31);} } png(v[++i],raw,w,h);}
  else if(k=='u'){ uint32_t a=A(i+1); int val=A(i+2),m=atoi(v[i+3]); i+=3; printf("until: %d\n",[&]{ int n=0; while(n<m&&(e.ReadByte(a)&255)!=val){ frames(1); n++; } return n<m?n:-1; }()); }
  else if(k=='t'){ uint32_t a=A(++i); int n=atoi(v[++i]); uint16_t o=e.ReadWord(a); int fr=0; for(int m=0;m<n&&fr<20000;){ frames(1);fr++; uint16_t w=e.ReadWord(a); if(w!=o){printf("%d ",fr);fr=0;o=w;m++;} } puts(""); }
  else if(k=='d'){ uint32_t a=A(++i); int n=atoi(v[++i]); for(int j=0;j<n;j++)printf("%d ",e.ReadWord(a+2*j)); puts(""); }
  else if(k=='w')printf("%04x\n",e.ReadWord(A(++i))); else if(k=='b')printf("%02x\n",e.ReadByte(A(++i))); else if(k=='l')printf("%08x\n",e.ReadLong(A(++i)));
 } }
