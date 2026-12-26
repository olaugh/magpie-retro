# pad.py ROM SIZE: grown with FFh to SIZE bytes
import sys
d=open(sys.argv[1],'rb').read(); open(sys.argv[1],'wb').write(d+b'\xff'*(int(sys.argv[2])-len(d)))
