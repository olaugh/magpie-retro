"""setcfg.py IN.dol OUT.dol "commands" [POSITIONS]: puts a test's commands, and a file of positions, into a finished program"""
import sys
d = bytearray(open(sys.argv[1], 'rb').read())
def put(mark, text):
    a = d.index(mark + b'\0'); assert d.find(mark + b'\0', a + 1) < 0; d[a:a + len(text) + 1] = text + b'\0'
put(b'MAGPIE-CFG', sys.argv[3].encode() + bytes(16))
if len(sys.argv) > 4: put(b'MAGPIE-POS', open(sys.argv[4], 'rb').read())
open(sys.argv[2], 'wb').write(d)
