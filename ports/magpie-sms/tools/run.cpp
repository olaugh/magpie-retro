// run ROM [-gg] [-pal] commands: a Master System or Game Gear without a window
//   f N  frames   k KEYS N  hold UDLR12S for N frames, then 4 without   s FILE.png [-x N]  picture, enlarged   b ADDR N  bytes   v  reset, keeping cartridge RAM
//   m MAX FILE  the mailbox at $C000: while byte 0 is 1, its record (length in byte 1, from byte 2) goes to FILE and byte 0 back to 0; 2 ends. Stops after MAX frames
//   t N  speed: frames a second, not drawn
#include "emu.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <chrono>
#include <zlib.h>
static void png(const char*name,const unsigned char*d,int w,int h,int z){ std::string raw; for(int y=0;y<h*z;y++){raw+='\0';for(int x=0;x<w*z;x++)raw.append((const char*)d+(y/z*w+x/z)*3,3);} FILE*o=fopen(name,"wb"); auto be=[](uint32_t x){char b[4]={(char)(x>>24),(char)(x>>16),(char)(x>>8),(char)x};return std::string(b,4);};
 auto ch=[&](std::string q){std::string l=be(q.size()-4)+q+be(crc32(0,(const Bytef*)q.data(),q.size()));fwrite(l.data(),1,l.size(),o);}; fwrite("\x89PNG\r\n\x1a\n",1,8,o); ch("IHDR"+be(w*z)+be(h*z)+std::string("\x08\x02\0\0\0",5)); uLongf n=compressBound(raw.size()); std::string c(n,0); compress((Bytef*)&c[0],&n,(const Bytef*)raw.data(),raw.size()); c.resize(n); ch("IDAT"+c); ch("IEND"); fclose(o); }
int main(int c,char**v){ int i=2,gg=0,pal=0; for(;i<c&&v[i][0]=='-';i++){gg|=!strcmp(v[i],"-gg");pal|=!strcmp(v[i],"-pal");} if(!emu_load(v[1],gg,pal)){puts("cannot load");return 1;}
 for(;i<c;i++)switch(v[i][0]){
  case'f':{int n=atoi(v[++i]);while(n--)emu_frame(!n,0);}break;
  case'k':{int p=0;for(char*s=v[++i];*s;s++){const char*t="UDLR12-S",*q=strchr(t,*s);p|=1<<(q-t);} int n=atoi(v[++i]);while(n--)emu_frame(0,p);for(n=4;n--;)emu_frame(!n,0);}break;
  case's':{static unsigned char q[320*300*3];int h,w=emu_pic(q,&h),z=1;const char*f=v[++i];if(i+2<c&&!strcmp(v[i+1],"-x")){z=atoi(v[i+2]);i+=2;}png(f,q,w,h,z);}break;
  case'b':{unsigned a=strtoul(v[++i],0,16);int n=atoi(v[++i]);while(n--)printf("%02x ",emu_read(a++));puts("");}break;
  case'P':{int n=atoi(v[++i]);while(n--){if(emu_read(0xC000)==1)emu_write(0xC000,0);emu_frame(0,0);printf("%04x ",emu_pc());}puts("");}break;
  case'p':{int n=atoi(v[++i]);while(n--){emu_frame(0,0);printf("%04x ",emu_pc());}puts("");}break;
  case'v':emu_reset();break;
  case'm':{long mx=atol(v[++i]),n=0;FILE*f=fopen(v[++i],"wb");for(;n<mx;n++){int s=emu_read(0xC000);if(s==1){int l=emu_read(0xC001);for(int j=0;j<l;j++)fputc(emu_read(0xC002+j),f);emu_write(0xC000,0);}else if(s==2)break;emu_frame(0,0);}fclose(f);fprintf(stderr,"%s: %ld frames%s\n",emu_name,n,n==mx?", not finished":"");}break;
  case't':{int n=atoi(v[++i]);auto a=std::chrono::steady_clock::now();for(int j=0;j<n;j++)emu_frame(0,0);double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count();printf("%s: %.0f frames a second, %.0f times a console\n",emu_name,n/s,n/s/60);}break; } }
