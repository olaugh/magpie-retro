#!/usr/bin/env python3
"""elf2exe.py st|amiga in.elf out: an ELF file linked with --emit-relocs (exe/st.ld, exe/amiga.ld) as a TOS program or an AmigaDOS load file.
ST: one text, one data and one bss segment, the long words to fix as TOS wants them. Options: -f N the header's flags (7: fast load, fast RAM allowed; the default).
Amiga: hunks code, data, bss, and .chip and .chipbss, which are asked for in chip memory. Works from Kickstart 1.2 on, by the published format."""
import struct,sys
U=struct.unpack_from
def load(f):
    b=open(f,'rb').read(); assert b[:4]==b'\x7fELF' and b[4]==1 and b[5]==2,'not a 32 bit big-endian ELF file'
    shoff,=U('>I',b,32); n,sx=U('>HH',b,48); S=[]
    for i in range(n):
        v=U('>10I',b,shoff+40*i); S.append(dict(name=v[0],type=v[1],flags=v[2],addr=v[3],off=v[4],size=v[5],link=v[6],info=v[7],ent=v[9]))
    st=S[sx]['off']
    for s in S: a=st+s['name']; s['name']=b[a:b.index(b'\0',a)].decode()
    segs=[s for s in S if s['flags']&2 and s['size']]; rel=[]
    for s in S:
        if s['type']==4 and S[s['info']]['flags']&2:
            sy=S[s['link']]
            for o in range(s['off'],s['off']+s['size'],12):
                a,inf,add=U('>IIi',b,o); t=inf&255
                if t in (4,5,6,0): continue     # relative to the PC: nothing to fix
                val,=U('>I',b,sy['off']+16*(inf>>8)+4); shn,=U('>H',b,sy['off']+16*(inf>>8)+14)
                if shn==0xFFF1: continue        # an absolute number
                if t!=1: raise SystemExit('a 16 or 8 bit absolute address at %x: use 32 bits or relative to the PC'%a)
                assert a%2==0,'a pointer at an odd address: %x'%a
                rel.append(a)
        elif s['type']==9 and S[s['info']]['flags']&2: raise SystemExit('REL sections are not expected')
    data=lambda s: b'\0'*s['size'] if s['type']==8 else b[s['off']:s['off']+s['size']]
    return segs,sorted(set(rel)),data
def st(segs,rel,data,flags):
    bss=[s for s in segs if s['type']==8]; pro=[s for s in segs if s['type']!=8]; text=[s for s in pro if s['flags']&4]; dat=[s for s in pro if not s['flags']&4]
    end=max(s['addr']+s['size'] for s in pro); end+=end&1; img=bytearray(end)
    for s in pro: img[s['addr']:s['addr']+s['size']]=data(s)
    tl=min([s['addr'] for s in dat] or [end]); assert not text or max(s['addr']+s['size'] for s in text)<=tl
    be=max([s['addr']+s['size'] for s in bss] or [end]); be+=be&1; assert not bss or min(s['addr'] for s in bss)>=end
    o=struct.pack('>HIIIIIIH',0x601A,tl,end-tl,be-end,0,0,flags,0)+img
    if not rel: return o+b'\0\0\0\0'
    o+=struct.pack('>I',rel[0]); p=rel[0]; f=bytearray()
    for a in rel[1:]:
        d=a-p; p=a
        while d>254: f.append(1); d-=254
        f.append(d)
    return bytes(o+f+b'\0')
def amiga(segs,rel,data):
    H=[]        # hunks: first address, end, contents or None, chip
    for s in segs:
        k=(s['type']==8,s['name'].startswith('.chip'),bool(s['flags']&4))
        if H and H[-1]['k']==k: H[-1]['s'].append(s)
        else: H.append(dict(k=k,s=[s]))
    if not H[0]['k'][2]: raise SystemExit('the first section must be code')
    for h in H: h['a']=h['s'][0]['addr']; h['e']=h['s'][-1]['addr']+h['s'][-1]['size']; h['n']=(h['e']-h['a']+3)//4; assert h['a']%4==0
    img={}
    for i,h in enumerate(H):
        if h['k'][0]: continue
        m=bytearray(h['n']*4)
        for s in h['s']: m[s['addr']-h['a']:s['addr']-h['a']+s['size']]=data(s)
        h['m']=m; h['r']={}
    def find(a):    # a pointer may point one past the end of its hunk
        for i,h in enumerate(H):
            if h['a']<=a<h['e']: return i
        for i,h in enumerate(H):
            if a==h['e'] or a==h['a']+h['n']*4: return i
        raise SystemExit('a pointer to %x, which is in no hunk'%a)
    for a in rel:
        i=find(a); h=H[i]; o=a-h['a']; v,=U('>I',h['m'],o); j=find(v); struct.pack_into('>I',h['m'],o,v-H[j]['a']); h['r'].setdefault(j,[]).append(o)
    L=lambda *v: struct.pack('>%dI'%len(v),*v)
    o=L(0x3F3,0,len(H),0,len(H)-1)+b''.join(L(h['n']|(0x40000000 if h['k'][1] else 0)) for h in H)
    for h in H:
        if h['k'][0]: o+=L(0x3EB,h['n'],0x3F2); continue
        o+=L(0x3E9 if h['k'][2] else 0x3EA,h['n'])+bytes(h['m'])
        if h['r']: o+=L(0x3EC)+b''.join(L(len(v),j,*v) for j,v in sorted(h['r'].items()))+L(0)
        o+=L(0x3F2)
    return o
if __name__=='__main__':
    a=sys.argv[1:]; fl=7
    if '-f' in a: i=a.index('-f'); fl=int(a[i+1],0); del a[i:i+2]
    s,r,d=load(a[1]); o=st(s,r,d,fl) if a[0]=='st' else amiga(s,r,d); open(a[2],'wb').write(o)
    print('%s: %d bytes, %d addresses to fix; in memory %s'%(a[2],len(o),len(r),', '.join('%s %d'%(x['name'],x['size']) for x in s)))
