import sys,re
n=sys.argv[1].split('/')[-1][:-4]; print('%-11s'%n,' '.join('%s %d'%(a,int(s,16)) for a,s in re.findall(r'^A (\S+) size ([0-9A-F]+)',open(sys.argv[1]).read(),re.M) if int(s,16)))
