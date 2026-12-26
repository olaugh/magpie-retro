#!/usr/bin/env python3
"""reads layout.c, mkfonts.py and fonts.c: nothing overlaps, every letter stays in its tile, and how near to square a square and a tile are on the monitor"""
import re,os
H=os.path.dirname(os.path.abspath(__file__)); L=open(H+'/layout.c').read(); A=eval(re.search(r'^A=(dict\(.*\))',open(H+'/mkfonts.py').read(),re.M).group(1))
FN={m[0]:tuple(map(int,m[1].split(',')[:7])) for m in re.findall(r'const Font (\w+) = \{([^;]*?), \w+_b\};',open(H+'/fonts.c').read())}
SH=[A['high'],A['med50'],A['med60'],.922,.767,A['pal'],A['ntsc'],A['palace'],A['ntlace']]; bad=0
for i,m in enumerate(re.findall(r'\{"([^"]+)",\s*([^;]*?)(?=\}\)?,\n)',L)):
    f=re.findall(r'f_\w+',m[1])[:5 if re.search(r'\bF\(',m[1]) else 6] or ['f_crd640','f_text640','f_tile640','f_pts640','f_rack640','f_pts640']; v=[int(x) for x in re.findall(r'(?<![\w])\d+(?!\w)',re.sub(r'[FG]\(.*|M640','',m[1]))]
    n='w h bx by sw sh tw th lx ly lx0 ly0 px py rx ry rp rw rh rlx rly rlx0 rly0 rpx rpy panx panw panh adv fh rowh menuh scoreh pad cols histn'.split()
    notes=[]; d=dict(zip(n,v)); a=SH[i]; e=[]
    if len(f)==5: f=[f[0]]+f
    crd,text,tile,pts,rack,rpts=[FN[x] for x in f]
    def ck(c,t):
        if not c: e.append(t)
    ck(d['rx']+6*d['rp']+d['rw']<=d['panx'],'the rack runs into the panel'); ck(d['by']+15*d['sh']<=d['ry'],'the board runs into the rack'); ck(d['bx']+15*d['sw']<=d['panx'],'the board runs into the panel'); ck(d['ry']+d['rh']<=d['h'],'the rack is cut off'); ck(d['panx']+d['panw']==d['w'],'the panel ends elsewhere')
    ck(d['by']>=crd[1],'the coordinates are cut off'); ck(d['adv']*d['cols']+d['pad']<=d['panw'],'the panel is too narrow for its columns')
    for (T,x,y,x0,y0,w,h,P,px,py,n) in ((tile,'lx','ly','lx0','ly0','tw','th',pts,'px','py','tile'),(rack,'rlx','rly','rlx0','rly0','rw','rh',rpts,'rpx','rpy','rack')):
        ck(d[x]+T[0]<=d[w] and d[y]+T[1]<=d[h] and d[x0]+T[0]<=d[w] and d[y0]+T[1]<=d[h],n+' letters leave the tile (%d of %d, %d of %d)'%(d[x0]+T[0],d[w],d[y0]+T[1],d[h])); ck(d[h]-d[py]-P[1]>=0,n+' points')
        o=(d[x]+T[0]-(d[w]-d[px]-P[0]),d[y]+T[1]-(d[h]-d[py]-P[1]));
        if min(o)>0: notes.append('   %s: the widest letter and the points share %d columns and %d rows'%(n,*o))
    if __import__('sys').argv[1:]: print(d,f)
    print('%-18s a square is %.3f times as wide as high, a rack tile %.3f%s'%(m[0],d['sw']*a/d['sh'],d['rw']*a/d['rh'],''.join('; '+x for x in e))); bad+=len(e)
    for q in notes: print(q)
print('%d faults'%bad)
