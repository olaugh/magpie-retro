# puts the word graph and leaves into a 4 MB ROM and fixes the header: rom.py IN.gb LEX LVS OUT TITLE
import sys
d=bytearray(open(sys.argv[1],'rb').read()); d+=b'\xff'*((1<<22)-len(d)); lex=open(sys.argv[2],'rb').read(); lvs=open(sys.argv[3],'rb').read()
b=8*16384; assert all(x in (0,255) for x in d[b:]),'code past bank 7'; d[b:b+len(lex)]=lex; l=221*16384; assert b+len(lex)<=l,'%d banks'%(len(lex)/16384); d[l:l+len(lvs)]=lvs; w=246*16384; assert l+len(lvs)<=w; d[w:w+131072]=open(sys.argv[3][:-6]+'wk','rb').read(); assert len(d)==1<<22
t=sys.argv[5].encode()[:11]; d[0x134:0x13F]=t+b'\0'*(11-len(t)); d[0x143]=0x80; d[0x147]=0x1B; d[0x148]=7; d[0x149]=3
x=0
for i in range(0x134,0x14D): x=(x-d[i]-1)&255
d[0x14D]=x; d[0x14E]=d[0x14F]=0; s=sum(d)&0xFFFF; d[0x14E],d[0x14F]=s>>8,s&255; open(sys.argv[4],'wb').write(d)
