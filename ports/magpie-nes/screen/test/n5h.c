/* made by n5h.py from tools/n5.c */
/* A headless NES for playing cartridges against each other: every CPU memory access is one cycle, as on the chip;
 * the PPU is brought up to date only when the program can notice it (registers, NMI, sprite 0). No picture, no sound.
 * Here: MMC5 (a copy of the user's fastnes, extended). What it does not do (DMC sample fetches, undocumented opcodes) stops it: see "bad". */
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef int64_t i64;
typedef struct NES{
 u8 ram[2048],wram[131072],ex[1024],reg[256],chrram[32768],nt[2048],pal[32],oam[256];
 i64 cyc,f0,next,nmi_at;                 /* f0: the dot at which this frame began (line 0, dot 0) */
 u16 PC; u8 A,X,Y,SP,P; int bad,badinfo;
 /* PPU */ int ev,odd,skip; u16 v,t; u8 fx,w,ctrl,mask,stat,oama,buf,bus; i64 hit; int supp; i64 frames;
 /* APU */ int dma,irqs; u8 en,fmode,firq,inhib,len[4],halt[4]; i64 fseq; int fstep; u8 dmc;
 /* pad */ u8 pad[2],shift[2],strobe;
 /* MMC1 */ u8 sr,cnt,mc,c0,c1,pb; i64 lastw; int po[2],co[2];
 int prgn,chrn; u8 pad2[8];
 /* not part of a saved state */ const u8*prg,*chr; const u8*rp[8];u8*wp[8];
}NES;
#define STATE offsetof(NES,prg)
#include <stddef.h>
static void win(NES*n,int w,int b,int ram){if(ram)n->rp[w]=n->wp[w]=n->wram+(b&15)*8192;else n->rp[w]=n->prg+(b&127)%(n->prgn*2)*8192,n->wp[w]=0;}
static void mmc(NES*n){u8*r=n->reg;win(n,3,r[0x13],1);for(int i=0;i<4;i++)win(n,4+i,r[0x14+i],i<3&&!(r[0x14+i]&128));}
static inline const u8*chrp(NES*n,int a){return n->chr+((!(n->reg[1]&3)?n->reg[0x27]*8192+(a&0x1fff):(a&0x1000?n->reg[0x27]:n->reg[0x23])*4096+(a&0xfff))%(n->chrn?n->chrn*8192:32768));}
static inline int nta(NES*n,int a){return (n->reg[5]>>((a>>10&3)*2)&1)<<10|(a&0x3ff);}
#define REND (n->mask&0x18)
#define L 341
/* does the background meet sprite 0 on this line, and at which dot? */
static i64 line_hit(NES*n,int line){if((n->mask&0x18)!=0x18||n->stat&0x40)return -1;int h=n->ctrl&0x20?16:8,y=n->oam[0]+1,r=line-y;if(r<0||r>=h||n->oam[0]>=239)return -1;
 int tl=n->oam[1],at=n->oam[2],x=n->oam[3];if(at&0x80)r=h-1-r;int pa=h==16?((tl&1)<<12|(tl&0xfe)<<4|(r&8)<<1|(r&7)):((n->ctrl&8)<<9|tl<<4|r);u8 p=chrp(n,pa)[0]|chrp(n,pa|8)[0];
 u16 v=n->v;int fy=v>>12&7;for(int i=0;i<8;i++){int px=x+i;if(px>=255)break;if(!(p>>(at&0x40?i:7-i)&1))continue;if(px<8&&(n->mask&6)!=6)continue;
  int c=(v&31)+((px+n->fx)>>3),w=v;if(c>31){c-=32;w^=0x400;}int nt=n->nt[nta(n,(w&0xfe0)|c)],ba=(n->ctrl&0x10)<<8|nt<<4|fy,b=7-((px+n->fx)&7);
  if((chrp(n,ba)[0]|chrp(n,ba|8)[0])>>b&1)return px+1;}return -1;}
/* events of a frame, in order: for lines 0-239: 3 each (start, hit, dot 256/257); then vblank, end of vblank, copy of the vertical scroll, end */
static i64 evdot(NES*n){int e=n->ev;if(e<720){int l=e/3;switch(e%3){case 0:return n->f0+(i64)l*L;case 1:return n->hit>=0?n->hit:n->f0+(i64)l*L+1;default:return n->f0+(i64)l*L+257;}}
 switch(e){case 720:return n->f0+241LL*L+1;case 721:return n->f0+261LL*L+1;case 722:return n->f0+261LL*L+257;case 723:return n->f0+261LL*L+304;default:return n->f0+261LL*L+339;}}
static void doev(NES*n){int e=n->ev++;if(e<720){int l=e/3;switch(e%3){
  case 0:n->hit=-1;if(REND){i64 h=line_hit(n,l);if(h>=0)n->hit=n->f0+(i64)l*L+h;}break;
  case 1:if(n->hit>=0)n->stat|=0x40;break;
  default:if(REND){u16 v=n->v;if((v&0x7000)!=0x7000)v+=0x1000;else{v&=0x8fff;int y=v>>5&31;if(y==29){y=0;v^=0x800;}else if(y==31)y=0;else y++;v=(v&~0x3e0)|y<<5;}n->v=(v&~0x41f)|(n->t&0x41f);}}return;}
 switch(e){case 720:if(!n->supp){n->stat|=0x80;if(n->ctrl&0x80)n->nmi_at=(n->f0+241LL*L+1)/3+1;}n->supp=0;n->frames++;break;
  case 721:n->stat&=0x1f;break;case 722:if(REND)n->v=(n->v&~0x41f)|(n->t&0x41f);break;case 723:if(REND)n->v=(n->v&~0x7be0)|(n->t&0x7be0);break;
  default:n->f0+=262LL*L-(n->odd&&REND?1:0);n->odd^=1;n->ev=0;}}
static void psync(NES*n,i64 dot){while(evdot(n)<=dot)doev(n);}
/* APU: only what a program can read back: the frame interrupt and the length counters */
static const u8 LEN[32]={10,254,20,2,40,4,80,6,160,8,60,10,14,12,26,14,12,16,24,18,48,20,96,22,192,24,72,26,16,28,32,30};
static void async(NES*n){static const int T4[4]={7457,14912,22371,29828},T5[5]={7457,14912,22371,29829,37280};
 for(;;){i64 at=n->fseq+(n->fmode?T5[n->fstep]:T4[n->fstep]);if(at>n->cyc)return;int s=n->fstep;if(s==1||s==(n->fmode?4:3))for(int i=0;i<4;i++)if(n->len[i]&&!n->halt[i])n->len[i]--;
  if(!n->fmode&&s==3&&!n->inhib)n->firq=1;if(++n->fstep==(n->fmode?5:4)){n->fstep=0;n->fseq+=n->fmode?37282:29830;}}}
static void plan(NES*n){i64 d;d=n->ev<=720?n->f0+241LL*L+1:evdot(n);i64 c=d/3+1;if(!n->fmode&&!n->inhib){i64 a=n->fseq+29828;if(a<c)c=a;}n->next=c;}
static u8 iord(NES*n,u16 a){if(a<0x4000){i64 dot=n->cyc*3-2;psync(n,dot);switch(a&7){
  case 2:{i64 vb=n->f0+241LL*L+1;if(n->ev==720&&dot==vb-1)n->supp=1;u8 r=(n->stat&0xe0)|(n->bus&0x1f);if(n->nmi_at==n->cyc)n->nmi_at=INT64_MAX;n->stat&=0x7f;n->w=0;return n->bus=r;}
  case 4:return n->bus=n->oam[n->oama];
  case 7:{u16 v=n->v&0x3fff;u8 r;if(v>=0x3f00){r=n->pal[(v&0x13)==0x10?v&15:v&31]|(n->bus&0xc0);n->buf=n->nt[nta(n,v)];}else{r=n->buf;n->buf=v<0x2000?*chrp(n,v):n->nt[nta(n,v)];}n->v+=n->ctrl&4?32:1;return n->bus=r;}
  default:return n->bus;}}
 if(a==0x4016||a==0x4017){int k=a&1;if(n->strobe)n->shift[k]=n->pad[k];u8 r=0x40|(n->shift[k]>>7);n->shift[k]=n->shift[k]<<1|1;return r;}
 if(a==0x4015){async(n);u8 r=n->firq<<6;for(int i=0;i<4;i++)r|=(n->len[i]>0)<<i;n->firq=0;return r;}
 if(a==0x5205)return n->reg[0xfe];if(a==0x5206)return n->reg[0xff];if(a>=0x5c00&&a<0x6000)return n->ex[a&1023];return a>>8;}
static void mmcw(NES*n,u16 a,u8 v){if(a>=0x5c00){n->ex[a&1023]=v;return;}if(a>=0x5200){if(a==0x5205)n->reg[0xfc]=v;if(a==0x5206)n->reg[0xfd]=v;int m=n->reg[0xfc]*n->reg[0xfd];n->reg[0xfe]=m;n->reg[0xff]=m>>8;return;}if(a>=0x5100){n->reg[a&255]=v;if(a>=0x5113&&a<0x5118)mmc(n);}}
static i64 hook_nmi; static int hook_longest,hook_late; static void hook_io(NES*n,u16 a);
static void iowr(NES*n,u16 a,u8 v){hook_io(n,a);if(a>=0x6000){if(n->wp[a>>13])n->wp[a>>13][a&8191]=v;return;}if(a>=0x5000){mmcw(n,a,v);return;}
 if(a<0x4000){i64 dot=n->cyc*3-2;psync(n,dot);n->bus=v;switch(a&7){
  case 0:{u8 o=n->ctrl;n->ctrl=v;n->t=(n->t&~0xc00)|(v&3)<<10;if(v&0x80&&!(o&0x80)&&n->stat&0x80)n->nmi_at=n->cyc;if(!(v&0x80)&&n->nmi_at==n->cyc)n->nmi_at=INT64_MAX;break;}
  case 1:n->mask=v;break;case 3:n->oama=v;break;case 4:n->oam[n->oama++]=v;break;
  case 5:if(!n->w){n->fx=v&7;n->t=(n->t&~31)|v>>3;}else n->t=(n->t&~0x73e0)|(v&7)<<12|(v&0xf8)<<2;n->w^=1;break;
  case 6:if(!n->w)n->t=(n->t&0xff)|(v&0x3f)<<8;else n->v=n->t=(n->t&0xff00)|v;n->w^=1;break;
  case 7:{u16 p=n->v&0x3fff;if(p>=0x3f00)n->pal[(p&0x13)==0x10?p&15:p&31]=v&63;else if(p>=0x2000)n->nt[nta(n,p)]=v;else if(!n->chrn)*(u8*)chrp(n,p)=v;n->v+=n->ctrl&4?32:1;}}plan(n);return;}
 if(a==0x4014)return;   /* the CPU does it */
 if(a==0x4016){n->strobe=v&1;if(n->strobe)n->shift[0]=n->pad[0],n->shift[1]=n->pad[1];return;}
 if(a==0x4015){async(n);n->en=v&31;for(int i=0;i<4;i++)if(!(v>>i&1))n->len[i]=0;if(v&16)n->bad=2,n->badinfo=a;return;}
 if(a==0x4017){async(n);n->fmode=v>>7;n->inhib=v>>6&1;if(n->inhib)n->firq=0;n->fstep=0;n->fseq=n->cyc+(n->cyc&1?4:3);if(n->fmode)for(int i=0;i<4;i++)if(n->len[i]&&!n->halt[i])n->len[i]--;plan(n);return;}
 if(a<0x4010){async(n);int c=a>>2&3;if((a&3)==0)n->halt[c]=c==2?v>>7:v>>5&1;if((a&3)==3&&n->en>>c&1)n->len[c]=LEN[v>>3];}}
/* ---- CPU */
#define FC 1
#define FZ 2
#define FI 4
#define FD 8
#define FV 64
#define FN 128
static inline u8 rd(NES*n,u16 a){n->cyc++;if(a>=0x6000)return n->rp[a>>13][a&0x1fff];if(a<0x2000)return n->ram[a&2047];return iord(n,a);}
static inline void wr(NES*n,u16 a,u8 v){n->cyc++;if(a<0x2000)n->ram[a&2047]=v;else iowr(n,a,v);}
static void oamdma(NES*n){u8 p=n->dma;n->dma=0;n->cyc++;if(n->cyc&1)n->cyc++;for(int i=0;i<256;i++){u8 v=rd(n,p<<8|i);n->cyc++;n->oam[(u8)(n->oama+i)]=v;}}
static unsigned char hookat[65536]; static void hook(NES*,u16,u8,u8,u8);
/* run until the frame counter reaches target (a frame ends when the vertical blank begins) */
#ifndef EACH     /* what a test wants to see before each instruction: PC, S, .. */
#define EACH
#endif
static void run(NES*n,i64 target){
 u8 A=n->A,X=n->X,Y=n->Y,S=n->SP,P=n->P;u8 nz;u16 PC=n->PC;(void)nz;
 #define R(a) rd(n,a)
 #define W(a,v) do{u16 a_=(a);u8 v_=(v);wr(n,a_,v_);if(a_==0x4014)n->dma=0x100|v_;}while(0)
 #define NZ(v) (P=(P&~(FN|FZ))|((v)&FN)|((v)?0:FZ))
 #define PUSH(v) W(0x100+S--,v)
 #define POP() R(0x100+ ++S)
 #define IMM u16 a=PC++;
 #define ZP u16 a=R(PC++);
 #define ZPI(r) u8 z=R(PC++);R(z);u16 a=(u8)(z+r);
 #define ABS u16 a=R(PC);a|=R(PC+1)<<8;PC+=2;
 #define ABI(r) u16 b=R(PC);b|=R(PC+1)<<8;PC+=2;u16 a=b+r;if((a^b)&0xff00)R((b&0xff00)|(a&0xff));
 #define ABIW(r) u16 b=R(PC);b|=R(PC+1)<<8;PC+=2;u16 a=b+r;R((b&0xff00)|(a&0xff));
 #define INX u8 z=R(PC++);R(z);z+=X;u16 a=R(z);a|=R((u8)(z+1))<<8;
 #define INY u8 z=R(PC++);u16 b=R(z);b|=R((u8)(z+1))<<8;u16 a=b+Y;if((a^b)&0xff00)R((b&0xff00)|(a&0xff));
 #define INYW u8 z=R(PC++);u16 b=R(z);b|=R((u8)(z+1))<<8;u16 a=b+Y;R((b&0xff00)|(a&0xff));
 #define ADC_(v) {u8 m=(v);int s=A+m+(P&FC);P=(P&~(FC|FV))|(s>255)|((~(A^m)&(A^s)&0x80)>>1);A=s;NZ(A);}
 #define CMP_(r,v) {u8 m=(v);u8 d=(r)-m;P=(P&~FC)|((r)>=m);NZ(d);}
 #define ALU(o,M) case o:{M ALUOP(R(a));}break;
 #define ALL8(o) ALU(o+1,INX)ALU(o+5,ZP)ALU(o+9,IMM)ALU(o+13,ABS)ALU(o+0x11,INY)ALU(o+0x15,ZPI(X))ALU(o+0x19,ABI(Y))ALU(o+0x1d,ABI(X))
 #define RMW(o,M,E) case o:{M u8 v=R(a);W(a,v);E;W(a,v);}break;
 #define RM4(o,E) RMW(o+6,ZP,E)RMW(o+14,ABS,E)RMW(o+0x16,ZPI(X),E)RMW(o+0x1e,ABIW(X),E)
 #define ASL_ {P=(P&~FC)|v>>7;v<<=1;NZ(v);}
 #define LSR_ {P=(P&~FC)|(v&1);v>>=1;NZ(v);}
 #define ROL_ {u8 c=P&FC;P=(P&~FC)|v>>7;v=v<<1|c;NZ(v);}
 #define ROR_ {u8 c=P&FC;P=(P&~FC)|(v&1);v=v>>1|c<<7;NZ(v);}
 #define BR(o,c) case o:{signed char d=R(PC++);if(c){R(PC);u16 q=PC+d;if((q^PC)&0xff00)R((PC&0xff00)|(q&0xff));PC=q;}}break;
 #define IMP(o,E) case o:{R(PC);E;}break;
 while(n->frames<target&&!n->bad){
  if(n->dma)oamdma(n);if(hookat[PC]){n->SP=S;hook(n,PC,A,X,Y);}u8 op=R(PC++);switch(op){
  #define ALUOP(v) {A|=(v);NZ(A);}
  ALL8(0)
  #undef ALUOP
  #define ALUOP(v) {A&=(v);NZ(A);}
  ALL8(0x20)
  #undef ALUOP
  #define ALUOP(v) {A^=(v);NZ(A);}
  ALL8(0x40)
  #undef ALUOP
  #define ALUOP(v) ADC_(v)
  ALL8(0x60)
  #undef ALUOP
  #define ALUOP(v) {A=(v);NZ(A);}
  ALL8(0xa0)
  #undef ALUOP
  #define ALUOP(v) CMP_(A,v)
  ALL8(0xc0)
  #undef ALUOP
  #define ALUOP(v) ADC_((u8)~(v))
  ALL8(0xe0)
  RM4(0,ASL_)RM4(0x20,ROL_)RM4(0x40,LSR_)RM4(0x60,ROR_)RM4(0xc0,{v--;NZ(v);})RM4(0xe0,{v++;NZ(v);})
  IMP(0x0a,{u8 v=A;ASL_ A=v;})IMP(0x2a,{u8 v=A;ROL_ A=v;})IMP(0x4a,{u8 v=A;LSR_ A=v;})IMP(0x6a,{u8 v=A;ROR_ A=v;})
  case 0x81:{INX W(a,A);}break;case 0x85:{ZP W(a,A);}break;case 0x8d:{ABS W(a,A);}break;case 0x91:{INYW W(a,A);}break;case 0x95:{ZPI(X) W(a,A);}break;case 0x99:{ABIW(Y) W(a,A);}break;case 0x9d:{ABIW(X) W(a,A);}break;
  case 0x84:{ZP W(a,Y);}break;case 0x8c:{ABS W(a,Y);}break;case 0x94:{ZPI(X) W(a,Y);}break;case 0x86:{ZP W(a,X);}break;case 0x8e:{ABS W(a,X);}break;case 0x96:{ZPI(Y) W(a,X);}break;
  #define LD(o,M,r) case o:{M r=R(a);NZ(r);}break;
  LD(0xa0,IMM,Y)LD(0xa4,ZP,Y)LD(0xac,ABS,Y)LD(0xb4,ZPI(X),Y)LD(0xbc,ABI(X),Y)LD(0xa2,IMM,X)LD(0xa6,ZP,X)LD(0xae,ABS,X)LD(0xb6,ZPI(Y),X)LD(0xbe,ABI(Y),X)
  case 0xe0:{IMM CMP_(X,R(a))}break;case 0xe4:{ZP CMP_(X,R(a))}break;case 0xec:{ABS CMP_(X,R(a))}break;case 0xc0:{IMM CMP_(Y,R(a))}break;case 0xc4:{ZP CMP_(Y,R(a))}break;case 0xcc:{ABS CMP_(Y,R(a))}break;
  #define BIT_(v) {u8 m=(v);P=(P&~(FN|FV|FZ))|(m&0xc0)|(A&m?0:FZ);}
  case 0x24:{ZP BIT_(R(a))}break;case 0x2c:{ABS BIT_(R(a))}break;
  BR(0x10,!(P&FN))BR(0x30,P&FN)BR(0x50,!(P&FV))BR(0x70,P&FV)BR(0x90,!(P&FC))BR(0xb0,P&FC)BR(0xd0,!(P&FZ))BR(0xf0,P&FZ)
  IMP(0x18,P&=~FC)IMP(0x38,P|=FC)IMP(0x58,P&=~FI)IMP(0x78,P|=FI)IMP(0xb8,P&=~FV)IMP(0xd8,P&=~FD)IMP(0xf8,P|=FD)IMP(0xea,)
  IMP(0xaa,X=A;NZ(X))IMP(0xa8,Y=A;NZ(Y))IMP(0x8a,A=X;NZ(A))IMP(0x98,A=Y;NZ(A))IMP(0xba,X=S;NZ(X))IMP(0x9a,S=X)IMP(0xe8,X++;NZ(X))IMP(0xc8,Y++;NZ(Y))IMP(0xca,X--;NZ(X))IMP(0x88,Y--;NZ(Y))
  case 0x48:R(PC);PUSH(A);break;case 0x08:R(PC);PUSH(P|0x30);break;case 0x68:R(PC);R(0x100+S);A=POP();NZ(A);break;case 0x28:R(PC);R(0x100+S);P=(POP()&~0x30);break;
  case 0x4c:{u16 a=R(PC);a|=R(PC+1)<<8;PC=a;}break;case 0x6c:{u16 a=R(PC);a|=R(PC+1)<<8;u16 q=R(a);q|=R((a&0xff00)|((a+1)&0xff))<<8;PC=q;}break;
  case 0x20:{u16 a=R(PC++);R(0x100+S);PUSH(PC>>8);PUSH(PC);a|=R(PC)<<8;PC=a;}break;
  case 0x60:{R(PC);R(0x100+S);PC=POP();PC|=POP()<<8;R(PC++);}break;
  case 0x40:{R(PC);R(0x100+S);P=POP()&~0x30;PC=POP();PC|=POP()<<8;}break;
  case 0x00:{R(PC++);PUSH(PC>>8);PUSH(PC);PUSH(P|0x30);P|=FI;PC=R(0xfffe);PC|=R(0xffff)<<8;}break;
  default:n->bad=1;n->badinfo=op<<16|(u16)(PC-1);}
  if(n->cyc>=n->next||n->nmi_at!=INT64_MAX){psync(n,n->cyc*3-1);if(n->cyc>=n->next){async(n);plan(n);}
   if(n->nmi_at<=n->cyc-1){n->nmi_at=INT64_MAX;hook_nmi=n->cyc;if(n->dma)oamdma(n);R(PC);R(PC);PUSH(PC>>8);PUSH(PC);PUSH((P&~0x10)|0x20);P|=FI;PC=R(0xfffa);PC|=R(0xfffb)<<8;}}
  if(n->firq&&!(P&FI)){n->irqs++;R(PC);R(PC);PUSH(PC>>8);PUSH(PC);PUSH((P&~0x10)|0x20);P|=FI;PC=R(0xfffe);PC|=R(0xffff)<<8;}
 }
 n->A=A;n->X=X;n->Y=Y;n->SP=S;n->P=P;n->PC=PC;}
NES*nes_new(const u8*d,int len){if(len<16||memcmp(d,"NES\x1a",4)||((d[6]>>4)|(d[7]&0xf0))!=5)return 0;NES*n=calloc(1,sizeof*n);int pr=d[4]*16384,ch=d[5]*8192,o=16+(d[6]&4?512:0);if(len<o+pr+ch){free(n);return 0;}
 u8*c=malloc(pr+ch+1);memcpy(c,d+o,pr+ch);n->prg=c;n->chr=d[5]?c+pr:n->chrram;n->prgn=d[4];n->chrn=d[5];n->reg[0x17]=0xff;n->reg[0x14]=n->reg[0x15]=n->reg[0x16]=0x80;mmc(n);n->SP=0xfd;n->P=FI;n->nmi_at=INT64_MAX;n->hit=-1;n->lastw=-9;n->fseq=0;
 n->cyc=0;n->PC=rd(n,0xfffc);n->PC|=rd(n,0xfffd)<<8;n->cyc=8;n->f0=0;n->odd=1;n->stat=0xa0;plan(n);return n;}
void nes_free(NES*n){free((void*)n->prg);free(n);}
void nes_step(NES*n,int k){run(n,n->frames+k);}
void nes_pad(NES*n,int v){n->pad[0]=v;n->pad[1]=v>>8;}   /* second controller: high byte, as in cynes */
int nes_bad(NES*n){return n->bad|n->badinfo<<4;}
u8*nes_ram(NES*n){return n->ram;} u8*nes_wram(NES*n){return n->wram;}
int nes_irqs(NES*n){return n->irqs;}
int nes_state(void){return STATE;}
void nes_load(NES*n,const u8*s){memcpy(n,s,STATE);mmc(n);}
int64_t nes_cycles(NES*n){return n->cyc;}
int nes_peek(NES*n,int a){return a<0x2000?n->ram[a&2047]:a>=0x6000?n->rp[a>>13][a&8191]:0;}
void nes_poke(NES*n,int a,int v){if(a<0x2000)n->ram[a&2047]=v;else if(a>=0x6000&&n->wp[a>>13])n->wp[a>>13][a&8191]=v;}

static int hook_over;
/* the picture as the registers stand now: background with extended attributes, sprites over it. 256x240 palette numbers */
void nes_pic(NES*n,u8*o){for(int y=0;y<240;y++)for(int x=0;x<256;x++){int nt=y/8*32+x/8,t=n->nt[nta(n,0x2000|nt)],pal,p;const u8*c;if((n->reg[4]&3)==1){int e=n->ex[nt];pal=e>>6;c=n->chr+(((e&63)*4096+t*16)%(n->chrn?n->chrn*8192:32768));}else{int a=n->nt[nta(n,0x23c0|(y/32*8+x/32))];pal=a>>((y/16&1)*4+(x/16&1)*2)&3;c=chrp(n,(n->ctrl&16)<<8|t<<4);}
  p=(c[y&7]>>(7-(x&7))&1)|(c[(y&7)+8]>>(7-(x&7))&1)<<1;if(!(n->mask&8))p=0;u8 v=p?n->pal[pal*4+p]:n->pal[0];
  if(n->mask&16)for(int i=0,on=0;i<64;i++){u8*q=n->oam+4*i;int dy=y-q[0]-1,dx=x-q[3];if(dy<0||dy>7)continue;if(++on>8){hook_over++;break;}if(dx<0||dx>7)continue;if(q[2]&128)dy=7-dy;if(q[2]&64)dx=7-dx;const u8*z=chrp(n,(n->ctrl&8)<<9|q[1]<<4|dy);int s=(z[0]>>(7-dx)&1)|(z[8]>>(7-dx)&1)<<1;if(!s)continue;if(!(q[2]&32)||!p)v=n->pal[16+(q[2]&3)*4+s];break;}
  o[y*256+x]=v;}}
/* runs from an address with no interrupts until the program jumps to itself or a byte is written to $7FFF.. used by benches: see nbench.c */

/* a routine alone: from pc to an opcode $02, interrupts off; cycles in nes_cycles */
void nes_bench(NES*n,int pc){n->PC=pc;n->SP=0xff;n->P=FI;n->bad=0;n->mask=n->ctrl=0;run(n,1LL<<60);if((n->badinfo>>16)!=2){n->bad=99;}else n->bad=0;}

/* writes to the picture unit, or to the cells' palettes, while the picture is being drawn */
static void hook_io(NES*n,u16 a){ if(!((a>=0x2006&&a<=0x2007)||(a>=0x5C00&&a<0x6000)))return; int t=(int)(n->cyc-hook_nmi); if(!(n->mask&0x18))return; if(t<4000){if(t>hook_longest)hook_longest=t;} if(t>2273){hook_late++;} }
static int sym(const char*fn,const char*name){ FILE*f=fopen(fn,"r"); char s[200]; unsigned v; while(fscanf(f,"%199s %x",s,&v)==2)if(!strcmp(s,name)){fclose(f);return v;} fclose(f); printf("no symbol %s\n",name); exit(1); }
