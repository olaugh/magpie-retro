// brute.cc - independent check of Crab's moves (modern code, host only, shares nothing with Crab).
// Reads movetest output, replays each game, tries every word of the list at every place,
// and compares the best possible score with the score Crab chose.
// usage: brute WORDLIST [pass] < moves.txt      pass: look only at the passes, and print all of them where a move was possible
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_set>
#include <iostream>
#include <sstream>
#include <algorithm>
using namespace std;
static const int val[27]={0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
static const char*prem[15]={"=..'...=...'..=",".-...\"...\"...-.","..-...'.'...-..","'..-...'...-..'","....-.....-....",".\"...\"...\"...\".","..'...'.'...'..","=..'...-...'..="};
static int lm(int r,int c){ if(r>7)r=14-r; char p=prem[r][c]; return p=='\''?2:p=='"'?3:1; }
static int wm(int r,int c){ if(r>7)r=14-r; char p=prem[r][c]; return p=='-'?2:p=='='?3:1; }
char B[15][15]; unordered_set<string> W; vector<string> L;
static int V(char c){ return isupper(c)?val[c-'A'+1]:0; }
char at(bool d,int r,int c){ return r<0||c<0||r>14||c>14?0:d?B[c][r]:B[r][c]; }
int bestscore; string bestdesc;
void tryw(bool d,int r,int c,const string&w,const int*rk,bool empty){
  int n=w.size(); if(at(d,r,c-1)||at(d,r,c+n))return;
  int need[26]={0},placed=0; bool touch=false;
  for(int i=0;i<n;i++){ char b=at(d,r,c+i); if(b){ if(tolower(b)!=w[i])return; touch=true; } else { need[w[i]-'a']++; placed++; if(at(d,r-1,c+i)||at(d,r+1,c+i))touch=true; if(empty&&r==7&&c+i==7)touch=true; } }
  if(!placed||placed>7||!touch)return;
  int bl=0; for(int i=0;i<26;i++) bl+=max(0,need[i]-rk[i]); if(bl>rk[26])return;
  int base=0,mult=1,cross=0; vector<pair<int,int>> loss[26];
  vector<int> per(n,0);
  for(int i=0;i<n;i++){ char b=at(d,r,c+i); if(b){base+=V(b);continue;} int lr=d?c+i:r,lc=d?r:c+i; mult*=wm(lr,lc); }
  for(int i=0;i<n;i++){ if(at(d,r,c+i))continue; int lr=d?c+i:r,lc=d?r:c+i; int v=val[w[i]-'a'+1]*lm(lr,lc); base+=v; int g=v*mult;
    if(at(d,r-1,c+i)||at(d,r+1,c+i)){ int a=r;while(at(d,a-1,c+i))a--; string s;int sum=0; for(int q=a;q==r||at(d,q,c+i);q++){ if(q==r)s+=w[i]; else{char x=at(d,q,c+i);s+=tolower(x);sum+=V(x);} } if(!W.count(s))return; cross+=(sum+v)*wm(lr,lc); g+=v*wm(lr,lc);} 
    loss[w[i]-'a'].push_back({g,i}); }
  int sc=base*mult+cross+(placed==7?50:0);
  for(int l=0;l<26;l++){ int k=max(0,need[l]-rk[l]); sort(loss[l].begin(),loss[l].end()); for(int i=0;i<k;i++) sc-=loss[l][i].first; }
  if(sc>bestscore){ bestscore=sc; bestdesc=string(d?"down ":"across ")+w+" r"+to_string(r+1)+" c"+to_string(c+1); }
}
int main(int ac,char**av){ FILE*f=fopen(av[1],"r"); char b[99]; while(fscanf(f,"%98s",b)==1){W.insert(b);L.push_back(b);} 
  bool po=ac>2; string line; string game; int n=0,bad=0,illegal=0,shown=0;
  while(getline(cin,line)){ istringstream s(line); string g,t,p,rk,co,w; int sc; if(line.find(" t")==string::npos||line[0]!='g')continue; s>>g>>t>>p>>rk>>co; bool pass=co.compare(0,4,"pass")==0; // "pass" or "pass-empty-bag"
    if(!pass)s>>w; s>>sc; if(g!=game){game=g;memset(B,0,sizeof B);} 
    int R[27]={0}; for(char c:rk)R[c=='?'?26:c-'A']++; bool em=!B[7][7]; bestscore=-1; bestdesc="none";
    if(!po||pass)for(auto&x:L){ int nn=x.size(); int def=0,cnt[26]={0}; for(char c:x)cnt[c-'a']++; for(int d=0;d<2;d++)for(int r=0;r<15;r++)for(int c=0;c+nn<=15;c++){ if(em&&d==0&&r!=7)continue; if(em&&d==1&&r!=7)continue; tryw(d,r,c,x,R,em);} }
    if(!po||pass)n++; if((!po||pass)&&(pass?-1:sc)!=bestscore){ bad++; if(shown++<25||po)printf("%s | best %d %s\n",line.c_str(),bestscore,bestdesc.c_str()); }
    if(!pass){ bool d=isalpha(co[0]); int r,c; if(d){c=co[0]-'A';r=atoi(co.c_str()+1)-1;}else{r=atoi(co.c_str())-1;c=co.back()-'A';} for(size_t i=0;i<w.size();i++){B[r][c]=w[i]; d?r++:c++;} for(int i=0;i<15;i++)for(int dd=0;dd<2;dd++){string q;for(int j=0;j<=15;j++){char x=at(dd,i,j);if(x)q+=tolower(x);else{if(q.size()>1&&!W.count(q)){illegal++;printf("ILLEGAL %s in %s\n",q.c_str(),line.c_str());}q.clear();}}} }
  }
  printf("positions %d, Crab below or above the best possible score: %d, illegal words: %d\n",n,bad,illegal);
}
