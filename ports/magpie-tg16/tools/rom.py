# rom.py DICT [flags]: the engine's own ROM, build/engine_DICT.pce, and its symbols, build/engine_DICT.sym. The assembly's banks come from test/mk.sh. -vmode N the VCE's width register, -vspr N sprites, -games N, -o NAME
import os,re,subprocess as sp,sys
D=sys.argv[1]; opt=dict(prog='play',scene='0',light='0',wide='1',table='0',plays='1',vmode='0',vspr='0',games='4',o='engine_'+D); X=[]; a=sys.argv[2:]
while a:
    k=a.pop(0)
    if k[1:] in opt: opt[k[1:]]=a.pop(0)
    else: X.append(k)
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); C='common'; M=os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/'); B='build/%s_'%opt['o']
P={'NWL23':16,'CSW24':22}[D]; NW=32; LV=NW+3*P; WK=LV+4; CONST=5; G0=6
def run(*a):
    r=sp.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(a)[:600]+'\n'+r.stdout+r.stderr)
    return r.stdout
CC=M+'mos-common-clang'; CPU='-mcpu=moshuc6280'
run('python3','-I','tools/cold.py','build/engine_n.c',B+'cold.c'); run('python3','-I','tools/simc.py',C+'/sim.c',B+'sim.c')
s=open(C+'/nerf.c').read(); assert s.count('u8 nerf; u16 nseed;')==1; s=s.replace('u8 nerf; u16 nseed;','u16 nseed;'); open(B+'nerf.c','w').write(s)     # nerf stands where the assembly sees it
os.makedirs('build/inc',exist_ok=True); s=open(C+'/game.h').read(); open('build/inc/game.h','w').write(s.replace('#define MAXTURNS 60','#define MAXTURNS 50')); open('build/inc/game.c','w').write(open(C+'/game.c').read())      # the test program has 50 turns: DESIGN.md, RAM
F=[CPU,'-Oz','-w','-fno-lto','-ffunction-sections','-fdata-sections','-DCLOCKS','-DDICT_'+D,'-DMAXTOP=16','-DFEW='+os.environ.get('FEW','20'),'-DT_GAMES='+opt['games'],'-Ibuild/inc','-Isrc','-I'+C]+X
show=opt['prog']=='show'; grp=[[B+'cold.c','build/inc/game.c',B+'nerf.c','test/play.c','src/store.c',B+'sim.c']]; O=[]
if show: grp=[[B+'cold.c',B+'nerf.c',B+'sim.c','src/screen.c','src/store.c','build/fonts.c','test/show.c']]; F+=['-I../samplepos','-DSCENE='+opt['scene'],'-DLIGHT='+opt['light'],'-DWIDE='+opt['wide'],'-DTABLE='+opt['table'],'-DSHOWPLAYS='+opt['plays'],'-DSIMSHOW(p,q)=sim_show(p,q)']
for g,fs in enumerate(grp):
    O.append([])
    for f in fs:
        o=B+os.path.basename(f)[:-2].replace(opt['o']+'_','')+'.o'; run(CC,*F,'-c','-o',o,f); O[g].append(o)
open(B+'start.s','w').write('        .set SHOW, %d\n'%show+'        .set BANK_CONST, %d\n        .set LVBANK, %d\n        .set WKBANK, %d\n        .set BANK_G0, %d\n        .set VMODE, %s\n        .set VSPR, %s\n        .globl fargrp, faradr\n        .set fargrp, 0xE000\n        .set faradr, 0xE000\n'%(CONST,LV,WK,G0,opt['vmode'],opt['vspr'])+open('test/start.s').read()+(open('src/hw.s').read() if show else ''))
run(CC,CPU,'-fno-lto','-Isrc','-c','-o',B+'start.o',B+'start.s')
E={}
for l in open('src/eng.inc'):
    m=re.match(r'(\w+)\s*=\s*\$([0-9A-F]+)\b',l)
    if m: E[m[1]]=int(m[2],16)
N=dict(let='let_',csc='csc_',lval='lval_',top='top_',rk='rk_',orack='orack_',rtile='rtile_',nrack='nrack_',full='full_',inbag='inbag_',onboard='onboard_',nerf='nerf_',wanted='wanted_',ntop='ntop_',simcut='simcut_',sub='sub_',thresh='thresh_',bestleave='bestl_',dsum='dsum_',out_bonus='outb_',lbase='lbase_',rmask='rmask_',e_limit='limit_',cutkeys='cutkeys_',e_short='short_',e_play='play_',e_wordbuf='word_',e_wordlen='wordn_')
L='ENTRY(reset)\n__rc0 = 0x2000;\nINCLUDE imag-regs.ld\n'+''.join('%s = 0x%X;\n'%(c,E[a]) for c,a in N.items())
L+='PHDRS { '+' '.join('p%d PT_LOAD;'%i for i in range(8))+' }\nSECTIONS {\n'
L+='  .g0 0x4000 : { %s } :p0\n'%' '.join(('%s(.text .text.* .rodata .rodata.*)' if 'fonts' in o or 'game.o'==o else '%s(.text .text.*)')%o for o in O[0])
L+='  .fixed 0xE000 : { KEEP(*(.fix)) KEEP(*(.rodata.fix)) KEEP(*(.hw)) *(.text .text.*) } :p2\n  .pj 0xFFE0 : { KEEP(*(.placejmp)) } :p3\n  .vec 0xFFF6 : { KEEP(*(.vec)) } :p4\n  .const 0xC000 : { *(.rodata .rodata.*) } :p5\n'
L+='  .data 0x2FB0 : { *(.data .data.*) . = ALIGN(16); __data_end = .; } :p6\n  .bss (NOLOAD) : { *(.bss .bss.* COMMON) __bss_end = .; } :p6\n  /DISCARD/ : { *(.init .init.* .fini .fini.* .call_main .comment .note.* .llvm_addrsig) }\n}\n'
open(B+'cart.ld','w').write(L); e=B[:-1]+'.elf'
run(CC,CPU,'-fno-lto','-nostartfiles','-T',B+'cart.ld','-Wl,--no-check-sections','-Wl,-Map='+B+'map','-o',e,B+'start.o',*O[0])
def sec(n): run(M+'llvm-objcopy','-O','binary','--only-section='+n,e,B+'sec'); return open(B+'sec','rb').read()
rom=bytearray(b'\xff'*(1<<20)); use=[]
def put(b,d,room,at=0,wrap=0):
    assert len(d)<=room,'%d bytes in %d'%(len(d),room); use.append(len(d))
    for i in range(0,len(d),8192):
        k=b+i//8192
        if k>127: k-=102
        rom[k*8192+at:k*8192+at+len(d[i:i+8192])]=d[i:i+8192]
def rd(f): return open(f,'rb').read()
put(NW,rd('build/%s.nw'%D),3*P*8192); put(LV,rd('build/%s.lv8'%D),4*8192); put(WK,rd(C+'/build/%s.wk'%D),1<<18)
put(G0,sec('.g0'),32768); put(CONST,sec('.const'),0x1F00); put(0,sec('.fixed'),0x1FE0); put(CONST,sec('.data').ljust(64,b'\0'),64,0x1F00); put(0,sec('.pj'),22,0x1FE0); put(0,sec('.vec'),10,0x1FF6)
for b,x in ((1,'e1'),(2,'e3'),(3,'e2'),(4,'tb')): put(b,rd('build/tb_%s.%s'%(D,x)),8192)
open('build/%s.pce'%opt['o'],'wb').write(rom); sy=run(M+'llvm-nm',e); open('build/%s.sym'%opt['o'],'w').write(sy); end=[int(l.split()[0],16) for l in sy.splitlines() if l.endswith('__bss_end')][0]
print(D,'words, leaves, rated, C, constants, bank 0, data ..:',use,'variables to $%X'%end); assert end<=0x4000
