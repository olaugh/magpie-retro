#!/usr/bin/env python3
"""build.py [NWL23|CSW24]: the demo ROM, build/demo.nes, and its symbols. C is compiled with llvm-mos in groups of 16 KB that take turns at $8000; what they say to each other
goes through bank 127: a name used in one group and defined in another is renamed in the object file, and a stub under the new name makes the call. Data and constants are always in
sight: constants at $C000, variables at $6000 (RAM bank 0)."""
import os,re,subprocess as sp,sys
D=os.path.dirname(os.path.abspath(__file__)); os.chdir(D); C=os.path.abspath('../../common'); M=os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/'); B='build/'; LEX=sys.argv[1] if len(sys.argv)>1 else 'CSW24'
GROUPS={'app':[B+'app.c','hint.c','keep.c'],'view':['view.c','panel.c','text.c','demo/main.c'],'eng':[C+'/engine.c'],'sim':[B+'sim.c'],'rev':[C+'/review.c',C+'/game.c',C+'/nerf.c'],'con':['fonts.c']}
CODE=['app','view','eng','sim','rev']; INOWN=('nerf',)      # whose constants stay with the code
TOFIXED=('.text.board_clear','.text.word_ok','.text.leave_after')        # the demo's C engine is a little longer than a group
CRAM=3          # the demo's C engine wants more variables than a bank holds: the constants are copied to RAM bank 3 and the rest of that bank is used too
BANKS=32; CONST=30; SCENES=10; BLEX=16
def run(*a):
    r=sp.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(a)+'\n'+r.stdout+r.stderr)
    return r.stdout
def sub(s,a,b): assert s.count(a)>=1,'app.c has changed: '+a; return s.replace(a,b)
os.makedirs(B,exist_ok=True); run('python3','-I','fonts.py'); run('python3','-I','gen_nmi.py')
# words that have room here
s=open(C+'/app.c').read(); s=sub(s,'#include "app.h"','#include "%s/app.h"'%C); s=sub(s,'#include "sim.h"','#include "%s/sim.h"'%C); s=sub(s,'"RACK A-Z"','"RACK A TO Z"'); s=sub(s,'"VOWELS 1ST"','"VOWELS&FIRST"'); s=sub(s,'"DARK"','"DARK THEME"'); s=sub(s,'"LIGHT"','"LIGHT THEME"'); s=sub(s,'"UNSEEN"','"UNSEEN TILES"')
for n in '1234': s=s.replace('"SIM %s PLY"'%n,'"SIM %s PL%s"'%(n,'Y' if n=='1' else 'IES'))
s=sub(s,'"SIMMING. B STOPS"','"SIMMING. HOLD B TO STOP"'); s=sub(s,'"ANALYZING. B STOPS"','"ANALYZING. HOLD B TO STOP"'); s=sub(s,'"SIM TURN "','"SIMMING TURN "'); s=re.sub(r'T\(" ITERS", ""\)','" ITERS"',s); s=sub(s,'#define INACCNAME "INACC"','#define INACCNAME "INACCURACY"')
# after a look at one turn the summary's words read their letters from the finished game's board again (common/app.c forgets it: see SCREEN.md)
s=sub(s,'static void after(void) {','static void lettersback(void) { u8 i, k; for (k = 0; k < 240; k++) if ((k & 15) != 15) let[0][k] = 0; for (i = 0; i < G.n; i++) { const Play *p = &G.t[i].p; u8 q = p->sq; if (p->dir <= DOWN) for (k = 0; k < p->len; k++, q += p->dir ? 16 : 1) if (p->t[k]) let[0][q] = p->t[k]; } }\nstatic void after(void) {')
s=sub(s,'review(msel ? sum.worst[msel - 1] : 0); tally();','review(msel ? sum.worst[msel - 1] : 0); lettersback(); rack_show(G.rack[you]); tally();')
open(B+'app.c','w').write(s)
s=open(C+'/sim.c').read(); a=s.index('#ifndef CONSOLE_GB'); s=s[:a]+s[s.index('#endif',a)+7:]; s=s.replace('#include "','#include "%s/'%C).replace(C+'/platform.h','platform.h'); open(B+'sim.c','w').write(s)
F=['-Oz','-w','-fno-lto','-DCLOCKS','-DNARROW','-DDEMO','-DMAXTOP=16','-DNOPOOL','-DDICT_'+LEX,'-I'+D,'-Idemo','-I'+C]
if not os.path.exists(B+'lex.bin'): print(run('python3','-I','demo/lex.py','/private/tmp/claude-501/nes/h/CSW24.txt','../../samplepos/game.gcg',B+'lex.bin'),end='')
if not os.path.exists(B+'g3.bin'):
    X=[]
    for f in ('engine','game','nerf','sim','review'): run('clang','-O2','-w','-DHOST','-DDICT_CSW24','-fpack-struct=1','-I'+C+'/host','-I'+C,'-c','-o',B+'h_%s.o'%f,C+'/%s.c'%f); X.append(B+'h_%s.o'%f)
    run('clang','-O2','-w','-DHOST','-DDICT_CSW24','-I'+C+'/host','-I'+C,'-o',B+'scene','demo/scene.c',*X); print(run(B+'scene',C+'/build/CSW24.gen.lex',C+'/build/CSW24.gen.lvs','../../samplepos/game.gcg',B),end='')
open(B+'banks.inc','w').write('        .set BANK_MAIN, 2\n        .set BANK_CONST, %d\n        .set CRAM, %d\n        .set BANK_LEX, %d\n        .set DATAROM, 0xDF00\n        .section .rodata.fix,"a",@progbits\n        .globl bank_scenes\nbank_scenes: .byte %d\n'%(CONST,CRAM,BLEX,SCENES))
P=[]; O={}
for g,fs in GROUPS.items():
    O[g]=[]
    for f in fs: o=B+os.path.basename(f)[:-2]+'.o'; O[g].append(o); P.append((f,sp.Popen([M+'mos-common-clang',*F,'-c','-o',o,f],stderr=sp.PIPE,text=True)))
    for f,p in P:
        e=p.communicate()[1]
        if p.returncode: sys.exit(f+'\n'+e)
    P=[]
run(M+'mos-common-clang','-fno-lto','-I'+D,'-I'+B,'-c','-o',B+'hw.o','hw.s')
# who calls whom
defs={}; und={}
for g,os_ in O.items():
    for o in os_:
        und[o]=set()
        for l in run(M+'llvm-nm',o).splitlines():
            t=l.split(); n=t[-1]; k=t[-2]
            if k=='U': und[o].add(n)
            elif k=='T': defs[n]=g
far=[]
for g,os_ in O.items():
    for o in os_:
        r=[n for n in und[o] if n in defs and defs[n]!=g]
        for n in r:
            if n not in far: far.append(n)
        if r: run(M+'llvm-objcopy',*['--redefine-sym=%s=far_%s'%(n,n) for n in r],o)
assert len(far)<128; far.sort()
s='        .section .fix,"ax",@progbits\n'+''.join('        .globl far_%s\nfar_%s: ldy #%d\n        jmp farcall\n'%(n,n,2*i) for i,n in enumerate(far))
hd=run(M+'llvm-nm',B+'hw.o'); s+='        .section .rodata.fix,"a",@progbits\n        .globl fargrp, faradr\nfargrp:'+''.join('        .byte %d, 0\n'%(0x80+2*CODE.index(defs[n])) for n in far)+'faradr:'+''.join('        .word %s\n'%n for n in far)
open(B+'far.s','w').write(s); run(M+'mos-common-clang','-fno-lto','-c','-o',B+'far.o',B+'far.s')
# main is reached through a stub too
L='ENTRY(reset)\n__rc0 = 0x00;\nINCLUDE imag-regs.ld\nPHDRS { '+' '.join('p%d PT_LOAD;'%i for i in range(12))+' }\nSECTIONS {\n'
allo=[o for os_ in O.values() for o in os_]; G_=''
for i,g in enumerate(CODE): G_+='  .g%d 0x8000 : { %s } :p%d\n'%(i,' '.join(['%s(%s)'%(o,'.text .text.*' if g!='eng' else ' '.join(x for x in re.findall(r'^(\.text\S*)',run(M+'llvm-size','-A',o),re.M) if x not in TOFIXED)) for o in O[g]]+['%s(.rodata .rodata.*)'%o for o in O[g] if os.path.basename(o)[:-2] in INOWN]),i)
L+=G_+'  .fixed 0xE000 : { KEEP(*(.fix)) KEEP(*(.rodata.fix)) *(.text .text.*) } :p8\n  .vec 0xFFFA : { KEEP(*(.vec)) } :p9\n'
L+='  .const 0xC000 : { *(.rodata .rodata.*) } :p10\n  .cbss (NOLOAD) : { *(.bss.crs .bss.arm .bss.abound .bss.asq) __cbss_end = .; } :p10\n  .page2 0x200 (NOLOAD) : { *(.bss.aleft .bss.pool) __page2_end = .; } :p10\n  .low 0x6F0 (NOLOAD) : { *(.bss.fit .bss.bit) __low_end = .; } :p10\n  .data 0x6000 : { __data_start = .; *(.data .data.*) } :p7\n  .bss (NOLOAD) : { *(.bss .bss.* COMMON .noinit .noinit.*) __bss_end = .; } :p7\n  /DISCARD/ : { *(.init .init.* .fini .fini.* .call_main .comment .note.* .llvm_addrsig) }\n}\n'
open(B+'link.ld','w').write(L)
run(M+'mos-common-clang','-fno-lto','-nostartfiles','-T',B+'link.ld','-Wl,--no-check-sections','-Wl,-Map='+B+'demo.map','-o',B+'demo.elf',B+'hw.o',B+'far.o',*allo)
def sec(n):
    run(M+'llvm-objcopy','-O','binary','--only-section='+n,B+'demo.elf',B+'sec'); return open(B+'sec','rb').read()
rom=bytearray(b'\0'*(BANKS*8192))
TAKEN=set()
def put(b,d,off=0,room=8192,what=''):
    for k in range((off+len(d)+8191)//8192): assert (b+k,off) not in TAKEN,'bank %d twice'%(b+k); TAKEN.add((b+k,off))
    assert len(d)<=room,'%s: %d of %d'%(what,len(d),room); rom[b*8192+off:b*8192+off+len(d)]=d
use=[]
for i,g in enumerate(CODE): d=sec('.g%d'%i); use.append('%s %d'%(g,len(d))); put(2*i,d,0,16384,g)
d=sec('.const'); use.append('constants %d'%len(d)); put(CONST,d,0,0x1F00,'constants'); d=sec('.data'); put(CONST,d,0x1F00,256,'data'); d=sec('.fixed'); use.append('bank 127 %d'%len(d)); put(BANKS-1,d,0,0x1FFA,'fixed'); put(BANKS-1,sec('.vec'),0x1FFA)
for i in range(4): put(SCENES+i,open(B+'g%d.bin'%i,'rb').read())
put(SCENES+4,open(B+'best.bin','rb').read()); put(SCENES+5,open(B+'kept.bin','rb').read()); d=open(B+'lex.bin','rb').read(); assert BLEX*8192+len(d)<=CONST*8192; put(BLEX,d,0,1<<20)
sy={}
for l in run(M+'llvm-nm',B+'demo.elf').splitlines(): t=l.split(); sy[t[-1]]=int(t[0],16)
assert sy['__bss_end']<=0x7E00 and sy['__cbss_end']<=0xE000-400 and sy['__page2_end']<=0x300 and sy['__low_end']<=0x800,'variables to %x, %x, %x'%(sy['__bss_end'],sy['__cbss_end'],sy['__low_end']); use.append('variables to $%X'%sy['__bss_end'])
open(B+'demo.sym','w').write(''.join('%s %x\n'%x for x in sorted(sy.items())))
open(B+'demo.nes','wb').write(bytes.fromhex('4E45531A%02X0052080000A00900000000'%(BANKS//2))+rom); print(', '.join(use),'; %d calls between banks'%len(far))
FN=''
for l in run(M+'llvm-readelf','-s','-W',B+'demo.elf').splitlines():     # for test/prof
    t=l.split()
    if len(t)==8 and t[3] in ('FUNC','NOTYPE') and t[6].isdigit() and int(t[6])<=6: FN+='%d %s %s\n'%(int(t[6])-1,t[1],t[7])
open(B+'demo.fun','w').write(FN)
