# fix.py <judge folder>: judge.py pairs tables with positions wrongly when one position of its four has none ("tables" lines): judges those one at a time
import sys,os,subprocess
os.chdir(sys.argv[1]); P=open('pos.txt').read().split('\n')[:-1]; redo=[]; keep={}
for k in 0,1:
    idx=[i for i in range(len(P)) if i%2==k]; L=open('judge_%d.txt'%k).read().split('\n'); bad=set()
    for l in L:
        if l.startswith('tables'): pend=True
        elif '|' in l:
            i=int(l.split('|')[0])
            if 'pend' in dir() and pend: bad.add(idx.index(i)//4); pend=False
    drop={idx[j] for c in bad for j in range(4*c,min(4*c+4,len(idx)))}
    redo+=sorted(drop); keep[k]=[l for l in L if '|' in l and int(l.split('|')[0]) not in drop]
    pend=False
src=open('judge.py').read()
a=src.index('idx=['); b=src.index('for a in range')
src=src[:a]+'idx=%r\n'%redo+src[b:].replace('len(idx),4','len(idx),1').replace('idx[a:a+4]','idx[a:a+1]').replace("'bad%d.txt'%k","'bad_fix.txt'")
open('judge_fix.py','w').write(src)
out=subprocess.run(['python3','judge_fix.py','0','1'],capture_output=True,text=True).stdout
got={int(l.split('|')[0]):l for l in out.split('\n') if '|' in l}
for k in 0,1:
    os.rename('judge_%d.txt'%k,'judge_%d.orig'%k)
    open('judge_%d.txt'%k,'w').write('\n'.join(keep[k]+[got[i] for i in sorted(got) if i%2==k])+'\n')
print(sys.argv[1],'redone',len(redo),'got',len(got),'none for',sorted(set(redo)-set(got)))
