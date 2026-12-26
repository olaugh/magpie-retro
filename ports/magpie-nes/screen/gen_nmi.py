# the unrolled upload: nmi_up.inc. A slot of the list at $7E00 is 22 bytes: the 4 KB bank, address high, low, 16 bytes, cell low, cell high + $5C, its bank and palette
N=8
s='; made by gen_nmi.py: %d slots, entered at the slot the list starts with\n'%N
for i in range(N):
    b=0x7E00+22*i; s+='up%d:\tlda %d\n\tsta 0x5127\n\tlda %d\n\tsta 0x2006\n\tlda %d\n\tsta 0x2006\n'%(i,b,b+1,b+2)+''.join('\tlda %d\n\tsta 0x2007\n'%(b+3+k) for k in range(16))
s+='\tjmp up_attr\n'
for i in range(N):
    b=0x7E00+22*i; s+='at%d:\tldy %d\n\tlda %d\n\tsta ap+1\n\tlda %d\n\tsta (ap),y\n'%(i,b+19,b+20,b+21)
s+='\tjmp up_done\n\t.section .rodata.fix,"a",@progbits\n'
for n,p in (('uptab','up'),('attab','at')): s+=n+':'+''.join('\t.word %s%d\n'%(p,i) for i in reversed(range(N)))
s+='slotof:'+''.join('\t.byte %d\n'%(22*i) for i in range(N))
open('nmi_up.inc','w').write(s)
