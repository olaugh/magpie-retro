/* PICO-8's number: 16.16 fixed point, measured rules (see README.md) */
#ifndef FIX32_H
#define FIX32_H
#include <stdint.h>
#include <math.h>
struct fix32{ int32_t b; fix32()=default;
 static fix32 raw(int64_t x){fix32 r;r.b=(int32_t)(uint32_t)x;return r;}
 fix32(int x):b((int32_t)((uint32_t)x<<16)){} fix32(unsigned x):b((int32_t)(x<<16)){} fix32(long x):b((int32_t)((uint32_t)x<<16)){} fix32(unsigned long x):b((int32_t)((uint32_t)x<<16)){}
 fix32(double d):b((int32_t)(uint32_t)(int64_t)(d*65536.0)){}
 explicit operator int()const{return b>>16;} explicit operator long()const{return b>>16;} explicit operator unsigned()const{return (unsigned)(b>>16);} explicit operator unsigned long()const{return (unsigned long)(b>>16);} explicit operator double()const{return b/65536.0;}
 fix32 operator-()const{return raw(-(int64_t)b);} };
static inline int64_t fxdiv(int64_t a,int64_t b){ if(b){int64_t r=a*65536/b; if(r<=0x7fffffff&&r>=-0x80000000LL)return r;} return (a^b)>=0?0x7fffffff:-0x7fffffffLL;}
static inline int64_t fxmod(int64_t a,int64_t b){ if(!b)return 0; if(b<0)b=-b; a%=b; return a<0?a+b:a;}
static inline int64_t fxidiv(int64_t a,int64_t b){ if(!b)return fxdiv(a,b)&~0xffffLL; int64_t q=a/b; if(a%b&&(a^b)<0)q--; return q*65536;}
static inline int64_t fxshr(int64_t a,int n);
static inline int64_t fxshl(int64_t a,int n){return n<0?fxshr(a,-n):n>31?0:(int64_t)((uint32_t)a<<n);}
static inline int64_t fxshr(int64_t a,int n){return n<0?fxshl(a,-n):(int32_t)a>>(n>31?31:n);}
static inline int64_t fxlshr(int64_t a,int n){return n<0?fxshl(a,-n):n>31?0:(uint32_t)a>>n;}
#define F2(op,e) static inline fix32 operator op(fix32 x,fix32 y){int64_t a=x.b,b=y.b;(void)a;(void)b;return fix32::raw(e);}
F2(+,a+b) F2(-,a-b) F2(*,(a*b)>>16) F2(/,fxdiv(a,b)) F2(%,fxmod(a,b)) F2(&,a&b) F2(|,a|b) F2(^,a^b)
#define FC(op) static inline bool operator op(fix32 x,fix32 y){return x.b op y.b;}
FC(==) FC(!=) FC(<) FC(<=) FC(>) FC(>=)
static inline fix32 fxbit(int op,fix32 x,fix32 y){int64_t a=x.b;int n=y.b>>16; switch(op){case 0:return fix32::raw(fxidiv(a,y.b));case 1:return x&y;case 2:return x|y;case 3:return x^y;case 4:return fix32::raw(fxshl(a,n));case 5:return fix32::raw(fxshr(a,n));case 6:return fix32::raw(fxlshr(a,n));default:n=(op==7?n:-n)&31;return fix32::raw((uint64_t)(uint32_t)a<<n|(uint64_t)(uint32_t)a>>(32-n));}}
int fx2str(char*s,fix32 n);
#endif
