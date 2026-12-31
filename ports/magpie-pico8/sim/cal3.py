import subprocess,sys
sys.path.insert(0,'../p8')
exec(open('cal2.py').read().split("t('empty','')")[0])
T.append(('empty','',500))
for n in (13,14,15,16,17,18,20,25): t('all%d'%n,'for x in all(Q%d) do end'%n,200); 
for n in (3,8,17,30):
    for b in (1,2,3): t('allbrk%d_%d'%(n,b),'for x in all(Q%d) do if(x==%d)break end'%(n,b),200)
    t('allbody%d'%n,'for x in all(Q%d) do if(x==99)break end'%n,200)
    t('prbrk%d'%n,'for i,x in pairs(Q%d) do if(x==1)break end'%n,200)
    t('iprbrk%d'%n,'for i,x in ipairs(Q%d) do if(x==1)break end'%n,200)
for s in (1,2,3,4,5,7,8,9,15,16,17,30): t('sub%d'%s,'local x=sub(S,1,%d)'%s,200)
for s in (5,10,20,40): t('cat%d'%s,'local x=S..sub(S,1,%d)'%s,200)
t('tostrs','local x=tostr(S)',200); t('tostrb','local x=tostr(true)',200); t('tostr5','local x=tostr(12345.6)',200)
for q in ('0,1','28,5','30','31','34','0'): t('stat'+q,'local x=stat(%s)'%q,200)
def pr(n,x): t('P'+n,'print(%s)'%x,50)
pr('e','"",9,9,1')
for c in 'aMz19.': pr('def_'+c,'"%s",9,9,1'%c)
for c in (65,73,77,87,97,105,109,129,137,141,49,56,159): pr('cus%d'%c,'"\\14\\%d",9,9,1'%c)
pr('cus3','"\\14AAA",9,9,1'); pr('off','"\\14AAA",200,200,1'); pr('ctl','"\\^j38",9,9,1'); pr('ctlf','"\\fa",9,9,1'); pr('nopos','"\\^j38\\+iia"'); pr('num','12345,9,9,1'); pr('two','"aa",9,9,1'); pr('def15','"\\14a\\15b",9,9,1')
s=hdr+'S="" for i=1,30 do S..=chr(96+i%20+1) end for n in all{0,1,2,3,4,5,8,12,13,14,15,16,17,18,20,25,30} do _ENV["Q"..n]={} for i=1,n do add(_ENV["Q"..n],i) end end\npoke(0x5f2d,1) memcpy(0x5600,0,0x800)\n'
import cart,data
parts=[[T[0]]+T[1:][i::5] for i in range(5)]
for p,part in enumerate(parts):
    q=s
    for n,c,k in part: q+='go("%s",%s,function(n) for i=1,n do %s\n end end)\n'%(n,k,c)
    open('c3_%d.p8'%p,'w').write(data.p8(cart.font()).replace('-- data\n',q+'printh"DONE"\n'))
P=[subprocess.Popen([sys.executable,'runp8.py','c3_%d.p8'%p,'60'],stdout=subprocess.PIPE,text=True) for p in range(5)]
R={}
for p in P:
    e=None
    for l in p.communicate()[0].split('\n'):
        f=l.split('|')
        if len(f)<3:
            if l and l!='DONE': print('??',l)
            continue
        v=int(f[2])/65536*279620.27
        if e is None: e=(v-2*int(f[1]))
        R[f[0]]=(v-e)/int(f[1])-2
for g in ('all','pr','ipr','sub','cat','tos','stat','P'): print('  '.join('%s %.1f'%x for x in sorted(R.items()) if x[0].startswith(g) and not (g=='P' and x[0][0]!='P')))
