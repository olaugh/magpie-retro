# writes the 31 data cartridges into build/, and the same tables for the desktop reference engine
import numpy as np,struct,re,os
import graph
import approx,fitw
from leaves import *
HERE=os.path.dirname(os.path.abspath(__file__)); S2=approx.S2
def p8(data):
    d=data.ljust(17152,b'\0'); h='pico-8 cartridge // http://www.pico-8.com\nversion 41\n__lua__\n-- data\n'
    nib=lambda x:'%x%x'%(x&15,x>>4)
    h+='__gfx__\n'+''.join(''.join(nib(x) for x in d[i:i+64])+'\n' for i in range(0,0x2000,64))
    h+='__gff__\n'+''.join(d[i:i+128].hex()+'\n' for i in range(0x3000,0x3100,128))
    h+='__map__\n'+''.join(d[i:i+128].hex()+'\n' for i in range(0x2000,0x3000,128))
    h+='__sfx__\n'
    for i in range(0x3200,0x4300,68):
        s=d[i:i+68]; h+=s[64:68].hex()
        for j in range(0,64,2):
            v=s[j]|s[j+1]<<8; h+='%02x%x%x%x'%(v&63,(v>>6&7)|(v>>15)<<3,v>>9&7,v>>12&7)
        h+='\n'
    h+='__music__\n'
    for i in range(0x3100,0x3200,4):
        s=d[i:i+4]; h+='%02x '%sum((s[k]>>7)<<k for k in range(4))+''.join('%02x'%(x&127) for x in s)+'\n'
    return h
def tables():
    V=LV.copy(); q=np.clip(np.round(V[:31465]/1000*256),-32768,32767); q[0]=0; V[:31465]=q/256*1000
    co={};nib=None
    for k in(5,6):
        A=block(k); r=rank(A); W=fitw.wt(A); w=W>0; X=approx.feats(V,A,k,(k-3,k-2,k-1)); X[:,1]*=6; X[:,2]*=2  # as often as the cartridge adds them
        z=np.sqrt(W[w])[:,None]; c=np.linalg.lstsq(X[w]*z,LV[r][w]*z[:,0],rcond=None)[0]; c=np.round(c*[65.536,65536,65536,65536])/[65.536,65536,65536,65536]
        V[r]=X@c; co[k]=c
    V.round().astype('<i4').tofile(S2+'lv_p8.bin')
    U=np.frombuffer(open(S+'ut.bin','rb').read(),'<i2').reshape(-1,1201)[:,::20]; u=np.clip(np.round(U/80),-128,127).astype(int)
    x=np.arange(1201); np.stack([np.interp(x,x[::20],r*80) for r in u]).round().astype('<i2').tofile(S2+'ut_p8.bin')
    b=q.astype('<i2').tobytes()+b'\0\0'; ub=(u+128).astype('u1').tobytes()
    # pat units (line, place, kind, second place) and the premium squares
    L=["=  '   =   '  ="," -   \"   \"   - ","  -   ' '   -  ","'  -   '   -  '","    -     -    "," \"   \"   \"   \" ","  '   ' '   '  ","=  '   -   '  ="]; L=L+L[6::-1]
    G=[" =-\"'".index(ch) for r in L for ch in r]; wm=[(1,3,2,1,1)[g] for g in G]; un=[]
    for l in range(30):
        pr=None
        for p in range(15):
            q=l*15+p if l<15 else p*15+l-15; sq=lambda p:l*15+p if l<15 else p*15+l-15
            if G[q]: un.append((l,p,G[q],255))
            if wm[q]>1:
                if pr is not None and wm[q]*wm[sq(pr)]!=6: un.append((l,pr,wm[q]*wm[sq(pr)],p))
                pr=p
    print('pat units',len(un)); b+=bytes(v for u in un for v in u)+b''.join(struct.pack('<I',g) for g in G)
    return b+b'\0'*(-len(b)%17152)+ub,co
if __name__=='__main__':
    g,_,_=graph.make(LEX); b,co=tables(); b=g+b
    for i in range(0,len(b),17152): open(HERE+'/build/%s%d.p8'%(PRE,i//17152),'w').write(p8(b[i:i+17152])); n=i//17152
    print('last data cart',n)
    P=open(S+'patdata.lua').read(); w=dict((a,int(v)) for a,v in re.findall(r'(\w+)=(-?\d+),',P)); T=[]
    for h in('hook','dws_hook','tls_hook','dls_hook','float_score','dws_float_score','tls_float_score','dls_float_score','hook_score','float_flex'): T+=[w.get('%s_d%d'%(h,d),0) for d in range(1,8)]
    f=lambda n:re.search(n+r'=\{(?:\[0\]=)?([^}]*?),?\}',P)[1]
    open(HERE+'/consts_%s.lua'%PRE,'w').write('-- made by data.py\nlc=split"%s"\npw=split"%s"\nhf=split"%s"\npeg=split"%s"\nopn=split"%s"\n'%(
        ','.join('%.6f'%x for x in[x/(1000 if i==0 else 1) for k in(5,6) for i,x in enumerate(co[k])]),','.join(map(str,T)),f('hf'),f('peg'),f('opening')))
    print(open(HERE+'/consts_%s.lua'%PRE).read())
    print({k:w.get(k) for k in('dd_floater','dd_hook_only','dd_tiles_saved','w9_floater','tt_floater')})
    s=sum(g)+sum(b); print('byte sum mod 65536',s%65536)
