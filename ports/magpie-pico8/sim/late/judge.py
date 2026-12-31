# judge.py <part> <parts>: full MAGPIE's verdict on the 16 best static plays of each position (to the end of the game, about 1500 rounds each) -> judge_<part>.txt
import sys,subprocess,os,re
k,n=int(sys.argv[1]),int(sys.argv[2]); P=[l.rstrip('\n').split('|') for l in open('pos.txt')]; S=os.environ['MAGPIE']
idx=[i for i in range(len(P)) if i%n==k and i not in {int(l.split("|")[0]) for l in open("judged.txt")}]
for a in range(0,len(idx),4):
    ch=idx[a:a+4]
    cmd='set -lex NWL23 -leaves NWL23 -savesettings false -s1 equity -s2 equity -r1 all -r2 all -numplays 16 -threads 3 -poolshift 1.2 -plies 12 -sr rr -scondition none -it 24000\nset -pat NWL23 -pegadjust NWL23_pegadjust\n'
    for i in ch: b,r,_,_,_,s1,s2=P[i]; cmd+='cgp %s %s/ %s/%s 0;\ngenerate\nsim\nshmoves\n'%(b,r.split('/')[0],s1,s2)
    o=subprocess.run([os.path.join(S,'bin/magpie')],input=cmd+'quit\n',capture_output=True,text=True,cwd=S).stdout
    # the sim table is printed twice for each position: by sim and by shmoves
    T=re.split(r'Move +Lv +Sc Ig Wp',o)[1:]
    if len(T)!=2*len(ch): print('tables',len(T),len(ch)); open('bad%d.txt'%k,'w').write(o)
    for i,t in zip(ch,T[1::2]):
        R=[]
        for l in t.split('\n'):
            m=re.search(r'┃? +(\d+): (.*?) +(-?[\d.]+) +(-?[\d.]+) +(-?[\d.]+) +(\d+) +-?[\d.]+ +-?[\d.]+ +-?[\d.]+ +-?[\d.]+ *$',l)
            if m: R.append('%s;%s;%s;%s'%(m[2].strip(),m[3],m[4],m[5]))
        print(i,'/'.join(R).replace('\n',' '),sep='|',flush=True)
