"""keys.py OUT WORDS...: a script for keys.asm. A word is typed as it is; <enter> <esc> <f10> <tab> <up> <down> <^q>; <w60> waits 60 ticks; a*20 repeats what stands before it in ()"""
import sys,re,struct
sc=dict(zip("abcdefghijklmnopqrstuvwxyz",[0x1E,0x30,0x2E,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11,0x2D,0x15,0x2C])); sc.update(zip("1234567890",range(2,12))); sc[' ']=0x39
sp={'enter':0x1C0D,'esc':0x011B,'f10':0x4400,'f1':0x3B00,'tab':0x0F09,'up':0x4800,'down':0x5000,'left':0x4B00,'right':0x4D00}; o=[]
t=' '.join(sys.argv[2:]); t=re.sub(r'\(([^)]*)\)\*(\d+)',lambda m:m[1]*int(m[2]),t)
for m in re.finditer(r'<([^>]+)>|(.)',t):
    if m[1]: o+=[0xFFFE,int(m[1][1:])] if re.match(r'w\d',m[1]) else [sc[m[1][1]]<<8|ord(m[1][1])-96] if m[1][0]=='^' else [sp[m[1]]]
    elif m[2]!=' ' or True: o.append(sc[m[2]]<<8|ord(m[2]))
open(sys.argv[1],'wb').write(struct.pack('<%dH'%(len(o)+1),*o,0xFFFF))
