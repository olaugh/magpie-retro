// gx: like px, with Geargrafx's core
#include "geargrafx.h"
#include <chrono>
#include <map>
#include <vector>
#include <string>
#include <cstdio>
#include <unistd.h>
using namespace std; bool g_mcp_stdio_mode=false; static void pump(void){}
int main(int c,char**v){ map<int,int> ev; const char*out=0,*vr=0,*ra=0,*br=0,*bi=0; bool cd=false; int N=atoi(v[2]); for(int i=3;i<c;i++){ int a,b; string s=v[i]; if(sscanf(v[i],"%d:%d",&a,&b)==2)ev[a]=b; else if(s=="-cd")cd=true; else if(s=="-v")vr=v[++i]; else if(s=="-r")ra=v[++i]; else if(s=="-b")br=v[++i]; else if(s=="-B")bi=v[++i]; else if(s=="-o")out=v[++i]; }
 GeargrafxCore*g=new GeargrafxCore(); g->Init(pump); g->GetMedia()->ForceBackupRAM(cd); if(!g->LoadMedia(v[1])){puts("cannot load");return 1;} if(bi){FILE*f=fopen(bi,"rb"); fread(g->GetMemory()->GetBackupRAM(),1,2048,f); fclose(f);} vector<u8> fb(2048*512*4); vector<s16> sb(1<<16); int sn,pad=0; auto t0=chrono::steady_clock::now();
 for(int f=1;f<N;f++){ if(ev.count(f)){ int n=ev[f]; for(int b=1;b<256;b*=2){ if((n&b)&&!(pad&b))g->KeyPressed(GG_CONTROLLER_1,(GG_Keys)b); if(!(n&b)&&(pad&b))g->KeyReleased(GG_CONTROLLER_1,(GG_Keys)b); } pad=n; } g->RunToVBlank(fb.data(),sb.data(),&sn); } double dt=chrono::duration<double>(chrono::steady_clock::now()-t0).count(); printf("geargrafx: %d frames in %.2f s (%.0f a second)\n",N,dt,N/dt);
 if(vr){FILE*f=fopen(vr,"wb"); fwrite(g->GetHuC6270_1()->GetVRAM(),2,32768,f); fclose(f);} if(ra){FILE*f=fopen(ra,"wb"); fwrite(g->GetMemory()->GetWorkingRAM(),1,8192,f); fclose(f);} if(br){FILE*f=fopen(br,"wb"); fwrite(g->GetMemory()->GetBackupRAM(),1,2048,f); fclose(f);}
 GG_Runtime_Info r; g->GetRuntimeInfo(r); printf("%d x %d, pixel aspect %.3f, fps %.3f\n",r.screen_width,r.screen_height,r.pixel_aspect_ratio,r.fps); if(out){ FILE*f=fopen(out,"wb"); fprintf(f,"P6\n%d %d\n255\n",r.screen_width,r.screen_height); for(int i=0;i<r.screen_width*r.screen_height;i++)fwrite(&fb[i*4],1,3,f); fclose(f);} fflush(stdout); _exit(0); }
