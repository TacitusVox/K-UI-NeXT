# SPDX-License-Identifier: GPL-3.0-only
# edit.py PROGRAM OUT [row] [port] [junk]: a private copy of the owner's program for the start-up model, with the memory-fit
# row's six halfwords (row), the port-split row's one (port), and every byte from the file's end to 8CFF0000 filled with
# fixed random values that are never 0 (junk), so that nothing can pass by finding zeros there.
# The copy holds the game's program: keep it in a scratch folder and delete it after the run. Prints hashes only.
import hashlib, random, struct, sys, zlib
ROW = [(0x02c7e8, 0x500c, 0xf0bc), (0x02c7ea, 0x8c0d, 0x8c23),   # the literal that names the pool's end word
       (0x22f0bc, 0xf3e4, 0x5420), (0x22f0be, 0x8c23, 0x8c24),   # that word: a constant of dead code, now the pool's start
       (0x02eb04, 0xe64c, 0xf400), (0x02eb06, 0x8c19, 0x8c23)]   # the send buffer's address
PORT = [(0x050538, 0xe540, 0xe53e)]                              # the sound port picker's count, 64 -> 62
SHA = '41de18ab9d084b65da714b2e1092fc39f446925f878a58fbe251d8a38c855dfc'
def main():
    b = bytearray(open(sys.argv[1], 'rb').read())
    if hashlib.sha256(b).hexdigest() != SHA: sys.exit('not the program of this study')
    for name, row in (('row', ROW), ('port', PORT)):
        if name in sys.argv[3:]:
            for off, old, new in row:
                if struct.unpack_from('<H', b, off)[0] != old: sys.exit('%06x is not %04x' % (off, old))
                struct.pack_into('<H', b, off, new)
    print('%s: %d bytes, CRC-32 %08X, SHA-256 %s' % (' + '.join(a for a in sys.argv[3:] if a != 'junk') or 'as it is',
          len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()))
    if 'junk' in sys.argv[3:]:
        r = random.Random(1252); b += bytes(r.randrange(1, 256) for _ in range(0xfe0000 - len(b)))
    open(sys.argv[2], 'wb').write(b)
if __name__ == '__main__': main()
