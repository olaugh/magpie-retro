# sum.py DICT HZ names: seconds a turn (stats.py) as mean / median / 95% / worst: no blank, one, two, all turns as they come in games. In the directory of the b_... of run.sh
import sys,subprocess,re,os
d=sys.argv[1]; hz=float(sys.argv[2])
for n in sys.argv[3:]:
    o=subprocess.run(['python3','-I',os.path.join(os.path.dirname(os.path.abspath(__file__)),'stats.py'),n,f'{d}/freq.txt',str(hz)],stdin=open(f'b_{n}/out'),capture_output=True,text=True).stdout
    r=[]
    for k in ('no blank','one blank','two blanks','all'):
        m=re.search(re.escape(n)+r'\s+'+k+r'\s+\d+\s+mean (\S+)\s+median (\S+)\s+95% (\S+)\s+worst (\S+)',o); r.append('/'.join('%.2f'%float(x) if i or k!='all' else '%.3f'%float(x) for i,x in enumerate(m.groups())) if m else '-')
    print('%-14s'%n,' | '.join('%-24s'%x for x in r))
