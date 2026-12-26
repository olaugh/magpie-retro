# regcheck.py X.asm.. -- SOURCES: what SDCC made for the Game Boy. SDCC 4.6 at times keeps a value in HL (or in what a call may change) across an "ldhl sp,#n" or a call that
# puts something else there, and uses it afterwards. This follows every path of each function and reports a register that is read as a value though one of those has destroyed
# it. The sources are there for what each function returns. Fails if there is anything to report
import sys,re
rets={}; ext={}; own={}      # what a function returns, in bytes; static ones by their file
A=sys.argv[1:]; SRC=A[A.index('--')+1:] if '--' in A else []; A=A[:A.index('--')] if '--' in A else A; wrong=0
for f in SRC:
    for m in re.finditer(r'\b(static\s+)?(?:const\s+)?(void|u8|s8|u16|s16|u32|s32|addr|char|Best|int)\s*(\*?)\s*(\w+)\s*\([^;{()]*\)\s*(?:FAR|BANKED|NONBANKED)?\s*[;{]',open(f).read()):
        (own.setdefault(f.split('/')[-1].split('.')[0],{}) if m[1] else ext)[m[4]]=2 if m[3] else {'void':0,'u8':1,'s8':1,'char':1,'u16':2,'s16':2,'int':2,'Best':2}.get(m[2],4)
lib={'__mulint':2,'__divsint':2,'__divuint':2,'__moduint':2,'__modsint':2,'__divuchar':2,'__moduchar':2,'__divschar':2,'__modschar':2,'__mullong':4,'__divslong':4,'__divulong':4,'__modslong':4,'__modulong':4,'__divuschar':2,'__muluchar':2,'__mulschar':2,'__modsuchar':2,'__moduschar':2}
R=tuple('abcdehl'); nohit=set()
def run(fn,ins,labels,out):
    seen={}; work=[(0,{r:0 for r in R},())]; hits={}
    if fn is None: return
    while work:
        i,st,stk=work.pop()
        while i<len(ins):
            key=i; cur=tuple(st[r] for r in R); old=seen.get(key)
            if old is not None:
                j=tuple(a or b for a,b in zip(old,cur))
                if j==old: break
                seen[key]=j; st=dict(zip(R,j))
            else: seen[key]=cur
            st=dict(st); n,t=ins[i]; op,_,a=t.partition(' '); a=a.replace(' ',''); args=a.split(',') if a else []
            def rd(rs,what=('call','sp')):
                for r in rs:
                    if st.get(r) in what: hits.setdefault((n,r),(t,st[r]))
            i+=1
            mem=re.findall(r'\((hl|bc|de)[+-]?\)',a)
            for m in mem: rd(m,('call',))
            if op=='ldhl': st['h']=st['l']='sp'
            elif op=='ld':
                d,s=args[0],args[1]
                if d in R: st[d]=st[s] if s in R else 0
                elif d in('hl','bc','de'): st[d[0]]=st[d[1]]=0
                elif s in R and s!='a': rd(s,('call',))
                elif s=='a': rd('a',('call',))
            elif op in('add','adc','sub','sbc','and','or','xor','cp'):
                if op=='add' and args[0]=='sp': 
                    k=int(args[1].strip('#'),0); stk=stk[k:] if k>0 else (0,)*(-k)+stk
                elif args[0]=='hl':     # each byte of the sum is as good as what went into it: only what is used later counts
                    o=args[1] if args[1] in('bc','de','hl') else None; hi=(st['h'],st[o[0]] if o else 0); lo=(st['l'],st[o[1]] if o else 0); k=lambda q: 'call' if 'call' in q else 0
                    st['l']=k(lo); st['h']=k(lo+hi)
                else:
                    s=args[-1]
                    if not(s=='a' and op in('xor','sbc','sub')) :
                        rd('a'); rd(s if s in R else '')
                    if op!='cp': st['a']=0
            elif op in('inc','dec','rl','rr','rlc','rrc','sla','sra','srl','swap','bit','set','res'):
                s=args[-1]
                if s=='sp': stk=stk[1:] if op=='inc' else (0,)+stk; continue
                if s in R: rd(s)
                elif s in('hl','bc','de'): rd(s,('call',))
            elif op in('rla','rlca','rra','rrca','cpl','daa'): rd('a')
            elif op=='push':
                p={'af':'a?'}.get(a,a); stk=(st.get(p[1],0),st.get(p[0],0))+stk
            elif op=='pop':
                p=a; lo,hi=(stk+(0,0))[:2]; stk=stk[2:]
                if p=='af': st['a']=hi
                else: st[p[1]]=lo; st[p[0]]=hi
            elif op=='call':
                name=a.split(',')[-1]
                if name.startswith('___sdcc_bcall'): 
                    k=i-2; name='?'
                    while k>=0:
                        m=re.match(r'ld hl,\s*#_(\w+)',ins[k][1].replace('# ','#'))
                        if m: name='_'+m[1]; break
                        k-=1
                nm=name.lstrip('_'); sz=rets.get(nm); 
                if sz is None: sz=lib.get(name[1:] if name[1:] in lib else '__'+nm,4)
                if sz==4 and nm not in rets: nohit.add(name)
                for r in 'hl': st[r]='call'
                st['d']=st['e']=0 if sz==4 else 'call'; st['b']=st['c']=0 if sz>=2 else 'call'; st['a']=0 if sz!=0 else 'call'
            elif op in('jr','jp'):
                if a=='(hl)' or a=='hl': break
                tgt=args[-1]
                if tgt in labels: work.append((labels[tgt],st,stk))
                if len(args)==1: break
            elif op=='ret': 
                if not a: break
    for (n,r),(t,k) in sorted(hits.items()): out.append((fn,n,r,k,t))
for f in A:
    rets={**ext,**own.get(f.split('/')[-1].split('.')[0],{})}; out=[]; fn=None; ins=[]; lab={}
    for n,l in enumerate(open(f,errors='replace'),1):
        s=l.split(';')[0].rstrip()
        if not s.strip(): continue
        m=re.match(r'^(_\w+)::?$',s)
        if m: run(fn,ins,lab,out); fn=m[1]; ins=[]; lab={}; continue
        m=re.match(r'^(\w+\$)::?(.*)$',s)
        if m: lab[m[1]]=len(ins); s=m[2]
        t=re.sub(r'\s+',' ',s).strip()
        if t and not t.startswith('.') and '=' not in t: ins.append((n,t))
        elif t.startswith('.db') : ins.append((n,'nop'))
    run(fn,ins,lab,out)
    for h in out: wrong+=1; print('%s: %s, line %d: register %s is used after %s: %s'%(f.split('/')[-1],h[0][1:],h[1],h[2],'a call' if h[3]=='call' else 'ldhl sp',h[4]))
if wrong: print('the compiler has gone wrong here: write that line of C another way'); sys.exit(1)
