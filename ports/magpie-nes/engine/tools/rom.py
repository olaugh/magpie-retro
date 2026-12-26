# rom.py DICT [C flags]: the engine's own ROM, build/engine_DICT.nes, and its symbols, build/engine_DICT.sym. The assembly's banks come from test/mk.sh. C in two groups of 16 KB
import os,re,subprocess as sp,sys
D=sys.argv[1]; X=sys.argv[2:]; os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); C='../../common'; M=os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/'); B='build/r_%s_'%D
P={'NWL23':16,'CSW24':22}[D]; LV=3*P; WK=LV+4; CONST=116; G0=118; G1=120
def run(*a):
    r=sp.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(a)+'\n'+r.stdout+r.stderr)
    return r.stdout
run('python3','tools/cold.py','build/engine_n.c',B+'cold.c')
run('python3','tools/simc.py',C+'/sim.c',B+'sim.c')
s=open(C+'/nerf.c').read(); assert s.count('u8 nerf; u16 nseed;')==1; s=s.replace('u8 nerf; u16 nseed;','u16 nseed;'); open(B+'nerf.c','w').write(s)     # nerf stands where the assembly sees it
F=['-Oz','-w','-fno-lto','-ffunction-sections','-fdata-sections','-DCLOCKS','-DDICT_'+D,'-DMAXTOP=16','-DFEW=12','-Isrc','-I'+C]+X
grp=[[B+'cold.c',C+'/game.c',B+'nerf.c','test/play.c'],[B+'sim.c']]; O=[]; defs={}; und={}
for g,fs in enumerate(grp):
    O.append([])
    for f in fs:
        o=B+os.path.basename(f).replace('r_%s_'%D,'')[:-2]+'.o'; run(M+'mos-common-clang',*F,'-c','-o',o,f); O[g].append(o); und[o]=set()
        for l in run(M+'llvm-nm',o).splitlines():
            t=l.split()
            if t[-2]=='U': und[o].add(t[-1])
            elif t[-2]=='T': defs[t[-1]]=g
far=[]
for g,os_ in enumerate(O):
    for o in os_:
        r=[n for n in und[o] if defs.get(n,g)!=g]; far+=[n for n in r if n not in far]
        if r: run(M+'llvm-objcopy',*['--redefine-sym=%s=far_%s'%(n,n) for n in r],o)
s='        .section .fix,"ax",@progbits\n'+''.join('        .globl far_%s\nfar_%s: ldy #%d\n        jmp farcall\n'%(n,n,2*i) for i,n in enumerate(far))
s+='        .section .rodata.fix,"a",@progbits\n        .globl fargrp, faradr\nfargrp:'+''.join('        .byte %d, 0\n'%(0x80+[G0,G1][defs[n]]) for n in far)+'faradr:'+''.join('        .word %s\n'%n for n in far)
open(B+'far.s','w').write(s); run(M+'mos-common-clang','-fno-lto','-c','-o',B+'far.o',B+'far.s')
open(B+'start.s','w').write('        .set BANK_CONST, %d\n        .set LVBANK, %d\n        .set WKBANK, %d\n        .set BANK_G0, %d\n'%(CONST,LV,WK,G0)+open('test/start.s').read())
run(M+'mos-common-clang','-fno-lto','-Isrc','-c','-o',B+'start.o',B+'start.s')
# the shared variables: eng.inc's names -> C's
E={}
for l in open('src/eng.inc'):
    m=re.match(r'(\w+)\s*=\s*\$([0-9A-F]+)\b',l)
    if m: E[m[1]]=int(m[2],16)
N=dict(let='let_',csc='csc_',lval='lval_',top='top_',rk='rk_',orack='orack_',rtile='rtile_',nrack='nrack_',full='full_',inbag='inbag_',onboard='onboard_',nerf='nerf_',wanted='wanted_',ntop='ntop_',simcut='simcut_',sub='sub_',thresh='thresh_',bestleave='bestl_',dsum='dsum_',out_bonus='outb_',lbase='lbase_',rmask='rmask_',e_limit='limit_',cutkeys='cutkeys_',e_short='short_',e_play='play_',e_wordbuf='word_',e_wordlen='wordn_')
L='ENTRY(reset)\n__rc0 = 0x00;\nINCLUDE imag-regs.ld\n'+''.join('%s = 0x%X;\n'%(c,E[a]) for c,a in N.items())
L+='PHDRS { '+' '.join('p%d PT_LOAD;'%i for i in range(8))+' }\nSECTIONS {\n'
for g in 0,1: L+='  .g%d 0x8000 : { %s } :p%d\n'%(g,' '.join('%s(.text .text.*)'%o for o in O[g]),g)
L+='  .fixed 0xE000 : { KEEP(*(.fix)) KEEP(*(.rodata.fix)) *(.text .text.*) } :p2\n  .pj 0xFFE0 : { KEEP(*(.placejmp)) } :p3\n  .vec 0xFFFA : { KEEP(*(.vec)) } :p4\n  .const 0xC000 : { *(.rodata .rodata.*) } :p5\n'
L+='  .data 0x6800 : { *(.data .data.*) . = ALIGN(256); __data_end = .; } :p6\n  .bss (NOLOAD) : { *(.bss .bss.* COMMON) __bss_end = .; } :p6\n  /DISCARD/ : { *(.init .init.* .fini .fini.* .call_main .comment .note.* .llvm_addrsig) }\n}\n'
open(B+'cart.ld','w').write(L); e='build/engine_%s.elf'%D
run(M+'mos-common-clang','-fno-lto','-nostartfiles','-T',B+'cart.ld','-Wl,--no-check-sections','-Wl,-Map='+B+'map','-o',e,B+'start.o',B+'far.o',*O[0],*O[1])
def sec(n): run(M+'llvm-objcopy','-O','binary','--only-section='+n,e,B+'sec'); return open(B+'sec','rb').read()
rom=bytearray(b'\xff'*(1<<20)); use=[]
def put(b,d,room,at=0):
    assert len(d)<=room,'%d bytes in %d'%(len(d),room); rom[b*8192+at:b*8192+at+len(d)]=d; use.append(len(d))
put(0,open('build/%s.nw'%D,'rb').read(),3*P*8192); put(LV,open('build/%s.lv8'%D,'rb').read(),4*8192); put(WK,open(C+'/build/%s.wk'%D,'rb').read(),(CONST-WK)*8192)
for n,b,r in ('.g0',G0,16384),('.g1',G1,16384),('.const',CONST,7936),('.fixed',127,0x1FE0): put(b,sec(n),r)
put(CONST,sec('.data'),256,0x1F00); put(127,sec('.pj'),26,0x1FE0); put(127,sec('.vec'),6,0x1FFA); put(125,open('build/tb_%s.e1'%D,'rb').read(),8192); put(123,open('build/tb_%s.e3'%D,'rb').read(),8192); put(124,open('build/tb_%s.e2'%D,'rb').read(),8192)
open('build/engine_%s.nes'%D,'wb').write(bytes.fromhex('4E45531A40005208 0000A009 00000000'.replace(' ',''))+rom)
sy=run(M+'llvm-nm',e); open('build/engine_%s.sym'%D,'w').write(sy); end=[int(l.split()[0],16) for l in sy.splitlines() if l.endswith('__bss_end')][0]
assert end<=0x7E00; print(D,'words, leaves, rated, C 1, C 2, constants, bank 127, data, ..:',use,'variables to $%X'%end)
