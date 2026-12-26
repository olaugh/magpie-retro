// mkleaves FULL.lvs KIND OUT.lvs: a full-size table (big endian, 1 to 5 tiles) as each small table would give it, and six-tile values for the host to look up (OUT.six)
//  KIND: exact   as it is, the six by the consoles' weights
//        sN      exact up to N tiles; above, for each size its own table of values for single tiles, pairs (and triples when N=3t), fitted by least squares
//        w4, w3  exact up to 4 (3); above, weights on the sums over subsets of each size, as the consoles do for six
//  then :S:M     S eighths a step, at most M values a byte can hold (0: 16 bits);   :S:0:R:B  five tiles: the fit and a remainder of B bits, R eighths a step
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <array>
using namespace std; typedef vector<int> V;
static long C(int n,int k){ if(k<0||n<k)return 0; long r=1; for(int i=0;i<k;i++)r=r*(n-i)/(i+1); return r; }
static const int dist[27]={2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; static long off[8]={0,0,27,405,4059,31464,201375};
static long rk(const int*s,int n){ long x=0; for(int i=0;i<n;i++)x+=C(s[i]+i,i+1); return x; }
struct S{ array<int,6> t; double w; };
static vector<S> all(int n){ vector<S> r(C(27+n-1,n)); int s[6]={0}; function<void(int,int)> go=[&](int k,int from){ if(k==n){ double w=1; int c[27]={0}; for(int i=0;i<n;i++)c[s[i]]++; for(int i=0;i<27;i++)if(c[i])w*=C(dist[i],c[i]); S q; q.t.fill(0); for(int i=0;i<n;i++)q.t[i]=s[i]; q.w=w; r[rk(s,n)]=q; return; } for(s[k]=from;s[k]<27;s[k]++){int z=s[k]; go(k+1,z); s[k]=z;} }; go(0,0); return r; }
static void subs(int n,int k,vector<V>&o){ for(int m=0;m<1<<n;m++)if(__builtin_popcount(m)==k){V v; for(int i=0;i<n;i++)if(m>>i&1)v.push_back(i); o.push_back(v);} }
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); vector<double> T(201375); for(auto&x:T){int a=getc(f),b=getc(f); x=(int16_t)(a<<8|b);} fclose(f); string k=v[2]; double step=0,mxv=0,rs=0; int rb=0; sscanf(k.c_str()+min(k.size(),k.find(':')==string::npos?k.size():k.find(':')),":%lf:%lf:%lf:%d",&step,&mxv,&rs,&rb); string kind=k.substr(0,k.find(':'));
 static const double w6[6]={-24,-5,-90,159,-207,239}; vector<S> A[7]; for(int n=2;n<7;n++)A[n]=all(n); vector<double> six(A[6].size()); vector<vector<V>> sb[7]; for(int n=2;n<7;n++){sb[n].resize(6); for(int j=1;j<n;j++)subs(n,j,sb[n][j]);}
 auto sum=[&](const S&s,int n,int j){ double z=0; for(auto&q:sb[n][j]){int t[6]; for(size_t i=0;i<q.size();i++)t[i]=s.t[q[i]]; z+=T[off[j]+rk(t,j)];} return z; };
 for(size_t i=0;i<six.size();i++){ double q=w6[0]; for(int j=1;j<6;j++)q+=w6[j]*sum(A[6][i],6,j); six[i]=floor(q/256); }
 vector<double> O=T,osix=six; int ex= kind=="exact"?5:kind[1]-'0'; bool trip=kind.size()>2; size_t bytes= ex==5?402750:off[ex+1]*(mxv?1:2);
 for(int n=ex+1;n<7&&ex<5;n++){ vector<double> y(A[n].size()),p(y.size(),0); for(size_t i=0;i<y.size();i++)y[i]=n==6?six[i]:T[off[n]+i];
  if(kind[0]=='w'){ int m=ex+1; vector<vector<double>> X(y.size(),vector<double>(m,1)); for(size_t i=0;i<y.size();i++)for(int j=1;j<=ex;j++)X[i][j]=sum(A[n][i],n,j); vector<vector<double>> M(m,vector<double>(m+1)); for(size_t i=0;i<y.size();i++){double w=A[n][i].w; for(int a=0;a<m;a++){for(int b=0;b<m;b++)M[a][b]+=w*X[i][a]*X[i][b]; M[a][m]+=w*X[i][a]*y[i];}} for(int a=0;a<m;a++){double d=M[a][a]; for(auto&x:M[a])x/=d; for(int b=0;b<m;b++)if(b!=a){double e=M[b][a]; for(int z=0;z<=m;z++)M[b][z]-=e*M[a][z];}} printf(" size %d weights (256ths):",n); for(int a=0;a<m;a++)printf(" %.0f",M[a][m]*256); for(size_t i=0;i<y.size();i++)for(int a=0;a<m;a++)p[i]+=round(M[a][m]*256)/256*X[i][a]; }
  else { int J=trip?3:2; vector<double> P[4]; double c0=0; for(int j=1;j<=J;j++)P[j].assign(C(27+j-1,j),0); bytes+=2*(27+378+(trip?3654:0)); vector<array<uint32_t,42>> ix(y.size()); int cnt=0; int jj[42]; for(size_t i=0;i<y.size();i++){ cnt=0; for(int j=1;j<=J;j++)for(auto&q:sb[n][j]){int t[6]; for(size_t z=0;z<q.size();z++)t[z]=A[n][i].t[q[z]]; jj[cnt]=j; ix[i][cnt++]=rk(t,j);} }
    vector<double> r=y; for(int it=0;it<60;it++)for(int j=1;j<=J;j++)for(int half=0;half<1;half++){ vector<double> g(P[j].size()),h(P[j].size(),1e-9); int a=j==1?0:j==2?n:n+C(n,2),b=a+C(n,j); for(size_t i=0;i<y.size();i++){double w=A[n][i].w; for(int z=a;z<b;z++){g[ix[i][z]]+=w*r[i]; h[ix[i][z]]+=w*(b-a);} } for(size_t q=0;q<g.size();q++){g[q]=g[q]/h[q]*1.3; P[j][q]+=g[q];} for(size_t i=0;i<y.size();i++)for(int z=a;z<b;z++)r[i]-=g[ix[i][z]]; }
    (void)c0; for(int j=1;j<=J;j++)for(auto&x:P[j])x=round(x*2)/2; for(size_t i=0;i<y.size();i++){double z=0; for(int q=0;q<cnt;q++)z+=P[jj[q]][ix[i][q]]; p[i]=z;} printf(" size %d:",n); }
  double e=0,w=0; for(size_t i=0;i<y.size();i++){ double d=p[i]-y[i]; if(n==5&&rb){ int lim=1<<(rb-1); double q=round(-d/rs); q=max(-(double)lim,min((double)lim-1,q)); p[i]+=q*rs; d=p[i]-y[i]; } e+=A[n][i].w*d*d; w+=A[n][i].w; } printf(" rms %.2f points\n",sqrt(e/w)/8); if(n==5&&rb)bytes+=(p.size()*rb+7)/8; for(size_t i=0;i<y.size();i++)(n==6?osix[i]:O[off[n]+i])=round(p[i]); }
 if(step)for(long i=0;i<(ex==5?201375:off[ex+1]);i++){ double q=round(O[i]/step); if(mxv)q=max(-mxv/2,min(mxv/2-1,q)); O[i]=q*step; }
 double mn=0,mx=0; for(double x:T){mn=min(mn,x);mx=max(mx,x);} printf("%s: %zu bytes; full table %.1f to %.1f points\n",v[2],bytes,mn/8,mx/8);
 f=fopen(v[3],"wb"); for(double x:O){int q=(int)x; fputc(q>>8&255,f);fputc(q&255,f);} fclose(f); f=fopen((string(v[3])+".six").c_str(),"wb"); for(double x:osix){int16_t q=x; fwrite(&q,2,1,f);} fclose(f); }
