# SPDX-License-Identifier: GPL-3.0-only
"""Apply a finished reader file's own row to a program: the table is read out of the linked start-up part that the file
carries, the row is found by the program's size and CRC-32, and every old halfword must match.
usage: rows_of_reader.py READER.kui BUILD_DIR PROGRAM OUT   (sh-elf tools on the PATH)"""
import struct, subprocess, sys, zlib
kui, build, prog, out = sys.argv[1:5]
stage = open(build + '/stage.bin', 'rb').read(); module = open(kui, 'rb').read(); assert module.find(stage) >= 0
lines = subprocess.run(['sh-elf-nm', '-S', build + '/stage.elf'], capture_output=True, text=True, check=True).stdout.splitlines()
sym, size = ({l.split()[3]: int(l.split()[k], 16) for l in lines if len(l.split()) == 4} for k in (0, 1))
base = sym['_kui_game_memory_fit_profiles']; load = 0x8CE00000   # where the start-up part is linked
x = bytearray(open(prog, 'rb').read()); crc = zlib.crc32(x); done = 0
for at in range(base, base + size['_kui_game_memory_fit_profiles'], 44):
    p = struct.unpack_from('<IIBxxxIIIIIIII', stage, at - load)
    if (p[3], p[4]) != (len(x), crc): continue
    for k in range(p[6]):
        o, old, new = struct.unpack_from('<IHH', stage, p[5] - load + 8 * k)
        assert struct.unpack_from('<H', x, o)[0] == old, hex(o); struct.pack_into('<H', x, o, new)
    done += 1; print('%d bytes, CRC-32 %08X: row of %d halfwords applied' % (len(x), crc, p[6]))
assert done == 1; open(out, 'wb').write(x)
