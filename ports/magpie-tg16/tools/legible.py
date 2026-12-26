# legible.py: which figures can be told apart on a composite TV? tools/tv.c's crude signal in small: each figure light on dark, at each phase of the color carrier it can stand at (4 samples a wave, a point of the 320 picture is 2, of the 256 picture 2 2/3).
# For every pair the distance between the two pictures (all three colors, summed over the figure), as a share of what a 3 x 5 "0" and "8" with one point of difference would have on a sharp screen = 1. Printed: the two least pairs. one: a single field; two: the mean of two fields, whose carriers are opposite with 263 lines a field
import math,re,sys
def fonts():
    B={}; s=open('build/fonts.c').read()
    def tab(n): return [int(x) for x in re.search(r'const u8 %s\[\d+\] = \{(.*?)\};'%n,s,re.S)[1].replace('\n','').split(',') if x.strip()]
    for f in ('txa','txb','txn','txm'):
        if 'u8 %s['%f in s: t=tab(f); b=16 if f in('txn','txm') else 0; B[f]={c:[format(t[(ord(c)-32-0)*8+y] if not b else t[(ord(c)-37)*8+y],'08b') for y in range(8)] for c in '0123456789'}
    return B
def shown(rows,step,ph0,fields):
    W=int(20*step)+16; out=[]
    for y,r in enumerate(rows):
        px=[255.*(0<=x-6<8 and r[x-6]=='1') for x in range(24)]; acc=[[0]*W for _ in range(3)]
        for f in range(fields):
            ph=((y&1)+f)*math.pi+ph0*math.pi/2; Y=[px[min(23,int((x+.5)/step))] for x in range(W)]; s=Y      # white: no color of its own
            c=[math.cos(x*math.pi/2+ph) for x in range(W)]; q=[math.sin(x*math.pi/2+ph) for x in range(W)]
            hp=[s[x]/2-(s[x-2]+s[x+2])/4 if 1<x<W-2 else 0 for x in range(W)]; l=[a-b for a,b in zip(s,hp)]; I=[];Q=[]
            for x in range(W):
                n=i=k=0
                for d in range(-6,7):
                    if 0<=x+d<W: g=math.exp(-d*d/12); n+=g; i+=g*2*hp[x+d]*c[x+d]; k+=g*2*hp[x+d]*q[x+d]
                I.append(i/n); Q.append(k/n)
            for x in range(W):
                for j,v in enumerate((l[x]+.956*I[x]+.621*Q[x],l[x]-.272*I[x]-.647*Q[x],l[x]-1.106*I[x]+1.703*Q[x])): acc[j][x]+=min(255,max(0,v))/fields
        out.append(acc)
    return out
def dist(a,b,step): return sum((p-q)**2 for r,s in zip(a,b) for u,v in zip(r,s) for p,q in zip(u,v))/(3*255**2*step)
if __name__=='__main__':
    for f,g in fonts().items():
        for name,step in (('320',2),('256',8/3)):
            for fields in (1,2):
                w={}
                for ph in range(0,4,1):
                    im={c:shown(r,step,ph,fields) for c,r in g.items()}
                    for i,a in enumerate('0123456789'):
                        for b in '0123456789'[i+1:]: d=dist(im[a],im[b],step); w[a+b]=min(w.get(a+b,9e9),d)
                print(f,name,'one' if fields==1 else 'two',*['%s %.2f'%(k,v) for k,v in sorted(w.items(),key=lambda t:t[1])[:4]])
