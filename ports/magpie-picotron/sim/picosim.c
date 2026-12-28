/* picosim: runs Picotron Lua natively under a virtual clock.
   usage: picosim [-d datadir] file.lua [args]  -- see README.md for the measured model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"
#include "lua/lopcodes.h"
extern long long pico_cost, pico_hist[]; extern int pico_w[];
#include "weights.h"
#define FRAME_UNITS 139810.0        /* 2^23/60, measured */
#define OVERHEAD 0.01               /* fraction of a frame the system takes: an exactly full frame overruns */
static double frame_sec=1/62.0;     /* wall time of one frame, measured headless (-f to change) */
static double wall=0, gtime=0; static long long total=0, frames=0, late=0; static const char*dir=".";
static double fps=60;
static void charge(double u){pico_cost+=(long long)(u*2+.5);}
static int l_flip(lua_State*L){ double c=pico_cost/2.0/FRAME_UNITS+OVERHEAD; int fr=(int)floor(c)+1;
 wall+=fr*frame_sec; gtime+=(fr<3?fr:3)/60.0; total+=pico_cost; pico_cost=0; frames+=fr; if(fr>1)late++; fps=60/fr; return 0;}
static double now(void){return wall+pico_cost/2.0/FRAME_UNITS*frame_sec;}
static int l_stat(lua_State*L){int x=luaL_checkinteger(L,1); switch(x){
 case 0:case 3:lua_pushnumber(L,lua_gc(L,LUA_GCCOUNT)*1024.0);break; case 1:lua_pushnumber(L,pico_cost/2.0/FRAME_UNITS);break;
 case 5:lua_pushinteger(L,21);break; case 7:lua_pushnumber(L,fps);break; case 86:lua_pushinteger(L,1800000000LL+(long long)now());break; default:lua_pushnil(L);} return 1;}
static int l_time(lua_State*L){lua_pushnumber(L,gtime);return 1;}
static int l_printh(lua_State*L){size_t n;const char*s=luaL_tolstring(L,1,&n);fwrite(s,1,n,stdout);fputc('\n',stdout);return 0;}
/* Picotron charges 2 units for each block allocated or grown */
static void*alloc(void*u,void*p,size_t o,size_t n){if(!n){free(p);return 0;}if(!p||n>o)pico_cost+=4;return realloc(p,n);}
static int l_exit(lua_State*L){fflush(stdout);exit(0);}
/* sim-only: exact virtual seconds, total units so far, opcode counts */
static int l_simwall(lua_State*L){lua_pushnumber(L,now());return 1;}
static int l_simunits(lua_State*L){lua_pushnumber(L,(total+pico_cost)/2.0);return 1;}
static int l_simhist(lua_State*L){lua_newtable(L);for(int i=0;i<NUM_OPCODES;i++)if(pico_hist[i]){lua_pushinteger(L,pico_hist[i]);lua_rawseti(L,-2,i);}return 1;}
/* userdata: 1d/2d integer and f64 arrays */
typedef struct{int type,w,h,dim;long n;union{uint8_t*b;int16_t*s;int32_t*i;int64_t*l;double*d;}p;}UD;
static const char*const TN[]={"u8","i16","i32","i64","f64",NULL}; static const int TS[]={1,2,4,8,8};
#define UDC(L,i) ((UD*)luaL_checkudata(L,i,"ud"))
static void push(lua_State*L,UD*u,long i){ if(i<0||i>=u->n){lua_pushnil(L);return;} switch(u->type){case 0:lua_pushinteger(L,u->p.b[i]);break;case 1:lua_pushinteger(L,u->p.s[i]);break;case 2:lua_pushinteger(L,u->p.i[i]);break;case 3:lua_pushinteger(L,u->p.l[i]);break;default:lua_pushnumber(L,u->p.d[i]);}}
static void put(lua_State*L,UD*u,long i,int a){ if(i<0||i>=u->n)return; if(u->type==4){u->p.d[i]=lua_tonumber(L,a);return;} lua_Integer v=lua_isinteger(L,a)?lua_tointeger(L,a):(lua_Integer)floor(lua_tonumber(L,a));
 switch(u->type){case 0:u->p.b[i]=v;break;case 1:u->p.s[i]=v;break;case 2:u->p.i[i]=v;break;default:u->p.l[i]=v;}}
static UD*newud(lua_State*L,int t,int w,int h,int dim){long n=(long)w*h;UD*u=lua_newuserdatauv(L,sizeof(UD)+8+n*TS[t],0);u->type=t;u->w=w;u->h=h;u->dim=dim;u->n=n;u->p.b=(uint8_t*)(((uintptr_t)(u+1)+7)&~7UL);memset(u->p.b,0,n*TS[t]);luaL_setmetatable(L,"ud");return u;}
static int l_userdata(lua_State*L){int t=luaL_checkoption(L,1,NULL,TN);int w=luaL_checkinteger(L,2);int d=lua_isnumber(L,3)&&!lua_isstring(L,3)?2:lua_type(L,3)==LUA_TNUMBER?2:1;newud(L,t,w,d==2?lua_tointeger(L,3):1,d);return 1;}
static int ud_index(lua_State*L){UD*u=(UD*)lua_touserdata(L,1);if(lua_isinteger(L,2)){push(L,u,lua_tointeger(L,2));return 1;}luaL_getmetafield(L,1,"m");lua_pushvalue(L,2);lua_rawget(L,-2);return 1;}
static int ud_newindex(lua_State*L){put(L,(UD*)lua_touserdata(L,1),luaL_checkinteger(L,2),3);return 0;}
static int ud_len(lua_State*L){lua_pushinteger(L,((UD*)lua_touserdata(L,1))->n);return 1;}
static int ud_get(lua_State*L){UD*u=UDC(L,1);int a=2;long i=luaL_optinteger(L,a++,0);if(u->dim==2)i+=luaL_optinteger(L,a++,0)*u->w;long n=luaL_optinteger(L,a,lua_gettop(L)==1?u->n:1);luaL_checkstack(L,n,"get");for(long k=0;k<n;k++)push(L,u,i+k);return n;}
static int ud_set(lua_State*L){UD*u=UDC(L,1);int a=2;long i=luaL_checkinteger(L,a++);if(u->dim==2)i+=luaL_checkinteger(L,a++)*u->w;for(;a<=lua_gettop(L);a++)put(L,u,i++,a);return 0;}
static int ud_w(lua_State*L){lua_pushinteger(L,UDC(L,1)->w);return 1;} static int ud_h(lua_State*L){UD*u=UDC(L,1);if(u->dim==1)lua_pushnil(L);else lua_pushinteger(L,u->h);return 1;}
static int l_fetch(lua_State*L){char p[1200];snprintf(p,1200,"%s/%s",dir,luaL_checkstring(L,1));FILE*f=fopen(p,"rb");if(!f)return 0;luaL_Buffer b;luaL_buffinit(L,&b);char t[8192];size_t n;while((n=fread(t,1,8192,f)))luaL_addlstring(&b,t,n);fclose(f);luaL_pushresult(&b);return 1;}
static int l_flr(lua_State*L){lua_pushinteger(L,(lua_Integer)floor(luaL_checknumber(L,1)));return 1;}
static const luaL_Reg G[]={{"flip",l_flip},{"stat",l_stat},{"time",l_time},{"t",l_time},{"printh",l_printh},{"exit",l_exit},{"userdata",l_userdata},{"fetch",l_fetch},{"flr",l_flr},{"sim_wall",l_simwall},{"sim_units",l_simunits},{"sim_hist",l_simhist},{0,0}};
static const luaL_Reg M[]={{"get",ud_get},{"set",ud_set},{"width",ud_w},{"height",ud_h},{0,0}};
int main(int c,char**v){int a=1;const char*only=0;while(a<c&&v[a][0]=='-'){if(v[a][1]=='d')dir=v[a+1];else if(v[a][1]=='f')frame_sec=1/atof(v[a+1]);a+=2;}
 if(a>=c){fprintf(stderr,"usage: picosim [-d datadir] [-f fps] file.lua [args]\n");return 2;}
 lua_State*L=lua_newstate(alloc,0);luaL_openlibs(L);lua_pushglobaltable(L);luaL_setfuncs(L,G,0);
 luaL_newmetatable(L,"ud");lua_pushcfunction(L,ud_index);lua_setfield(L,-2,"__index");lua_pushcfunction(L,ud_newindex);lua_setfield(L,-2,"__newindex");lua_pushcfunction(L,ud_len);lua_setfield(L,-2,"__len");lua_newtable(L);luaL_setfuncs(L,M,0);lua_setfield(L,-2,"m");
 luaL_dostring(L,"max=math.max min=math.min abs=math.abs add=table.insert deli=table.remove ord=string.byte sub=string.sub tostr=tostring");
 memcpy(pico_w,WEIGHTS,sizeof WEIGHTS);
 lua_newtable(L);lua_pushstring(L,v[a]);lua_rawseti(L,-2,0);for(int i=a+1;i<c;i++){lua_pushstring(L,v[i]);lua_rawseti(L,-2,i-a);}lua_setglobal(L,"arg");
 pico_cost=0;if(luaL_dofile(L,v[a])){fprintf(stderr,"*runtime error\n%s\n",lua_tostring(L,-1));return 1;}return 0;}
