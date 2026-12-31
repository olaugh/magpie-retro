/* p8sim: runs a real PICO-8 cartridge natively, on PICO-8's own clock. See README.md for the measured costs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <map>
#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"
#include "lua/lobject.h"
#include "lua/lstate.h"
#include "lua/lgc.h"
#include "lua/lfunc.h"
extern "C++" { extern long long p8_cost; uint8_t p8_ram[65536]; }
extern int luaO_str2d(const char*,size_t,fix32*);
#define FRAME 279620.27                /* cycles in one frame at 30 a second */
#define NUM(i) luaL_checknumber(L,i)
#define OPT(i,d) luaL_optnumber(L,i,d)
#define INT(i) ((int)NUM(i))
#define F(n) static int l_##n(lua_State*L)
static long long total=0,frames=0,late=0; static std::string dir,cartname; static std::map<std::string,std::vector<uint8_t>> carts; static double sec0=0; static int keys=0;
static void pushn(lua_State*L,fix32 n){lua_pushnumber(L,n);}
/* random numbers, as PICO-8 makes them */
static uint32_t rh,rl; static uint32_t rnext(){rh=(rh<<16|rh>>16)+rl; rl+=rh; return rh;}
static void seed(uint32_t s){ if(!s){rh=0x60009755;s=0xdeadbeef;}else rh=s^0xbead29ba; rl=s; for(int i=0;i<32;i++)rnext(); }
F(srand){seed(OPT(1,0).b&0x7fffffff);return 0;}
F(rnd){p8_cost+=8; if(lua_istable(L,1)){int n=lua_rawlen(L,1);if(!n)return 0;uint32_t r=(rnext()>>8)%n;lua_rawgeti(L,1,r+1);return 1;} uint32_t m=OPT(1,1).b,r=rnext(); pushn(L,m?fix32::raw(r%m):0);return 1;}
/* tables */
static void mv(int s){p8_cost+=2*(s>1?s:1);}
F(add){if(!lua_istable(L,1))return 0;int n=lua_rawlen(L,1); if(lua_gettop(L)<3||lua_isnil(L,3)){lua_pushvalue(L,2);lua_rawseti(L,1,n+1);}else{int p=INT(3);if(p<1)p=1;if(p>n+1)p=n+1;mv(n+1-p);for(int i=n;i>=p;i--){lua_rawgeti(L,1,i);lua_rawseti(L,1,i+1);}lua_pushvalue(L,2);lua_rawseti(L,1,p);} lua_pushvalue(L,2);return 1;}
F(deli){if(!lua_istable(L,1))return 0;int n=lua_rawlen(L,1),p=lua_gettop(L)<2||lua_isnil(L,2)?n:INT(2); if(p<1||p>n){p8_cost+=2;return 0;} mv(n-p); lua_rawgeti(L,1,p); for(int i=p;i<n;i++){lua_rawgeti(L,1,i+1);lua_rawseti(L,1,i);}lua_pushnil(L);lua_rawseti(L,1,n);return 1;}
F(del){if(!lua_istable(L,1))return 0;int n=lua_rawlen(L,1);mv(n);for(int i=1;i<=n;i++){lua_rawgeti(L,1,i);if(lua_compare(L,-1,2,LUA_OPEQ)){for(;i<n;i++){lua_rawgeti(L,1,i+1);lua_rawseti(L,1,i);}lua_pushnil(L);lua_rawseti(L,1,n);return 1;}lua_pop(L,1);}return 0;}
F(count){if(!lua_istable(L,1)){lua_pushinteger(L,0);return 1;}int n=lua_rawlen(L,1),k=0;if(lua_gettop(L)<2){p8_cost+=2;k=n;}else{mv(n);for(int i=1;i<=n;i++){lua_rawgeti(L,1,i);k+=lua_compare(L,-1,2,LUA_OPEQ);lua_pop(L,1);}}lua_pushinteger(L,k);return 1;}
/* all(): dear to start, but it gives back 2 cycles for each of the first 16 items */
static int allnext(lua_State*L){int i=lua_tointeger(L,lua_upvalueindex(2));lua_settop(L,0);lua_pushvalue(L,lua_upvalueindex(1));if(!lua_istable(L,1)){return 0;}
 if(i>0){lua_rawgeti(L,1,i);if(lua_rawequal(L,-1,lua_upvalueindex(3)))i++;lua_pop(L,1);}else i=1; int n=lua_rawlen(L,1); lua_pushnil(L); while(i<=n){lua_pop(L,1);lua_rawgeti(L,1,i);if(!lua_isnil(L,-1))break;i++;} lua_pushinteger(L,i);lua_replace(L,lua_upvalueindex(2)); if(i>n){lua_pop(L,1);lua_pushnil(L);if(n)p8_cost+=8;} lua_pushvalue(L,-1);lua_replace(L,lua_upvalueindex(3));return 1;}
F(all){int n=lua_istable(L,1)?lua_rawlen(L,1):0;p8_cost+=n?19-2*(n<16?n:16):12;lua_settop(L,1);lua_pushinteger(L,0);lua_pushnil(L);lua_pushcclosure(L,allnext,3);return 1;}
static int cost9(lua_State*L){p8_cost+=9;if(lua_isnoneornil(L,1)){lua_settop(L,0);lua_newtable(L);}lua_pushvalue(L,lua_upvalueindex(1));lua_insert(L,1);lua_call(L,lua_gettop(L)-1,3);return 3;}
F(unpack){int a=lua_gettop(L)<2||lua_isnil(L,2)?1:INT(2),b=lua_gettop(L)<3||lua_isnil(L,3)?(int)lua_rawlen(L,1):INT(3),n=b-a+1;if(n<1)return 0;p8_cost+=4*n;luaL_checkstack(L,n,"");for(;a<=b;a++)lua_rawgeti(L,1,a);return n;}
static void part(lua_State*L,const char*s,size_t n,bool c,int i){fix32 v;std::string t(s,n);if(c&&n&&luaO_str2d(t.c_str(),n,&v))pushn(L,v);else lua_pushlstring(L,s,n);lua_rawseti(L,-2,i);}
F(split){size_t n;const char*s=lua_tolstring(L,1,&n);if(!s)return 0;p8_cost+=n?2*n:2;const char*d=lua_isnoneornil(L,2)?",":lua_tostring(L,2);bool c=lua_isnoneornil(L,3)||lua_toboolean(L,3);lua_newtable(L);
 int k=0;size_t a=0;if(lua_isnumber(L,2)&&!lua_isstring(L,2)){return 1;}if(!*d){for(size_t i=0;i<n;i++)part(L,s+i,1,c,++k);return 1;}for(size_t i=0;i<=n;i++)if(i==n||s[i]==*d){part(L,s+a,i-a,c,++k);a=i+1;}return 1;}
/* numbers */
F(min){fix32 a=OPT(1,0),b=OPT(2,0);pushn(L,a<b?a:b);return 1;} F(max){fix32 a=OPT(1,0),b=OPT(2,0);pushn(L,a>b?a:b);return 1;}
F(mid){fix32 a=OPT(1,0),b=OPT(2,0),c=OPT(3,0);if(a>b){fix32 t=a;a=b;b=t;}pushn(L,c<a?a:c>b?b:c);return 1;}
F(flr){p8_cost-=1;pushn(L,fix32::raw(OPT(1,0).b&~0xffff));return 1;} F(ceil){p8_cost-=1;pushn(L,fix32::raw(((int64_t)OPT(1,0).b+0xffff)&~0xffff));return 1;}
F(abs){fix32 a=OPT(1,0);pushn(L,a<0?a.b==INT32_MIN?fix32::raw(0x7fffffff):-a:a);return 1;} F(sgn){pushn(L,OPT(1,0)<0?-1:1);return 1;}
F(sqrt){p8_cost+=28;pushn(L,sqrt((double)OPT(1,0)));return 1;}
/* strings */
F(tostr){p8_cost+=40;if(!lua_gettop(L)){lua_pushstring(L,"");return 1;}if(lua_isnumber(L,1)&&lua_type(L,1)==LUA_TNUMBER&&lua_gettop(L)>1&&lua_toboolean(L,2)){char s[32];int f=lua_isnumber(L,2)?lua_tointeger(L,2):1;uint32_t b=NUM(1).b;if(f&2)sprintf(s,f&1?"0x%x":"%d",b);else sprintf(s,"0x%04x.%04x",b>>16,b&0xffff);lua_pushstring(L,s);return 1;}if(lua_isnil(L,1)){lua_pushstring(L,"[nil]");return 1;}luaL_tolstring(L,1,0);return 1;}
F(tonum){size_t n;const char*s=lua_tolstring(L,1,&n);if(!s)return 0;p8_cost+=2*n;fix32 v;if(lua_type(L,1)==LUA_TNUMBER)lua_pushvalue(L,1);else if(luaO_str2d(s,n,&v))pushn(L,v);else return 0;return 1;}
F(chr){int n=lua_gettop(L);std::string s;for(int i=1;i<=n;i++)s+=(char)INT(i);p8_cost+=2*n;lua_pushlstring(L,s.data(),n);return 1;}
F(ord){size_t n;const char*s=lua_tolstring(L,1,&n);int p=(int)OPT(2,1),c=(int)OPT(3,1);p8_cost+=2*c;if(!s)return 0;for(int i=0;i<c;i++){int q=p<0?(int)n+p+1:p;if(q+i<1||q+i>(int)n)lua_pushnil(L);else lua_pushinteger(L,(unsigned char)s[q+i-1]);}return c;}
F(sub){size_t n;const char*s=luaL_tolstring(L,1,&n);int a=(int)OPT(2,1),b=(int)OPT(3,-1);if(a<0)a+=n+1;if(b<0)b+=n+1;if(a<1)a=1;if(b>(int)n)b=n;int k=b-a+1;if(k<0)k=0;p8_cost+=k<2?2:k/2*2;lua_pushlstring(L,s+a-1,k);return 1;}
/* memory */
static fix32 pk(uint32_t a,int n){int32_t v=0;for(int i=0;i<n;i++)v|=(uint32_t)p8_ram[(a+i)&0xffff]<<(i*8);return fix32::raw(n==1?(int64_t)v<<16:n==2?(int64_t)v<<16:v);}
static int peekn(lua_State*L,int w){int a=(int)OPT(1,0),n=(int)OPT(2,1);if(n>2)p8_cost+=2*(n-2);for(int i=0;i<n;i++)pushn(L,pk(a+i*w,w));return n;}
static int poken(lua_State*L,int w){int a=INT(1),n=lua_gettop(L);if(n>3)p8_cost+=2*(n-3);for(int i=2;i<=n;i++){uint32_t v=OPT(i,0).b;if(w<4)v>>=16;for(int j=0;j<w;j++)p8_ram[(a+(i-2)*w+j)&0xffff]=v>>(8*j);}return 0;}
F(peek){return peekn(L,1);}F(peek2){return peekn(L,2);}F(peek4){return peekn(L,4);}F(poke){return poken(L,1);}F(poke2){return poken(L,2);}F(poke4){return poken(L,4);}
F(memcpy){int d=INT(1)&0xffff,s=INT(2)&0xffff,n=(uint16_t)INT(3);p8_cost+=(n+3)/4*2;if(d+n<=65536&&s+n<=65536)memmove(p8_ram+d,p8_ram+s,n);return 0;}
F(memset){int d=INT(1)&0xffff,n=(uint16_t)INT(3);p8_cost+=(n+3)/4*2;if(d+n<=65536)memset(p8_ram+d,INT(2),n);return 0;}
static std::string slurp(const std::string&f){std::string s;FILE*h=fopen(f.c_str(),"rb");if(!h){fprintf(stderr,"no file %s\n",f.c_str());exit(1);}char b[65536];size_t n;while((n=fread(b,1,65536,h)))s.append(b,n);fclose(h);return s;}
static int hx(char c){return c<='9'?c-'0':(c|32)-'a'+10;}
static std::vector<uint8_t> rom(const std::string&t){std::vector<uint8_t> r(0x4300);std::string sec;size_t p=0,row=0;while(p<t.size()){size_t e=t.find('\n',p);if(e==std::string::npos)e=t.size();std::string l=t.substr(p,e-p);p=e+1;if(l.size()>4&&l[0]=='_'&&l[1]=='_'){sec=l;row=0;continue;}
  auto B=[&](size_t i){return hx(l[i])<<4|hx(l[i+1]);};
  if(sec=="__gfx__"&&row<128)for(int i=0;i<64&&i*2+1<(int)l.size();i++)r[row*64+i]=hx(l[i*2])|hx(l[i*2+1])<<4;
  else if((sec=="__gff__"&&row<2)||(sec=="__map__"&&row<32))for(int i=0;i<128&&i*2+1<(int)l.size();i++)r[(sec[2]=='g'?0x3000:0x2000)+row*128+i]=B(i*2);
  else if(sec=="__sfx__"&&row<64&&l.size()>=168){int a=0x3200+row*68;for(int i=0;i<4;i++)r[a+64+i]=B(i*2);for(int j=0;j<32;j++){int k=8+j*5,w=hx(l[k+2]),v=B(k)|(w&7)<<6|hx(l[k+3])<<9|hx(l[k+4])<<12|(w>>3)<<15;r[a+j*2]=v;r[a+j*2+1]=v>>8;}}
  else if(sec=="__music__"&&row<64&&l.size()>=11){int f=B(0);for(int i=0;i<4;i++)r[0x3100+row*4+i]=B(3+i*2)|((f>>i&1)<<7);}
  row++;}return r;}
F(reload){int d=(int)OPT(1,0)&0xffff,s=(int)OPT(2,0),n=lua_gettop(L)<3?0x4300:INT(3);std::string f=lua_gettop(L)>3?lua_tostring(L,4):cartname;if(!carts.count(f))carts[f]=rom(slurp(dir+f));if(s+n>0x4300)n=0x4300-s;memcpy(p8_ram+d,carts[f].data()+s,n);return 0;}
/* screen: only the cycles and the text cursor */
static int area(lua_State*L,int&w,int&h){int x0=INT(1),y0=INT(2),x1=INT(3),y1=INT(4);if(x0>x1)std::swap(x0,x1);if(y0>y1)std::swap(y0,y1);if(x0<0)x0=0;if(y0<0)y0=0;if(x1>127)x1=127;if(y1>127)y1=127;w=x1-x0+1;h=y1-y0+1;return w>0&&h>0;}
static void px(int n){n=n/16*2;p8_cost+=n<2?2:n;}
F(rectfill){int w,h;if(area(L,w,h))px(w*h);return 0;} F(rect){int w,h;if(area(L,w,h))px(w<2||h<2?w*h:2*(w+h)-4);return 0;} F(line){int w,h;if(area(L,w,h))px(w>h?w:h);return 0;}
F(cls){p8_cost+=2048;return 0;} F(nop){return 0;} static int curx;
F(print){p8_cost+=76;size_t n;const char*s=luaL_tolstring(L,1,&n);int x=lua_gettop(L)>3?INT(2):curx,x0=x;bool cus=false;for(size_t i=0;i<n;i++){unsigned char c=s[i];if(c==14||c==15){cus=c==14;p8_cost+=2;}else if(c==6){int k=s[i+1]=='j'||s[i+1]=='x'?s[i+1]=='j'?3:2:2;i+=k;p8_cost+=8;}else if(c==5){i+=2;p8_cost+=6;}else if(c==12){i++;p8_cost+=4;}else if(c=='\n')x=x0;else if(c<16)p8_cost+=2;
  else if(cus){int w=p8_ram[c>127?0x5601:0x5600]+(((p8_ram[0x5600+c/2]>>(c&1?4:0))&7)^4)-4;x+=w;p8_cost+=8*w+10;}else{if(c>=0xe2){i+=2;x+=8;p8_cost+=72;while(i+1<n&&(unsigned char)s[i+1]==0xef)i+=3;}else{x+=4;p8_cost+=36;}}}
 curx=x;lua_pushinteger(L,x);return 1;}
/* memory in use, after a collection, in the sizes PICO-8 counts */
static double memuse(lua_State*L){lua_gc(L,LUA_GCCOLLECT,0);global_State*g=G(L);double m=4.0*g->strt.size;
 for(int i=0;i<g->strt.size;i++)for(GCObject*o=g->strt.hash[i];o;o=gch(o)->next)m+=17+gco2ts(o)->len;
 for(GCObject*o=g->allgc;o;o=gch(o)->next)switch(gch(o)->tt&0x3f){
  case LUA_TTABLE:{Table*t=gco2t(o);m+=32+8.0*t->sizearray+(t->lsizenode||t->node->i_val.tt_||t->node->i_key.nk.tt_?20.0*(1<<t->lsizenode):0);break;}
  case LUA_TSHRSTR:case LUA_TLNGSTR:m+=17+gco2ts(o)->len;break; case LUA_TLCL:m+=16+4*gco2lcl(o)->nupvalues;break; case LUA_TCCL:m+=16+8*gco2ccl(o)->nupvalues;break; case LUA_TUPVAL:m+=32;break;
  case LUA_TTHREAD:{lua_State*t=gco2th(o);m+=32+8*t->stacksize;for(CallInfo*c=t->base_ci.next;c;c=c->next)m+=40;break;}
  case LUA_TPROTO:{Proto*p=gco2p(o);m+=76+4*p->sizecode+4*p->sizep+8*p->sizek+4*p->sizelineinfo+12*p->sizelocvars+8*p->sizeupvalues;break;}}
 return m/1024+67.8;} /* 67.8 KB: PICO-8's own share, the same in five whole games */
/* MEM=n: looks at the memory every n instructions, also in the middle of a frame, and keeps the highest */
static double mpeak=0; static std::string mwhere; static bool mbusy=false;
static void memhook(lua_State*L,lua_Debug*){if(mbusy)return;mbusy=true;long long c=p8_cost;double m=memuse(L);if(m>mpeak){mpeak=m;luaL_traceback(L,L,0,0);mwhere=lua_tostring(L,-1);lua_pop(L,1);}p8_cost=c;mbusy=false;}
static void memend(){if(mpeak)printf("highest %.0f KB\n%s\n",mpeak,getenv("WHERE")?mwhere.c_str():"");}
static int l_sim_peak(lua_State*L){lua_pushnumber(L,fix32(mpeak));mpeak=0;return 1;}
/* machine */
static double now(){return frames/30.0;}
F(stat){p8_cost+=32;int x=INT(1);switch(x){case 0:pushn(L,memuse(L));break;case 1:pushn(L,(p8_cost-32)/FRAME);break;case 7:lua_pushinteger(L,30);break;case 31:lua_pushstring(L,"");break;case 28:case 30:lua_pushboolean(L,0);break;case 95:lua_pushinteger(L,(int)(now()+sec0)%60);break;default:lua_pushinteger(L,0);}return 1;}
F(flip){int f=(int)ceil(p8_cost/FRAME);if(f<1)f=1;if(f>1)late+=f-1;frames+=f;total+=p8_cost;p8_cost=0;return 0;}
F(btnp){if(!lua_gettop(L)){lua_pushinteger(L,keys);return 1;}p8_cost+=8;lua_pushboolean(L,keys>>INT(1)&1);return 1;}
F(printh){size_t n;const char*s=luaL_tolstring(L,1,&n);fwrite(s,1,n,stdout);fputc('\n',stdout);fflush(stdout);if(n==4&&!memcmp(s,"DONE",4))exit(0);return 0;}
F(dget){lua_pushinteger(L,0);return 1;}
F(resume){p8_cost+=38;lua_pushvalue(L,lua_upvalueindex(1));lua_insert(L,1);lua_call(L,lua_gettop(L)-1,LUA_MULTRET);return lua_gettop(L);}
/* only here: seconds on the clock, cycles so far, millions of cycles, quit, keys, read a file */
F(sim_time){pushn(L,now());return 1;} F(sim_cost){pushn(L,(total+p8_cost)/FRAME);return 1;} F(sim_late){lua_pushinteger(L,late);return 1;} F(sim_exit){fflush(stdout);exit(0);} F(sim_keys){keys=INT(1);return 0;}
F(sim_read){std::string s=slurp(lua_tostring(L,1));lua_pushlstring(L,s.data(),s.size());return 1;}
F(sim_free){long long c=p8_cost;int n=lua_gettop(L)-1;lua_call(L,n,LUA_MULTRET);p8_cost=c;return lua_gettop(L);} /* runs f(...) without charging it */
F(sim_wait){fix32 a=NUM(1);frames+=(long long)((double)a*30);return 0;}
static int msgh(lua_State*L){luaL_traceback(L,L,lua_tostring(L,1),1);return 1;}
static void*alloc(void*u,void*p,size_t o,size_t n){if(!n){free(p);return 0;}return realloc(p,n);}
int main(int c,char**v){if(c<2){fprintf(stderr,"usage: p8sim cart.p8 [driver.lua args]\n");return 2;}
 std::string f=v[1];size_t q=f.rfind('/');dir=q==std::string::npos?"":f.substr(0,q+1);cartname=f.substr(dir.size());std::string t=slurp(f);carts[cartname]=rom(t);memcpy(p8_ram,carts[cartname].data(),0x4300);
 size_t a=t.find("__lua__\n")+8,b=t.find("\n__gfx__");std::string code=t.substr(a,b==std::string::npos?b:b-a+1);if(getenv("SEC0"))sec0=atof(getenv("SEC0"));
 lua_State*L=lua_newstate(alloc,0);luaL_openlibs(L);lua_gc(L,LUA_GCSETPAUSE,400);
#define R(n) lua_pushcfunction(L,l_##n);lua_setglobal(L,#n);
 R(srand)R(rnd)R(add)R(deli)R(del)R(count)R(all)R(unpack)R(split)R(min)R(max)R(mid)R(flr)R(ceil)R(abs)R(sgn)R(sqrt)R(tostr)R(tonum)R(chr)R(ord)R(sub)R(peek)R(peek2)R(peek4)R(poke)R(poke2)R(poke4)R(memcpy)R(memset)R(reload)R(rectfill)R(rect)R(line)R(cls)R(print)R(stat)R(flip)R(btnp)R(printh)R(dget)R(sim_time)R(sim_cost)R(sim_late)R(sim_exit)R(sim_keys)R(sim_read)R(sim_free)R(sim_wait)R(sim_peak)
 for(const char*n:{"pal","cartdata","dset","pset","menuitem","palt","extcmd","camera","clip","cursor","color","fillp"}){lua_pushcfunction(L,l_nop);lua_setglobal(L,n);}
 for(const char*n:{"pairs","ipairs"}){lua_getglobal(L,n);lua_pushcclosure(L,cost9,1);lua_setglobal(L,n);}
 lua_getglobal(L,"coroutine");lua_getfield(L,-1,"create");lua_setglobal(L,"cocreate");lua_getfield(L,-1,"status");lua_setglobal(L,"costatus");lua_getfield(L,-1,"yield");lua_setglobal(L,"yield");lua_getfield(L,-1,"resume");lua_pushcclosure(L,l_resume,1);lua_setglobal(L,"coresume");lua_settop(L,0);
 if(getenv("MEM"))lua_sethook(L,memhook,LUA_MASKCOUNT,atoi(getenv("MEM")));atexit(memend);seed(1);lua_newtable(L);for(int i=3;i<c;i++){lua_pushstring(L,v[i]);lua_rawseti(L,-2,i-2);}lua_setglobal(L,"arg");
 auto run=[&](const std::string&s,const char*n){lua_settop(L,0);lua_pushcfunction(L,msgh);if(luaL_loadbuffer(L,s.data(),s.size(),n)||lua_pcall(L,0,0,1)){fflush(stdout);fprintf(stderr,"%s\n",lua_tostring(L,-1));exit(1);}};
 run("function foreach(t,f) for e in all(t) do f(e) end end","=p8");p8_cost=0;run(code,"=cart");
 if(c>2)run(slurp(v[2]),"=driver");else{lua_getglobal(L,"_draw");if(!lua_isnil(L,-1))run("if(_init)_init()\nwhile true do _update() _draw() flip() end","=loop");}
 return 0;}
