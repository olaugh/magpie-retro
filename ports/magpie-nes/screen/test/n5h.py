# n5h.py: ../tools/n5.c with eyes: test/n5h.c, included by the tests. A hook at the program counter, the time of the last write to the picture unit in the vertical blank, a picture with eight sprites a line
import os
D=os.path.dirname(os.path.abspath(__file__)); s=open(D+'/../../tools/n5.c').read()
def sub(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
sub('if(n->dma)oamdma(n);EACH u8 op=R(PC++);','if(n->dma)oamdma(n);if(hookat[PC]){n->SP=S;hook(n,PC,A,X,Y);}u8 op=R(PC++);')
sub('/* run until the frame counter reaches target','static unsigned char hookat[65536]; static void hook(NES*,u16,u8,u8,u8);\n/* run until the frame counter reaches target')
sub('static void iowr(NES*n,u16 a,u8 v){','static i64 hook_nmi; static int hook_longest,hook_late; static void hook_io(NES*n,u16 a);\nstatic void iowr(NES*n,u16 a,u8 v){hook_io(n,a);')
sub('n->nmi_at=INT64_MAX;if(n->dma)oamdma(n);','n->nmi_at=INT64_MAX;hook_nmi=n->cyc;if(n->dma)oamdma(n);')
a=s.index('  if(n->mask&16)for(int i=0;i<64;i++)'); s=s[:a]+s[a:].replace('for(int i=0;i<64;i++){u8*q=n->oam+4*i;int dy=y-q[0]-1,dx=x-q[3];if(dy<0||dy>7||dx<0||dx>7)continue;','for(int i=0,on=0;i<64;i++){u8*q=n->oam+4*i;int dy=y-q[0]-1,dx=x-q[3];if(dy<0||dy>7)continue;if(++on>8){hook_over++;break;}if(dx<0||dx>7)continue;',1)
s=s.replace('/* the picture as the registers stand now','static int hook_over;\n/* the picture as the registers stand now',1)
open(D+'/n5h.c','w').write('/* made by n5h.py from tools/n5.c */\n'+s+'''
/* writes to the picture unit, or to the cells' palettes, while the picture is being drawn */
static void hook_io(NES*n,u16 a){ if(!((a>=0x2006&&a<=0x2007)||(a>=0x5C00&&a<0x6000)))return; int t=(int)(n->cyc-hook_nmi); if(!(n->mask&0x18))return; if(t<4000){if(t>hook_longest)hook_longest=t;} if(t>2273){hook_late++;} }
static int sym(const char*fn,const char*name){ FILE*f=fopen(fn,"r"); char s[200]; unsigned v; while(fscanf(f,"%199s %x",s,&v)==2)if(!strcmp(s,name)){fclose(f);return v;} fclose(f); printf("no symbol %s\\n",name); exit(1); }
''')
