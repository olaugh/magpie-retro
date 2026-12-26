# dt.py A B [pal]: two record files turn by turn (48 bytes each, bench.c): are the plays the same, and how far the times differ. A is NTSC; B PAL when said so
import sys
a,b=(open(x,'rb').read() for x in sys.argv[1:3]); P=len(sys.argv)>3; n=min(len(a),len(b))//48
def t(r,i,pal):
    f=r[i]|r[i+1]<<8; v=r[i+2]
    if pal: s=v+120 if v<0xBA else v-0xBA+50 if not 0xC1<=v<=0xF2 else v-0xC1; return (f*313+s)*228/3546893, 65536*313*228/3546893
    s=v+69 if v<0xC1 else v-0xC1 if v<0xD5 else v-0xD5+26; return (f*262+s)*228/3579545, 65536*262*228/3579545
def d(r,pal): x,w=t(r,29,pal); y,_=t(r,38,pal); return y-x if y>=x-.1 else y-x+w
same=0; A=B=0; worst=0
for i in range(n):
    r,q=a[i*48:i*48+48],b[i*48:i*48+48]; same+=r[:29]==q[:29]; x,y=d(r,0),d(q,P)
    A+=x;B+=y
    if x>1: worst=max(worst,abs(y/x-1))
print(n,'turns, same plays',same,'; total %.1f s and %.1f s, ratio %.4f; a turn over 1 s differs by %.2f%% at most'%(A,B,B/A,100*worst))
