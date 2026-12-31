import subprocess,sys
hdr=open('cal.lua').read()
T=[]
def t(n,c,k=500): T.append((n,c,k))
t('empty','')
for n,c in [('loadnil?','local x,y'),('opidx','t[a-b]+=1'),('gettabh','local x=h.x'),('getg','local x=g'),('setup','u=a'),('ifle','if a<=b then end'),('iftest','if a then end'),('ifelse2','if b<a then local x=1 else local x=2 end'),('call0','lf()'),('callv0','gv()'),('newtab3','local x={a,b,c}'),('closure','local function x() end'),('concat3','local x=sa..sb..sa'),('concat5','local x=sa..sb..sa..sa..sa'),('ltstr','if sa<sb then end'),('max','local x=max(a,b)'),('flr','local x=flr(a)'),('ceil','local x=ceil(a)'),('rnd','local x=rnd(a)'),('rndt8','local x=rnd(q8)'),('fpeek','local x=peek(a)'),('fpeek42','local x=peek4(0,2)'),('fpeek8','local x=peek(a,8)'),('fpoke','poke(0x8000,a)'),('btnp0','local x=btnp()'),('sub','local x=sub(s30,3,9)'),('chr3','local x=chr(65,66,67)'),('chr1','local x=chr(65)'),('type','local x=type(a)'),('for8','for j=1,8 do end'),('for3','for j=1,3 do end'),('foreach0','foreach(e,lf)'),('foreach3','foreach(t,lf)'),('foreach8','foreach(q8,lf)'),('cocreate','local x=cocreate(lf)'),('self','h:m()'),('xx2','local x=tt[1][2]'),('cls','cls()'),('memset100','memset(0x2000,0,100)'),('dget','local x=dget(1)'),('pal','pal(0,129,1)'),('countnil','local x=count(t)'),('unpack8','local x=unpack(q8)'),('unp0','gv(unpack(e))'),('gvunpack8','gv(unpack(q8))'),('gvt','gv(t[1],t[2])'),('seltop','local x=(gf3(a,b,c))'),('gvall','gv(gf3(a,b,c))'),('ifand','if a>b and b>c then end'),('ifor','if a>b or b>c then end'),('notval','local x=not a'),('memcpy0','memcpy(0x2000,0x6000,0)'),('memcpy1','memcpy(0x2000,0x6000,1)'),('memcpy7','memcpy(0x2000,0x6000,7)'),('poke44','poke4(0x8000,a,b,c,a)'),('assert','assert(a)'),('ti','local x=min(a)'),('tbl','local x=#e'),('eqnil','if a==nil then end'),('neg1','local x=-1'),('sp0','local x=split""'),('spa','local x=split"abc"'),('spd','local x=split("12.34,5")'),('spsep','local x=split("ab cd"," ")'),('spf','local x=split("ab,cd",",",false)')]: t(n,c)
for n in (0,1,2,3,4,5,8,12,30): t('all%d'%n,'for x in all(Q%d) do end'%n,200); t('pairs%d'%n,'for i,x in pairs(Q%d) do end'%n,200); t('ipairs%d'%n,'for i,x in ipairs(Q%d) do end'%n,200)
for n in (1,2,5,8,12): t('deliend%d'%n,'add(Q%d,1) deli(Q%d)'%(n,n),200); t('adddel_1_%d'%n,'add(Q%d,1,1) deli(Q%d)'%(n,n),200); t('delifirst%d'%n,'add(Q%d,1) deli(Q%d,1)'%(n,n),200);t('delimid%d'%n,'add(Q%d,1) deli(Q%d,%d)'%(n,n,n),200); t('del_v%d'%n,'add(Q%d,-7,1) del(Q%d,-7)'%(n,n),200); t('del_e%d'%n,'add(Q%d,-7) del(Q%d,-7)'%(n,n),200); t('del_no%d'%n,'del(Q%d,-7)'%n,200); t('count%d'%n,'local x=count(Q%d)'%n,200); t('countv%d'%n,'local x=count(Q%d,1)'%n,200)
for k in range(1,6): t('resume_y%d'%k,'local x=cocreate(function() for i=1,%d do yield() end end) for i=1,%d do coresume(x) end'%(k,k+1),100)
for w,h in ((1,1),(2,1),(4,1),(8,1),(9,1),(16,1),(17,1),(24,1),(1,2),(1,8),(1,64),(6,6),(12,12),(13,3),(3,13),(5,5),(110,20),(127,8)): t('rf%dx%d'%(w,h),'rectfill(3,5,%d,%d,1)'%(2+w,4+h),100)
t('rfodd','rectfill(0,0,5,5,1)',100); t('rfoff','rectfill(200,200,205,205,1)',100)
for w,h in ((1,1),(15,15),(40,3),(3,40),(103,53)): t('rect%dx%d'%(w,h),'rect(3,5,%d,%d,1)'%(2+w,4+h),100)
for w in (1,8,16,40,128): t('line%d'%w,'line(0,4,%d,4,1)'%(w-1),100)
R="%s"
s=hdr+'for n in all{0,1,2,3,4,5,8,12,30} do _ENV["Q"..n]={} for i=1,n do add(_ENV["Q"..n],i) end end\ncartdata"cal_test"\n'
parts=[[T[0]]+T[1:][i::5] for i in range(5)]
for p,part in enumerate(parts):
    q=s
    for n,c,k in part: q+='go("%s",%s,function(n) local u,a,b,c,e,t,h,v,q8,sa,sb,s30=1,3,2,1,{},{1,2,3},{x=1,y=2,m=gf},{},{1,2,3,4,5,6,7,8},"ab","cd","abcdefghijklmnopqrstuvwxyzabcd" local lf,lf3,tt=gf,gf3,{{1,2}} for i=1,n do %s\n end end)\n'%(n,k,c)
    open('c2_%d.p8'%p,'w').write('pico-8 cartridge // http://www.pico-8.com\nversion 41\n__lua__\n'+q+'printh"DONE"\n')
P=[subprocess.Popen([sys.executable,'runp8.py','c2_%d.p8'%p,'60'],stdout=subprocess.PIPE,text=True) for p in range(5)]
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
print('  '.join('%s %.2f'%x for x in R.items()))
