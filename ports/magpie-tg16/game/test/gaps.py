# game/test/gaps.py IN.ppm..: the review's table: least empty points between a word and the WIN% beside it. The fault it is for: a word touching its figures, which the robot reads without noticing
import sys,collections
low=collections.Counter(); bad=[]
for n in sys.argv[1:]:
    b=open(n,'rb').read(); p=b.split(b'\n',3); w,h=map(int,p[1].split()); d=p[3]
    def px(x,y): i=3*(y*w+x); return d[i:i+3]
    if w!=320: continue
    X=184; end=X+136-37
    rows=[any(px(x,y)!=px(318,y) for x in range(end-7,end)) for y in range(h)]
    y=95
    while y<175:
        if rows[y] and not rows[y-1]:
            z=y
            while z<h and rows[z]: z+=1
            if 5<=z-y<=9:
                ink=[any(px(x,k)!=px(318,k) for k in range(y,z)) for x in range(w)]
                # from the right through the figures (gaps of up to 2 points between them are theirs): start of a figure of at most 27 points
                gaps=[]; x=end-1; run=0; left=end-28
                if not any(ink[X+22:X+45]): y=z; continue        # figures alone, their word is in the line above
                while x>X+20:
                    if ink[x]:
                        if run and x<end-18: gaps.append((run,x))
                        run=0
                    else: run+=1
                    x-=1
                near=[g for g,x in gaps if left-3<=x+g<=left+8]
                if near: m=max(near); low[m]+=1; (m<3) and bad.append((n.split('/')[-1],y,m))
            y=z
        y+=1
print('least gaps, points: lines', sorted(low.items())[:5], '; under 3:', bad[:12]); sys.exit(bool(bad) or not low)
