# The Z80's program: silence, and the three commands every cartridge has to answer (wiki.neogeodev.org, 68k/Z80_communication). Before the answer to 1 it does what the page asks: sounds off, out of the interrupt by RETN, EI, $01, a loop in RAM
def m1(size=131072):
    b = bytearray(b'\xff' * size)
    def at(a, h):
        c = bytes.fromhex(h.replace(' ', '')); assert all(x == 255 for x in b[a:a + len(c)]), hex(a); b[a:a + len(c)] = c
    at(0x00, 'F3 C3 00 01')                                   # di; jp 0100
    at(0x38, 'FB ED 4D')                                      # ei; reti
    at(0x66, 'F5 DB 00 FE 01 CA 80 00 FE 03 CA A0 00 F1 ED 45')   # nmi: push af; in a,(0); 1: 0080; 3: 00a0; others: pop af; retn
    at(0x80, 'F3 AF D3 0C D3 00 31 FC FF CD 20 01 21 C0 00 E5 ED 45')   # 01: di; no answer yet; sp; silence; push 00c0; retn
    at(0xA0, 'F3 AF D3 0C D3 00 31 FF FF 21 00 00 E5 ED 45')  # 03: the page's: di; sp; push 0; retn: from the start
    at(0xC0, '21 FD FF 36 C3 23 36 FD 23 36 FF FB 3E 01 D3 0C C3 FD FF')  # jp $fffd at fffd in RAM; ei; answer 1; wait there: the ROM may go
    at(0x100, 'F3 31 FC FF ED 56 CD 20 01 AF D3 08 FB 18 FE')  # sp, im 1; silence; nmi on; ei; jr $
    at(0x120, '21 50 01 06 0B 7E 23 D3 04 CD 40 01 7E 23 D3 05 CD 40 01 10 F0 C9')   # silence: 11 registers of the first half; ADPCM-A below
    at(0x140, 'C5 06 14 10 FE C1 C9')                         # wait for the YM2610
    # timers off, FM keys off (channels 1, 2, 5, 6), SSG off, ADPCM-B stopped
    at(0x150, '27 30 28 01 28 02 28 05 28 06 07 3F 08 00 09 00 0A 00 10 01 10 00')
    # ... and ADPCM-A (the second half, ports 6 and 7): all six channels off. It takes the place of the first routine's ret
    b[0x135] = 0xFF; at(0x135, '3E 00 D3 06 CD 40 01 C3 48 01'); at(0x148, '3E BF D3 07 C3 40 01')
    return bytes(b)
