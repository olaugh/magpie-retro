# build.py [CSW24|NWL23 ...] [-mine] [-seed N: every game the same, for test/emus.sh]: the game: build/magpie-DICT.pce (or magpie-mine-DICT.pce) and its symbols (.sym). C from here, src/ and common/ (llvm-mos) in three groups of four banks that take turns
# at $4000, calls between them through bank 0; the engine's assembly (ca65) from test/mk.sh's sources
import os,re,subprocess as sp,sys
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); C='common'; M=os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/'); CC=M+'mos-common-clang'; CPU='-mcpu=moshuc6280'
def run(*a):
    r=sp.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(a)[:600]+'\n'+r.stdout+r.stderr)
    return r.stdout
def eng():
    E={}
    for l in open('src/eng.inc'):
        m=re.match(r'(\w+)\s*=\s*\$([0-9A-F]+)\b',l)
        if m: E[m[1]]=int(m[2],16)
    N=dict(let='let_',csc='csc_',lval='lval_',top='top_',rk='rk_',orack='orack_',rtile='rtile_',nrack='nrack_',full='full_',inbag='inbag_',onboard='onboard_',nerf='nerf_',wanted='wanted_',ntop='ntop_',simcut='simcut_',sub='sub_',thresh='thresh_',bestleave='bestl_',dsum='dsum_',out_bonus='outb_',lbase='lbase_',rmask='rmask_',e_limit='limit_',cutkeys='cutkeys_',e_short='short_',e_play='play_',e_wordbuf='word_',e_wordlen='wordn_')
    return {c:E[a] for c,a in N.items()}
def build(D,mine,seed=None):
    name='magpie-'+('mine-' if mine else '')+('seed-' if seed else '')+D; B='build/g_%s_'%name; P={'NWL23':16,'CSW24':22}[D]; NW=32; LV=NW+3*P; WK=LV+4; CONST=5
    run('python3','-I','tools/patch.py',C+'/engine.c',B+'engine_n.c'); run('python3','-I','tools/cold.py',B+'engine_n.c',B+'cold.c')
    s=open(C+'/nerf.c').read(); assert s.count('u8 nerf; u16 nseed;')==1; open(B+'nerf.c','w').write(s.replace('u8 nerf; u16 nseed;','u16 nseed;'))
    s=open('game/sim.c').read(); a=s.index('#ifndef CONSOLE_GB'); open(B+'sim.c','w').write(s[:a]+s[s.index('#endif',a)+7:])       # board_stash is the assembly's
    GROUPS={'log':[B+'cold.c','game/game.c',B+'nerf.c',B+'sim.c','src/store.c','game/judge.c'],'view':['game/view.c','game/text.c','build/fonts1.c','build/fonts2.c'],'app':['game/app.c','src/bram.c','src/saves.c']}; AT={'log':6,'view':10,'app':14}
    F=[CPU,'-Oz','-w','-fno-lto','-ffunction-sections','-fdata-sections','-DCLOCKS','-DSIMSHOW','-DDICT_'+D,'-DARMS=6','-DMAXTOP=16','-DFEW=20','-Igame','-Isrc','-I'+C]+(['-DMINE'] if mine else [])+(['-DSEED='+seed] if seed else [])
    O={}; J=[]
    for g,fs in GROUPS.items():
        O[g]=[]
        for f in fs: o=B+os.path.basename(f)[:-2].replace(os.path.basename(B),'')+'.o'; O[g].append(o); J.append([CC,*F,'-c','-o',o,f])
    open(B+'start.s','w').write('        .set BANK_CONST, %d\n        .set LVBANK, %d\n        .set WKBANK, %d\n        .set BANK_MAIN, %d\n'%(CONST,LV,WK,AT['app'])+open('game/start.s').read()); J.append([CC,CPU,'-fno-lto','-Isrc','-Ibuild','-c','-o',B+'start.o',B+'start.s'])
    for k in range(0,len(J),3):
        R=[(a,sp.Popen(a,stderr=sp.PIPE,text=True)) for a in J[k:k+3]]
        for a,p in R:
            e=p.communicate()[1]
            if p.returncode: sys.exit(a[-1]+'\n'+e)
    # who calls whom
    defs={}; und={}
    for g,os_ in O.items():
        for o in os_:
            und[o]=set()
            for l in run(M+'llvm-nm',o).splitlines():
                t=l.split(); n=t[-1]; k=t[-2]
                if k=='U': und[o].add(n)
                elif k=='T': assert n not in defs,n; defs[n]=g
    far=[]
    for g,os_ in O.items():
        for o in os_:
            r=[n for n in sorted(und[o]) if n in defs and defs[n]!=g]; far+=[n for n in r if n not in far]
            if r: run(M+'llvm-objcopy',*['--redefine-sym=%s=far_%s'%(n,n) for n in r],o)
    assert len(far)<128; far.sort()
    open(B+'far.s','w').write('        .section .fix,"ax",@progbits\n'+''.join('        .globl far_%s\nfar_%s: ldy #%d\n        jmp farcall\n'%(n,n,2*i) for i,n in enumerate(far))+'        .section .rodata.fix,"a",@progbits\n        .globl fargrp, faradr\nfargrp:'+''.join('        .byte %d, 0\n'%AT[defs[n]] for n in far)+'faradr:'+''.join('        .word %s\n'%n for n in far)); run(CC,CPU,'-fno-lto','-c','-o',B+'far.o',B+'far.s')
    L='ENTRY(reset)\n__rc0 = 0x2000;\nINCLUDE imag-regs.ld\n'+''.join('%s = 0x%X;\n'%x for x in eng().items())+'PHDRS { '+' '.join('p%d PT_LOAD;'%i for i in range(10))+' }\nSECTIONS {\n'
    for i,g in enumerate(O): L+='  .g%d 0x4000 : { %s } :p%d\n'%(i,' '.join(('%s(.text .text.* .rodata .rodata.*)' if 'fonts' in o or 'nerf' in o else '%s(.text .text.*)')%o for o in O[g]),i)
    L+='  .fixed 0xE000 : { KEEP(*(.fix)) KEEP(*(.rodata.fix)) KEEP(*(.hw)) *(.text .text.*) } :p4\n  .pj 0xFFE0 : { KEEP(*(.placejmp)) } :p5\n  .vec 0xFFF6 : { KEEP(*(.vec)) } :p6\n  .const 0xC000 : { *(.rodata .rodata.*) } :p7\n'
    L+='  .data 0x2FB0 : { *(.data .data.*) . = ALIGN(16); __data_end = .; } :p8\n  .bss (NOLOAD) : { *(.bss .bss.* COMMON .noinit .noinit.*) __bss_end = .; } :p8\n  /DISCARD/ : { *(.init .init.* .fini .fini.* .call_main .comment .note.* .llvm_addrsig) }\n}\n'
    open(B+'cart.ld','w').write(L); e=B+'elf'
    run(CC,CPU,'-fno-lto','-nostartfiles','-T',B+'cart.ld','-Wl,--no-check-sections','-Wl,-Map='+B+'map','-o',e,B+'start.o',B+'far.o',*[o for x in O.values() for o in x])
    def sec(n): run(M+'llvm-objcopy','-O','binary','--only-section='+n,e,B+'sec'); return open(B+'sec','rb').read()
    rom=bytearray(b'\xff'*(1<<20)); use=[]
    def put(b,d,room,at=0,wrap=0,what=''):
        assert len(d)<=room,'%s: %d bytes in %d'%(what,len(d),room)
        if what: use.append('%s %d'%(what,len(d)))
        for i in range(0,len(d),8192):
            k=b+i//8192
            if k>127: k-=102
            rom[k*8192+at:k*8192+at+len(d[i:i+8192])]=d[i:i+8192]
    rd=lambda f: open(f,'rb').read()
    put(NW,rd('build/%s.nw'%D),3*P*8192); put(LV,rd('build/%s.lv8'%D),4*8192); put(WK,rd(C+'/build/%s.wk'%D),1<<18)
    for i,g in enumerate(O): put(AT[g],sec('.g%d'%i),32768,what=g)
    put(CONST,sec('.const'),0x1F00,what='constants'); put(CONST,sec('.data').ljust(64,b'\0'),64,0x1F00); put(0,sec('.fixed'),0x1FE0,what='bank 0'); put(0,sec('.pj'),22,0x1FE0); put(0,sec('.vec'),10,0x1FF6)
    for b,x in ((1,'e1'),(2,'e3'),(3,'e2'),(4,'tb')): put(b,rd('build/tb_%s.%s'%(D,x)),8192)
    sy=run(M+'llvm-nm',e); end=[int(l.split()[0],16) for l in sy.splitlines() if l.endswith('__bss_end')][0]; print(name+':',', '.join(use)+', variables to $%X of $4000, %d far'%(end,len(far)))
    if end>0x4000: sys.exit('%d bytes of RAM too many'%(end-0x4000))
    open('build/%s.pce'%name,'wb').write(rom); open('build/%s.sym'%name,'w').write(sy)
v=sys.argv[1:]; seed=None
if '-seed' in v: i=v.index('-seed'); seed=v[i+1]; del v[i:i+2]
for D in [x for x in v if x[0]!='-'] or ['CSW24','NWL23']: build(D,'-mine' in v,seed)
