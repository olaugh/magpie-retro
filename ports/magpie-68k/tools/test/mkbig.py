"""mkbig.py out: 500000 bytes that do not repeat; prints their sum, as rnd_crc in rnd.c makes it"""
import sys,zlib,hashlib
b=b''.join(hashlib.sha256(b'%d'%i).digest() for i in range(15625)); open(sys.argv[1],'wb').write(b); print('big.dat crc %08x'%zlib.adler32(b))
