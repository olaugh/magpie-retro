// mkleaves68 FULL.gen.lvs OUT.lv4: the leaves of 1 to 4 tiles as they are, and weights for those of 5 and 6 on the sums over their parts of 1, 2, 3 and 4 tiles: least squares, by how
// often a leave is drawn from a full bag. The six are fitted to what the consoles give them (w6 in common/engine.c). After magpie-dos/pc5150/host/mkleaves.cpp, kind w4
//   file, big endian words: for five and then for six a constant and four weights, 256ths; then the 31464 values, eighths of a point
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <vector>
#include <functional>
#include <array>
using namespace std;
static long C(int n,int k){ if(k<0||n<k)return 0; long r=1; for(int i=0;i<k;i++)r=r*(n-i)/(i+1); return r; }
static const int dist[27]={2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; static long off[7]={0,0,27,405,4059,31464,201375};
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); if(!f){perror(v[1]);return 1;} vector<double> T(201375); for(auto&x:T){int a=getc(f),b=getc(f); x=(int16_t)(a<<8|b);} fclose(f); f=fopen(v[2],"wb"); auto w16=[&](int x){fputc(x>>8&255,f);fputc(x&255,f);};
 static const double w6[6]={-24,-5,-90,159,-207,239}; for(int n=5;n<7;n++){ double M[5][6]={}; vector<array<double,7>> R; int s[6]; double e=0,W=0;
  function<void(int,int)> go=[&](int k,int from){ if(k<n){ for(int z=from;z<27;z++){s[k]=z;go(k+1,z);} return; } double w=1; int m[27]={0}; for(int i=0;i<n;i++)m[s[i]]++; for(int i=0;i<27;i++)if(m[i])w*=C(dist[i],m[i]); if(!w)return; double q[6]={1,0,0,0,0,0},y;
    for(int b=1;b<1<<n;b++){ int k=0; long x=0; for(int i=0;i<n;i++)if(b>>i&1){x+=C(s[i]+k,k+1);k++;} if(k<6&&(k<n||n==5))q[k]+=T[off[k]+x]; } if(n==5)y=q[5]; else { y=w6[0]; for(int j=1;j<6;j++)y+=w6[j]*q[j]; y=floor(y/256); }
    for(int a=0;a<5;a++){ for(int b=0;b<5;b++)M[a][b]+=w*q[a]*q[b]; M[a][5]+=w*q[a]*y; } R.push_back({q[0],q[1],q[2],q[3],q[4],y,w}); }; go(0,0);
  for(int a=0;a<5;a++){ double d=M[a][a]; for(double&x:M[a])x/=d; for(int b=0;b<5;b++)if(b!=a){double g=M[b][a]; for(int z=0;z<6;z++)M[b][z]-=g*M[a][z];} } int w[5]; for(int a=0;a<5;a++)w16(w[a]=lround(M[a][5]*256)); for(auto&r:R){ double p=0; for(int a=0;a<5;a++)p+=w[a]*r[a]; p=floor(p/256)-r[5]; e+=r[6]*p*p; W+=r[6]; } printf("%d tiles: weights %d %d %d %d %d, %.2f points off (rms)\n",n,w[0],w[1],w[2],w[3],w[4],sqrt(e/W)/8); }
 for(int i=0;i<31464;i++)w16((int)T[i]); printf("%s: %ld bytes\n",v[2],ftell(f)); fclose(f); }
