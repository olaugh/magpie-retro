/* gbx ROM dmg|cgb [commands]: a Game Boy without a window (SameBoy's core).
   f N frames; k BUTTONS N hold (U D L R A B C=select S) then release; s FILE.ppm; b/w ADDR print; d ADDR N words; u ADDR VAL MAX until a byte equals; t T: emulated milliseconds so far */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gb.h"
#include "robot.h"
#include "gbfast.h"
static GB_gameboy_t gb; static uint32_t px[160*144]; static int vb; static unsigned long fr;
static uint32_t rgb(GB_gameboy_t*g,uint8_t r,uint8_t G,uint8_t b){return r<<16|G<<8|b;}
static void onvb(GB_gameboy_t*g,GB_vblank_type_t t){vb=1;fr++;}
static void lg(GB_gameboy_t*g,const char*s,GB_log_attributes_t a){static int n; if(n++<4)fputs(s,stderr);}
static void frame(void){vb=0; while(!vb)gb_step(&gb); gb_hash(&gb,fr);}
static FILE*pcl; static void pclog(void){ if(pcl)fprintf(pcl,"%x\n",(gb.pc>=0x4000&&gb.pc<0x8000?gb.mbc_rom_bank<<16:0)|gb.pc); }
static void frames(int n){ GB_set_rendering_disabled(&gb,!getenv("DRAW")); for(;n>2;n--){frame();pclog();} GB_set_rendering_disabled(&gb,false); for(;n>0;n--){frame();pclog();} } /* only the last two are drawn */
static uint8_t rd(int a){return GB_safe_read_memory(&gb,a);}
/* $xA000: the cartridge's RAM, bank x */
static int rread(unsigned a){if(a>0xFFFF)return gb.mbc_ram[(a>>16)*0x2000+(a&0x1FFF)]; return a>=0xA000&&a<0xC000?gb.mbc_ram[a-0xA000]:rd(a);} static long rfr(void){return fr;}
static void rpress(int k,int n){ static const int m[8]={GB_KEY_UP,GB_KEY_DOWN,GB_KEY_LEFT,GB_KEY_RIGHT,GB_KEY_B,GB_KEY_SELECT,GB_KEY_A,GB_KEY_START}; for(int i=0;i<8;i++)if(k>>i&1)GB_set_key_state(&gb,m[i],true); frames(n); if(k){for(int i=0;i<8;i++)GB_set_key_state(&gb,m[i],false); frames(n);} }
static void rwr(unsigned a,int v){if(a>=0xA000&&a<0xC000)gb.mbc_ram[a-0xA000]=v;else GB_write_memory(&gb,a,v);}
static void rpic(const char*f){FILE*o=fopen(f,"wb");fprintf(o,"P6 160 144 255\n");for(int j=0;j<160*144;j++){fputc(px[j]>>16,o);fputc(px[j]>>8,o);fputc(px[j],o);}fclose(o);}
/* battery RAM, for robotcut.h. A console has no RESET button: that one is the power off and on again as well */
static void rbat(unsigned char*o){memcpy(o,gb.mbc_ram,32768);}
static void rboot(const unsigned char*b){ GB_reset(&gb); if(b)memcpy(gb.mbc_ram,b,32768); for(unsigned i=0;i<gb.ram_size;i++)gb.ram[i]=rand()>>7; }
static void wr1(GB_gameboy_t*g,unsigned a){ if(robot_wrote)robot_wrote((g->mbc_ram_bank&3)*0x2000+(a&0x1FFF),1,-1); }
static bool wr2(GB_gameboy_t*g,uint16_t a,uint8_t x){ if((a>>13)!=5||!g->mbc_ram_enable)return true; g->mbc_ram[(g->mbc_ram_bank&3)*0x2000+(a&0x1FFF)]=x; wr1(g,a); return false; }
static int rpix(int x,int y){return px[y*160+x]&0xFFFFFF;}
int main(int c,char**v){ int cgb=v[2][0]=='c'; char*bd=getenv("BOOT"); if(getenv("PCLOG"))pcl=fopen(getenv("PCLOG"),"w"); char p[600]; GB_random_seed(1); GB_init(&gb,cgb?GB_MODEL_CGB_E:GB_MODEL_DMG_B); sprintf(p,"%s/%s_boot.bin",bd,cgb?"cgb":"dmg"); if(GB_load_boot_rom(&gb,p)){puts("no boot rom");return 1;} if(GB_load_rom(&gb,v[1])){puts("cannot load");return 1;}
 GB_set_pixels_output(&gb,px); GB_set_rgb_encode_callback(&gb,rgb); GB_set_vblank_callback(&gb,onvb); GB_set_log_callback(&gb,lg); GB_set_color_correction_mode(&gb,GB_COLOR_CORRECTION_DISABLED); GB_set_turbo_mode(&gb,true,true); GB_set_rendering_disabled(&gb,false);
 for(int i=3;i<c;i++)switch(v[i][0]){
  case 'P':{int n=atoi(v[++i]);FILE*o=fopen(v[++i],"w");while(n--){int c=0;while(c<70001)c+=GB_run(&gb);fprintf(o,"%x\n",(gb.pc>=0x4000&&gb.pc<0x8000?gb.mbc_rom_bank<<16:0)|gb.pc);}fclose(o);}break;
  case 'R':{Robot r={rread,rpress,rfr,0,0,rpic,rwr,rbat,rboot,rpix,1}; if(getenv("CUT")||getenv("TEAR")){gb_wrote=wr1;GB_set_write_memory_callback(&gb,wr2);} const char*sy=v[i+1],*lx=v[i+2],*lv=v[i+3]; int n=atoi(v[i+4]),sd=atoi(v[i+5]); i+=5; { /* STACK=ADDR: how near the stack came to the end of the variables there */ int lo=getenv("STACK")?strtol(getenv("STACK"),0,16):0; if(lo)for(int a=lo;a<gb.sp-64;a++)gb.ram[a-0xC000]=0xA5; int rr=robot_run(&r,sy,lx,lv,n,sd,0); if(lo){ int a=lo; while(a<0xE000&&gb.ram[a-0xC000]==0xA5)a++; printf("stack: %d bytes at the most, %d never used\n",0xE000-a,a-lo); } if(i+1>=c||rr)return rr; }}break;
  case 'f':frames(atoi(v[++i]));break;
  case 'k':{char*b=v[++i];int n=atoi(v[++i]);static const char*nm="RLUDABCS";for(char*q=b;*q;q++)GB_set_key_state(&gb,strchr(nm,*q)-nm,true);while(n--)frame();for(char*q=b;*q;q++)GB_set_key_state(&gb,strchr(nm,*q)-nm,false);for(n=4;n--;)frame();}break;
  case 's':{FILE*o=fopen(v[++i],"wb");fprintf(o,"P6 160 144 255\n");for(int j=0;j<160*144;j++){fputc(px[j]>>16,o);fputc(px[j]>>8,o);fputc(px[j],o);}fclose(o);}break;
  case 'D':{int n=atoi(v[++i]);FILE*o=fopen(v[++i],"w");unsigned long long c=0;while(n--){gb_step(&gb);c=ncyc;fprintf(o,"%llu %04x %04x %04x %04x %04x %04x ly%d st%d,%d div%04x stat%02x if%02x\n",c,gb.pc,gb.af,gb.bc,gb.de,gb.hl,gb.sp,gb.current_line,gb.display_state,gb.display_cycles,gb.div_counter,gb.io_registers[GB_IO_STAT],gb.io_registers[GB_IO_IF]);}fclose(o);}break;
  case 'z':GB_reset(&gb);break;
  case 'W':{FILE*o=fopen(v[++i],"wb");fwrite(gb.mbc_ram,1,32768,o);fclose(o);}break; case 'L':{unsigned char b[32768];FILE*o=fopen(v[++i],"rb");if(!o||fread(b,1,32768,o)!=32768)return 1;fclose(o);rboot(b);}break; /* W FILE, L FILE: the battery RAM saved; the machine started anew with it */
  case 'b':printf("%02x\n",rread(strtol(v[++i],0,16)));break;
  case 'w':{int a=strtol(v[++i],0,16);printf("%04x\n",rd(a)|rd(a+1)<<8);}break;
  case 'd':{int a=strtol(v[++i],0,16),n=atoi(v[++i]);while(n--){printf("%d ",rd(a)|rd(a+1)<<8);a+=2;}puts("");}break;
  case 'u':{int a=strtol(v[++i],0,16),x=strtol(v[++i],0,16),m=atoi(v[++i]),n=0;while(rd(a)!=x&&n<m){frame();n++;}printf("until: %d\n",n);}break; }
 if(getenv("STAT"))fprintf(stderr,"%llu fast, %llu slow\n",nfast,nslow); return 0; }
