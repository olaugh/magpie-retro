# counts PICO-8 tokens: tokens.py file...
import re,sys
def count(s):
    s=re.sub(r'--\[\[.*?\]\]','',s,flags=re.S); T=re.findall(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\[\[.*?\]\]|--[^\n]*|0x[0-9a-fA-F.]+|\d+\.?\d*|\.\d+|[A-Za-z_]\w*|>>>=?|<<>|>><|<<=?|>>=?|\.\.\.|\.\.=|\.\.|[=~!<>]=|[-+*/\\%^|&]=|\^\^|\S',s,re.S)
    n=0; prev=None
    for t in T:
        if t.startswith('--'): continue
        if t in(',',';','.',':','::',')',']','}','end','local'): prev=t; continue
        if re.match(r'[\d.]+\w*$|0x',t) and prev=='u-': n-=1      # a minus sign on a number is free
        n+=1; prev='u-' if t=='-' and (prev is None or re.match(r'[=(,{\[+*/<>|&]|return$|and$|or$|[-+*]=',prev)) else t
    return n
if __name__=='__main__':
    a=0
    for f in sys.argv[1:]: c=count(open(f).read()); a+=c; print(f,c,len(open(f).read()))
    print('total',a,'of 8192')
