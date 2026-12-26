# build.py DICT [-mine] [-test] [-o NAME]: build/NAME.lnx, a card of 512 KB, and build/NAME.sym. The resident part, the search's C, the sweep and the screens are linked one by one:
# the first says where its things stand, the others take them from it. -mine: the owner's choices to begin with. -test: test/uitest.c stands for the screens
import os,re,subprocess as sp,sys
a=sys.argv[1:]; D=a.pop(0); mine='-mine' in a; test='-test' in a; name=a[a.index('-o')+1] if '-o' in a else 'magpie_'+D+('_john' if mine else '')
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); M=os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/'); B='build/%s_'%name; CC=M+'mos-common-clang'
def run(*c):
    r=sp.run(c,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(c)[:500]+'\n'+(r.stdout+r.stderr)[:6000])
    if r.stderr.strip() and 'warning' in r.stderr: print(r.stderr[:1500])
    return r.stdout
E={}
for l in open('src/mem.h'):
    m=re.match(r'#define (\w+) (0x[0-9A-Fa-f]+|\d+)\b',l)
    if m: E[m[1]]=int(m[2],0)
F=['-mcpu=mos65c02','-Oz','-Wall','-Wno-misleading-indentation','-Wno-parentheses','-Wno-unused','-Wno-missing-braces','-Wno-dangling-else','-DDICT_'+D,'-Isrc']+(['-DMINE'] if mine else [])
inc='build/inc_'+name; os.makedirs(inc,exist_ok=True); open(inc+'/mem.inc','w').write(''.join('%s = $%X\n'%i for i in E.items())); open(inc+'/mem_gnu.inc','w').write(''.join('        .set %s, 0x%X\n'%i for i in E.items()))
def syms(e): return {l.split()[2]:int(l.split()[0],16) for l in run(M+'llvm-nm',e).splitlines() if len(l.split())==3 and l.split()[1] not in 'Uu'}
def sec(e,n):
    run(M+'llvm-objcopy','-O','binary','--only-section='+n,e,B+'sec'); return open(B+'sec','rb').read()
HEAD='__rc0 = 0;\nINCLUDE imag-regs.ld\n'; DISC='/DISCARD/ : { *(.init .init.* .fini .fini.* .call_main .comment .note.* .llvm_addrsig .deplibs) }\n'
RESTOP=E['REGION']; UIB=0x180     # the screens' variables, at the end of the resident part's room
def resident(ub,pb):
    ld=HEAD+'ENTRY(_start)\nUIBLOCKS = %d;\nPREPBLOCKS = %d;\n'%(ub,pb)+'SECTIONS {\n .text 0x200 : { KEEP(*(.boot)) *(.text .text.* .rodata .rodata.*) *(.data .data.*) }\n .bss (NOLOAD) : { __bss_start = .; *(.bss .bss.* COMMON .noinit .noinit.*) __bss_end = .; }\n __bss_size = %d - __bss_start;\n __uibss = %d;\n __stack = %d;\n '%(RESTOP,RESTOP-UIB,RESTOP-UIB)+DISC+'}\n'
    open(B+'res.ld','w').write(ld); run(CC,'-mcpu=mos65c02','-fno-lto','-I'+inc,'-c','-o',B+'kern.o','src/kern.s'); run(CC,*F,'-fno-lto','-c','-o',B+'res.o','src/res.c')
    run(CC,'-mcpu=mos65c02','-fno-lto','-nostartfiles','-Wl,--no-check-sections','-Wl,--no-gc-sections','-T',B+'res.ld','-o',B+'res.elf',B+'kern.o',B+'res.o'); return syms(B+'res.elf')
R=resident(17,10)
SK={k:v for k,v in R.items() if not k.startswith('__') and not k.startswith('.') and k not in ('_start',)}; SK={k:v for k,v in SK.items() if re.match(r'^([a-z]\w*|G)$',k) and k not in ('memset','memcpy','abort','irq','nmi','load','ld')}
def image(tag,files,org,zp,zpn,bss,bssn,end,entry,hid=0):
    keep=''; o=[]
    for f in files:
        q=B+tag+'_'+os.path.basename(f).rsplit('.',1)[0]+'.o'
        if f.endswith('.s'): run(CC,'-mcpu=mos65c02','-fno-lto','-I'+inc,'-c','-o',q,f)
        else: run(CC,*F,'-flto','-fnonreentrant','-c','-o',q,f)
        o.append(q)
    s='        .section .entry,"ax",@progbits\n        .globl _start\n_start: jmp %s\n'%entry+''.join('        .globl %s\n        .set %s, 0x%X\n'%(k,k,v) for k,v in SK.items()); open(B+tag+'_e.s','w').write(s); run(CC,'-mcpu=mos65c02','-fno-lto','-c','-o',B+tag+'_e.o',B+tag+'_e.s')
    ld=HEAD+'ENTRY(_start)\n'+keep+'MEMORY { zp : ORIGIN = %d, LENGTH = %d\n all : ORIGIN = 0, LENGTH = 65536 }\nSECTIONS {\n .zp.data (NOLOAD) : { __zd = .; *(.zp.data .zp.data.* .zp.rodata .zp.rodata.*) __zde = .; } >zp\n .zp.bss (NOLOAD) : { *(.zp.bss .zp.bss.* .zp .zp.* .zp.noinit .zp.noinit.*) } >zp\n'%(zp,zpn)+(' .lo %d : { *(.lo .lo.*) __lo_end = .; } >all\n'%E['LOCODE'] if tag=='prep' else '')+' .text %d : { KEEP(*(.entry)) *(.text .text.* .rodata .rodata.*) __text_end = .; } >all\n .data : { *(.data .data.*) } >all\n .scratch 0x4200 (NOLOAD) : { *(.scratch .scratch.*) __scratch_end = .; } >all\n'%org
    ld+=' .hid 0xFE00 (NOLOAD) : { *(.hid .hid.*) __hid_end = .; } >all\n .bss %d (NOLOAD) : { __bss_start = .; *(.bss .bss.* COMMON .noinit .noinit.*) __bss_end = .; } >all\n __bss_size = SIZEOF(.bss);\n __stack = %d;\n '%(bss,R['__stack'])+DISC+'}\n'
    open(B+tag+'.ld','w').write(ld); e=B+tag+'.elf'
    run(CC,'-mcpu=mos65c02','-flto','-Oz','-mlto-zp=%d'%(zpn),'-fnonreentrant','-nostartfiles','-Wl,--no-check-sections','-Wl,-Map='+B+tag+'.map','-T',B+tag+'.ld','-o',e,B+tag+'_e.o',*o)
    y=syms(e); zl=[k for k,v in y.items() if y['__zd']<=v<y['__zde'] and k[0]!='_']; assert y['__zd']==y['__zde'],('initialized in zero page',zl); t=sec(e,'.text'); d=sec(e,'.data') if '.data' in run(M+'llvm-readelf','-S',e) else b''
    lo=sec(e,'.lo') if tag=='prep' else b''; assert len(lo)<=3072,len(lo); print('low code: %d bytes of 3072'%len(lo)) if lo else 0
    assert not d.strip(b'\0'),tag+' has data that is not constant: %d bytes'%len(d)
    print('%s: %d bytes, scratch to %04X of %04X, variables %04X to %04X of %04X, high to %04X'%(tag,len(t),y.get('__scratch_end',0),E['PREPBSS'] if tag=='prep' else end,bss,y['__bss_end'],bss+bssn,y.get('__hid_end',0)))
    assert y.get('__scratch_end',0)<=(E['PREPBSS'] if tag=='prep' else end) and y['__bss_end']<=bss+bssn and y['__hid_end']<=0xFFF8 and org+len(t)<=end; return t,y,lo
prep,PY,LOW=image('prep',['src/eng.c','src/think.c'],E['PREP'],0x70,0x30,E['PREPBSS'],E['PREPBEND']-E['PREPBSS'],E['REGEND'],'prep')
ui,UY,_=image('ui',['test/uitest.c'] if test else ['src/app.c','src/view.c','src/saves.c','src/ee.s'],E['REGION'],0x40,0x30,R['__uibss'],UIB,E['REGEND'],'app')
bl=lambda n:(n+2047)//2048
assert bl(len(prep))<=E['BK_UI']-E['BK_PREP'] and bl(len(ui))<=E['BK_LEAVES']-E['BK_UI']; R=resident(bl(len(ui)),bl(len(prep))); res=sec(B+'res.elf','.text')
print('resident: %d bytes to %04X, variables %04X to %04X, stack from %04X'%(len(res),0x200+len(res),R['__bss_start'],R['__bss_end'],R['__stack'])); assert R['__bss_end']<=R['__stack']-0x60
# the sweep
K={}
for s in ('hits','nh','want','nerf','nseed'): K['_'+s]=R[s]
run('ca65','-g','-I',inc,'-o',B+'sweep.o','src/sweep.s','-l',B+'sweep.lst'); open(B+'sweep.cfg','w').write('SYMBOLS {\n'+''.join('%s: type = export, value = $%04X;\n'%i for i in K.items())+'}\nMEMORY { ZP: file = "", start = $A0, size = $60; M: file = %O, start = $3400, size = $C00, fill = yes; X: file = %O, start = $7D40, size = $C0, fill = yes; V: file = "", start = $7D00, size = $40; }\nSEGMENTS { ZEROPAGE: load = ZP, type = zp; ENTRY: load = M, type = ro; CODE: load = M, type = ro; EXTRA: load = X, type = ro; BSS: load = V, type = bss; }\n')
run('ld65','-C',B+'sweep.cfg','-Ln',B+'sweep.lbl','-m',B+'sweep.map','-o',B+'sweep.bin',B+'sweep.o'); sw=open(B+'sweep.bin','rb').read(); sg=re.findall(r'^(ENTRY|CODE|EXTRA|BSS)\s+(\w+)\s+(\w+)\s+(\w+)',open(B+'sweep.map').read(),re.M); print('sweep:',{a:int(z,16) for a,_,_,z in sg}); sw=sw[:3072]+b'\0'*64+sw[3072:]
# the card
c=bytearray(b'\xff'*524288); boot=open('trial/build/trial_cc.lnx','rb').read()[64:]; img=boot[:0xCB]+bytes([0,0xD3,0,0x88,0,2,len(res)&255,len(res)>>8])+res
def put(b,d,e): assert b*2048+len(d)<=e*2048,(b,len(d),e); c[b*2048:b*2048+len(d)]=d
put(0,img,E['BK_SWEEP']); put(E['BK_SWEEP'],sw,E['BK_LO']); put(E['BK_LO'],LOW,E['BK_PREP']); put(E['BK_PREP'],prep,E['BK_UI']); put(E['BK_UI'],ui,E['BK_LEAVES']); put(E['BK_LEAVES'],open('build/%s.lyl'%D,'rb').read(),E['BK_DICT']); w=open('build/%s.lyw'%D,'rb').read(); put(E['BK_DICT'],w,256)
h=bytearray(open('trial/build/trial_CSW24.lnx','rb').read()[:64]); h[4]=0; h[5]=8; h[60]=1; open('build/%s.lnx'%name,'wb').write(bytes(h)+bytes(c))
sw_={l.split()[2][1:]:int(l.split()[1],16) for l in open(B+'sweep.lbl')}
open('build/%s.sym'%name,'w').write(''.join('%04X %s\n'%(v,k) for k,v in list(R.items())+[('ui_'+k,v) for k,v in UY.items()]+[('prep_'+k,v) for k,v in PY.items()]+[('sw_'+k,v) for k,v in sw_.items()]))
print('build/%s.lnx: words %d blocks, %d free'%(name,len(w)//2048,206-len(w)//2048))
