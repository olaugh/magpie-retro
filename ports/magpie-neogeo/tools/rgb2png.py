import sys, zlib, struct
b = open(sys.argv[1], 'rb').read(); r = b''.join(b'\0' + b[y * 960:y * 960 + 960] for y in range(224)); ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', 320, 224, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(r)) + ch(b'IEND', b''))
