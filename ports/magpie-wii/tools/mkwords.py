"""mkwords.py OUTDIR FILE..: the words' files are little endian on the Mac; here they are turned: .GR words of four bytes, .LV of two, .WK the first four bytes"""
import sys, os, array
for f in sys.argv[2:]:
    d = open(f, 'rb').read(); n = os.path.basename(f)
    if n.endswith('.GR'): a = array.array('I', d); a.byteswap(); d = a.tobytes()
    elif n.endswith('.LV'): a = array.array('h', d); a.byteswap(); d = a.tobytes()
    else: d = d[3::-1] + d[4:]
    open(os.path.join(sys.argv[1], n), 'wb').write(d + bytes(-len(d) % 32))
