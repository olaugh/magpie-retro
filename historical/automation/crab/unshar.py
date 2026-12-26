#!/usr/bin/env python3
"""Unpack a sed-'s/^X//' shell archive without running it. usage: unshar.py ARCHIVE OUTDIR"""
import sys,re,os
arc,out=sys.argv[1:3]
L=open(arc,'rb').read().split(b'\n')
sub='';i=0
while i<len(L):
    l=L[i]
    m=re.match(rb"^sed 's/\^X//' << \\SHAR_EOF > '([\w.]+)'$",l)
    if m:
        name=m.group(1).decode();b=[];i+=1
        while L[i]!=b'SHAR_EOF':
            b.append(L[i][1:] if L[i][:1]==b'X' else L[i]);i+=1
        p=os.path.join(out,sub,name);os.makedirs(os.path.dirname(p),exist_ok=True)
        open(p,'wb').write(b''.join(x+b'\n' for x in b));print(p,sum(len(x)+1 for x in b))
    elif re.match(rb"^cd '(\w+)'$",l): sub=re.match(rb"^cd '(\w+)'$",l).group(1).decode()
    elif l==b'cd ..': sub=''
    i+=1
