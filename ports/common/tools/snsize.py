# snsize.py: size of the SNES code at several mixes of optimization (engine, everything else)
import subprocess,os
from concurrent.futures import ThreadPoolExecutor
H=os.path.expanduser('~'); P=H+'/sources/dec24-consoles/magpie-snes/play'; M=H+'/sources/llvm-mos-dl/llvm-mos/bin/'; os.chdir(P)
B=[M+'mos-common-clang','-mcpu=mos65c02','-flto','-fno-jump-tables','-w','-I.','-DCLOCKS','-DCONSOLE_SNES','-DDICT_NWL23']
def go(m):
    e,o=m; d='build/t'+e+o; os.makedirs(d,exist_ok=True); obj=[]
    for f in open('files').read().split():
        n=d+'/'+os.path.basename(f)[:-2]+'.o'; obj.append(n); subprocess.run(B+[e if f.endswith(('engine.c','lex.c')) else o,'-c','-o',n,f],check=True)
    open(d+'/big.ld','w').write(open('link.ld').read().replace('LENGTH = 0xE000','LENGTH = 0x18000'))
    r=subprocess.run(B+[o,'-nostartfiles','-T',d+'/big.ld','-Wl,--no-check-sections','-o',d+'/m.elf','crt.s']+obj,capture_output=True,text=True)
    if r.returncode: return e,o,r.stderr[:300]
    s=subprocess.run([M+'llvm-size','-A',d+'/m.elf'],capture_output=True,text=True).stdout
    return e,o,[l.split()[:2] for l in s.splitlines() if l.startswith(('.text','.data','.bss'))]
with ThreadPoolExecutor(5) as x:
    for r in x.map(go,[('-O2','-Os'),('-O2','-Oz'),('-Os','-Os'),('-Os','-Oz'),('-Oz','-Oz')]): print(*r)
