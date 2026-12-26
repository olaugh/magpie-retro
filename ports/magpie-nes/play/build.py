#!/usr/bin/env python3
"""build.py [NWL23|CSW24 ...]: the whole game: build/magpie_DICT.nes, its symbols (.sym) and functions (.fun). C from common/ and ../screen (llvm-mos, groups of 16 KB that take turns
at $8000, calls between them through bank 127), the engine's assembly from ../engine/src (ca65). What is changed in common's files is changed here, in copies; the build stops if the
text to be changed is no longer there. PLAY.md has the map of the banks"""
import os,re,subprocess as sp,sys
D=os.path.dirname(os.path.abspath(__file__)); os.chdir(D); C=os.path.abspath(os.environ.get('COMMON','../../common')); S='../screen/'; EN='../engine/'; M=os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/'); TABN='2'
def run(*a,cwd=None):
    r=sp.run(a,capture_output=True,text=True,cwd=cwd)
    if r.returncode: sys.exit(' '.join(a)[:600]+'\n'+r.stdout+r.stderr)
    return r.stdout
def sub(s,a,b,n=1):
    if s.count(a)!=n: sys.exit('common/ has changed: "%s" is there %d times, not %d'%(a[:100],s.count(a),n))
    return s.replace(a,b)
def cutout(s,a,b,new): i=s.find(a); j=s.find(b,i+1); assert i>=0 and j>0 and s.find(a,i+1)<0,a; return s[:i]+new+s[j:]
def app_c(out):
    s=open(C+'/app.c').read()
    for h in ('app.h','sim.h'): s=sub(s,'#include "%s"'%h,'#include "%s/%s"'%(C,h))
    # words that have room here
    for a,b in (('"RACK A-Z"','"RACK A TO Z"'),('"DARK"','"DARK THEME"'),('"LIGHT"','"LIGHT THEME"'),('"UNSEEN"','"UNSEEN TILES"'),('"SIMMING. B STOPS"','"SIMMING. HOLD B TO STOP"'),('"ANALYZING. B STOPS"','"ANALYZING. HOLD B TO STOP"'),('"SIM TURN "','"SIMMING TURN "'),('T(" ITERS", "")','" ITERS"')): s=sub(s,a,b)
    for n in '1234': s=s.replace('"SIM %s PLY"'%n,'"SIM %s PL%s"'%(n,'Y' if n=='1' else 'IES'))
    s=s.replace('#define INACCNAME "INACC"','#define INACCNAME "INACCURACY"')
    # the engine's assembly looks at the pad's own bits: B is 0x40
    s=sub(s,'cutkeys = K_B;','cutkeys = 0x40;')
    s=s.replace('MUST COVER THE CENTRE','MUST COVER THE CENTER')
    # the small board goes up before the analysis takes the tiles off it
    s=sub(s,'phase = 1; for (i = 0; i < G.n; i++)','phase = 1; v_side(); for (i = 0; i < G.n; i++)')
    s=sub(s,'focus = F_NONE; v_sq(cur); hl = 0; done = todo = 0;','focus = F_NONE; v_sq(cur); v_rack(); hl = 0; done = todo = 0;')      # the bar under a chosen tile goes
    # the options menu stays while its lines are changed, and a change of colors, which draws all again, keeps the message
    s=sub(s,'if (was != P_TITLE) show(was);','if (was != P_TITLE && !inopt) show(was);',2)
    s=sub(s,'static void options(void) { u8 k = 0; inopt = 1;','static void options(void) { u8 k = 0, was = side; inopt = 1;'); s=sub(s,'else break; } inopt = 0;  }','else break; } inopt = 0; if (was != P_TITLE) show(was); }')
    s=sub(s,'light ^= 1; v_theme(); v_keep();','light ^= 1; mitem[1] = tnames[light]; v_theme(); if (side != P_TITLE) { if (np || focus == F_RACK) preview(); else v_msg("YOUR TURN", 1); } v_keep();')
    # a table drawn anew costs a second, about a third of a sample: every five seconds will do
    s=sub(s,'(u16)(v_ticks() - t) > 90)','(u16)(v_ticks() - t) > 300)')
    # the machine's turn, with time limits
    s=cutout(s,'static void magpie(void)','/* ---- looking back ---- */','#include "magpie.h"\n'); open(out,'w').write(s)
def eng_names():
    E={}
    for l in open(EN+'src/eng.inc'):
        m=re.match(r'(\w+)\s*=\s*\$([0-9A-F]+)\b',l)
        if m: E[m[1]]=int(m[2],16)
    N=dict(let='let_',csc='csc_',lval='lval_',top='top_',rk='rk_',orack='orack_',rtile='rtile_',nrack='nrack_',full='full_',inbag='inbag_',onboard='onboard_',nerf='nerf_',wanted='wanted_',ntop='ntop_',simcut='simcut_',sub='sub_',thresh='thresh_',bestleave='bestl_',dsum='dsum_',out_bonus='outb_',lbase='lbase_',rmask='rmask_',e_limit='limit_',cutkeys='cutkeys_',e_short='short_',e_play='play_',e_wordbuf='word_',e_wordlen='wordn_')
    r={c:E[a] for c,a in N.items()}; r.update(ckon=0x67B1,ckfr=0x67B2,cks=0x67B3,latch=0x67B5); return r
def build(LEX):
    B='build/%s/'%LEX; os.makedirs(B,exist_ok=True); P={'NWL23':16,'CSW24':22}[LEX]; LV=3*P; WK=LV+4; CONST=116
    GROUPS={'app':[B+'app.c',S+'hint.c','keep.c','main.c'],'view':[S+'view.c',S+'panel.c',S+'text.c'],'eng':[B+'cold.c',C+'/game.c',B+'nerf.c'],'sim':[B+'sim.c'],'rev':[C+'/review.c']}
    AT={'app':106,'view':108,'eng':118,'sim':120,'rev':110}; INOWN=('nerf',)
    app_c(B+'app.c')
    for a in (('patch.py',C+'/engine.c',B+'engine_n.c'),('cold.py',B+'engine_n.c',B+'cold.c'),('simc.py',C+'/sim.c',B+'sim.c')): run('python3','-I',EN+'tools/'+a[0],*a[1:])
    open(B+'nerf.c','w').write(sub(open(C+'/nerf.c').read(),'u8 nerf; u16 nseed;','u16 nseed;'))
    # the engine's assembly
    for f in ('gen','e2','set'): run('ca65','-D',LEX,'-D','TABN='+TABN,'-I',EN+'src','-o',B+f+'.o',EN+'src/%s.s'%f)
    run('ca65','-D',LEX,'-D','TABN='+TABN,'-I',EN+'src','-o',B+'tbo.o',EN+'test/tb.s'); open(B+'tb.cfg','w').write(open(EN+'test/tb.cfg').read().replace('build/tb',B+'tb')); run('ld65','-C',B+'tb.cfg','-m',B+'tb.map','-Ln',B+'tb.lbl',B+'gen.o',B+'e2.o',B+'set.o',B+'tbo.o')
    # bank 127: the screen's, and the engine's
    src=open(S+'fonts.c').read(); font=lambda n:[int(x,0) for x in re.findall(r'0x[0-9a-fA-F]+|\d+',re.sub(r'/\*.*?\*/','',re.search(r'\b%s\[[^\]]*\]\s*=\s*\{(.*?)\}'%n,src,re.S)[1],flags=re.S))]
    f7,w7=font('font7'),font('font7w'); ch=[ord(c)-32 for c in '0123456789:']; open(B+'ckfont.inc','w').write('ck_font: .byte '+','.join(str(x) for c in ch for x in f7[c*8:c*8+8])+'\nck_wid: .byte '+','.join(str(w7[c]) for c in ch)+'\n')
    open(B+'banks.inc','w').write('        .set GAME, 1\n        .set MAING, 0\n        .set BANK_MAIN, %d\n        .set BANK_CONST, %d\n        .set DATAROM, 0xDF00\n'%(AT['app'],CONST))
    open(B+'e127.s','w').write('        .set BANK_CONST, %d\n        .set LVBANK, %d\n        .set WKBANK, %d\n        .include "bank127.s"\n'%(CONST,LV,WK))
    F=['-Oz','-w','-fno-lto','-ffunction-sections','-fdata-sections','-DGAME','-DCLOCKS','-DNARROW','-DMAXTOP=16','-DFEW=12','-DDICT_'+LEX,'-I'+D,'-I'+EN+'src','-I'+S,'-I'+C]
    O={}; J=[]; 
    for g,fs in GROUPS.items():
        O[g]=[]
        for f in fs: o=B+os.path.basename(f)[:-2]+'.o'; O[g].append(o); J.append((f,[M+'mos-common-clang',*F,'-c','-o',o,f]))
    J.append((S+'fonts.c',[M+'mos-common-clang',*F,'-c','-o',B+'fonts.o',S+'fonts.c'])); J+= [(a,[M+'mos-common-clang','-fno-lto','-I'+B,'-I'+S,'-I'+EN+'src','-c','-o',B+o,a]) for a,o in ((S+'hw.s','hw.o'),(B+'e127.s','e127.o'))]
    for k in range(0,len(J),2):
        R=[(f,sp.Popen(a,stderr=sp.PIPE,text=True)) for f,a in J[k:k+2]]
        for f,p in R:
            e=p.communicate()[1]
            if p.returncode: sys.exit(f+'\n'+e)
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
            r=[n for n in sorted(und[o]) if n in defs and defs[n]!=g]
            far+=[n for n in r if n not in far]
            if r: run(M+'llvm-objcopy',*['--redefine-sym=%s=far_%s'%(n,n) for n in r],o)
    assert len(far)<128; far.sort()
    s='        .section .fix,"ax",@progbits\n'+''.join('        .globl far_%s\nfar_%s: ldy #%d\n        jmp farcall\n'%(n,n,2*i) for i,n in enumerate(far))
    s+='        .section .rodata.fix,"a",@progbits\n        .globl fargrp, faradr\nfargrp:'+''.join('        .byte %d, 0\n'%(0x80+AT[defs[n]]) for n in far)+'faradr:'+''.join('        .word %s\n'%n for n in far)
    open(B+'far.s','w').write(s); run(M+'mos-common-clang','-fno-lto','-c','-o',B+'far.o',B+'far.s')
    allo=[o for os_ in O.values() for o in os_]
    L='ENTRY(reset)\n__rc0 = 0x00;\nINCLUDE imag-regs.ld\n'+''.join('%s = 0x%X;\n'%x for x in eng_names().items())+'PHDRS { '+' '.join('p%d PT_LOAD;'%i for i in range(12))+' }\nSECTIONS {\n'
    for i,g in enumerate(O): L+='  .g%d 0x8000 : { %s } :p%d\n'%(i,' '.join(['%s(.text .text.*)'%o for o in O[g]]+['%s(.rodata .rodata.*)'%o for o in O[g] if os.path.basename(o)[:-2] in INOWN]),i)
    L+='  .fixed 0xE000 : { KEEP(*(.fix)) KEEP(*(.rodata.fix)) *(.text .text.*) } :p8\n  .pj 0xFFE0 : { KEEP(*(.placejmp)) } :p9\n  .vec 0xFFFA : { KEEP(*(.vec)) } :p9\n  .const 0xC000 : { *(.rodata .rodata.*) } :p10\n'
    L+='  .hole 0x6752 (NOLOAD) : { %spanel.o(.bss.words) %skeep.o(.bss.ck) __hole_end = .; } :p7\n'%(B,B)      # between the engine's places, up to its e_play at 0x6780
    L+='  .data 0x6800 : { __data_start = .; *(.data .data.*) __data_end = .; } :p7\n  .bss (NOLOAD) : { *(.bss .bss.* COMMON .noinit .noinit.*) __bss_end = .; } :p7\n  /DISCARD/ : { *(.init .init.* .fini .fini.* .call_main .comment .note.* .llvm_addrsig) }\n}\n'
    open(B+'link.ld','w').write(L); elf=B+'magpie.elf'
    run(M+'mos-common-clang','-fno-lto','-nostartfiles','-T',B+'link.ld','-Wl,--no-check-sections','-Wl,-Map='+B+'magpie.map','-o',elf,B+'hw.o',B+'e127.o',B+'far.o',B+'fonts.o',*allo)
    def sec(n): run(M+'llvm-objcopy','-O','binary','--only-section='+n,elf,B+'sec'); return open(B+'sec','rb').read()
    rom=bytearray(b'\xff'*(1<<20)); used={}; use=[]
    def put(b,d,room,at=0,what=''):
        assert len(d)<=room,'%s: %d bytes in %d'%(what,len(d),room)
        for k in range((at+len(d)+8191)//8192):
            for q in used.get(b+k,[]): assert not(q[0]<min(8192,at+len(d)-8192*k) and (at if not k else 0)<q[1]),'bank %d twice: %s'%(b+k,what)
            used.setdefault(b+k,[]).append((at if not k else 0,min(8192,at+len(d)-8192*k)))
        rom[b*8192+at:b*8192+at+len(d)]=d
        if what: use.append('%s %d'%(what,len(d)))
    put(0,open(EN+'build/%s.nw'%LEX,'rb').read(),3*P*8192); put(LV,open(EN+'build/%s.lv8'%LEX,'rb').read(),4*8192); put(WK,open(C+'/build/%s.wk'%LEX,'rb').read(),(106-WK)*8192)
    for i,g in enumerate(O): put(AT[g],sec('.g%d'%i),16384,0,g)
    put(CONST,sec('.const'),7936,0,'constants'); put(CONST,sec('.data').ljust(256,b'\0'),256,0x1F00,'data'); put(127,sec('.fixed'),0x1FE0,0,'bank 127'); put(127,sec('.pj'),26,0x1FE0); put(127,sec('.vec'),6,0x1FFA)
    for b,e in ((125,'e1'),(123,'e3'),(124,'e2')): put(b,open(B+'tb.'+e,'rb').read(),8192)
    sy={}
    for l in run(M+'llvm-nm',elf).splitlines(): t=l.split(); sy[t[-1]]=int(t[0],16)
    if sy['__bss_end']>0x7E00: sys.exit('variables to $%X, %d too many'%(sy['__bss_end'],sy['__bss_end']-0x7E00))
    assert sy['__hole_end']==0x6780,hex(sy['__hole_end'])
    use.append('variables to $%X of $7E00'%sy['__bss_end']); open('build/magpie_%s.sym'%LEX,'w').write(''.join('%s %x\n'%x for x in sorted(sy.items()))); open('build/magpie_%s.nes'%LEX,'wb').write(bytes.fromhex('4E45531A400052080000A00900000000')+rom)
    FN=''; fb={i+1:AT[g] for i,g in enumerate(O)}
    for l in run(M+'llvm-readelf','-s','-W',elf).splitlines():
        t=l.split()
        if len(t)==8 and t[3] in ('FUNC','NOTYPE') and t[6].isdigit() and int(t[6])<=6: FN+='%d %s %s\n'%(fb.get(int(t[6]),127),t[1],t[7])
    open('build/magpie_%s.fun'%LEX,'w').write(FN); print(LEX+':',', '.join(use)+'; %d calls between groups'%len(far))
if __name__=='__main__':
    run('python3','-I',S+'gen_nmi.py')
    for x in sys.argv[1:] or ['NWL23','CSW24']: build(x)
