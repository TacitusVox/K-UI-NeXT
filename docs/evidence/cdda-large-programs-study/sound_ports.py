# SPDX-License-Identifier: GPL-3.0-only
"""Whether the four games leave the reader its two sound channels.
1. How many sound ports each program opens at its start, from the constants of its own loops and calls.
2. L.O.L.'s sound driver on the ARM model of the stream-ports study (docs/evidence/cdda-stream-ports-2026-12-12/
   driver_split.py with tools/manatee_read.py), given the two port splits the program gives it: the library's own
   (48 MIDI, 8 one-shot, 8 stream), then the game's (0, 48, 4) from 8C028A06. Printed: what the driver then holds, and
   whether the reader's rule for that driver family (src/loader/toy_cdda_output.c, records()) finds two stream ports.
Needs the Python packages unicorn and capstone. No program or driver bytes are printed.
usage: B2_CORPUS=... python3 -I sound_ports.py REPO_ROOT"""
import hashlib, importlib.util, os, struct, sys
root = sys.argv[1]; games = os.environ['B2_CORPUS'] + '/games'; BASE = 0x8c010000
find = lambda i: [d for d in os.listdir(games) if d.split('-')[0] == i][0]
def program(i):
    d = '%s/%s/' % (games, find(i)); ip = open(d + 'IP.BIN', 'rb').read()
    return open(d + ip[0x60:0x70].decode('latin1').strip(), 'rb').read()
half = lambda b, a: struct.unpack_from('<H', b, a - BASE)[0]
def number(b, a, reg):  # the constant that "mov #n,reg" at a puts there
    op = half(b, a); assert op >> 8 == 0xe0 | reg, '%08x' % a
    return op & 255
# The loop's end count, and the one load of the library's one-shot open beside it.
for i, name, count, load, target in (('581', 'Incoming (E)', 0x8c047e16, 0x8c047e1e, 0x8c093638),
                                     ('582', 'Incoming (US)', 0x8c047f12, 0x8c047f1a, 0x8c093738),
                                     ('1098', 'Expendable (J)', 0x8c013e50, 0x8c013e58, 0x8c0b15ec),
                                     ('424', 'Expendable (US)', 0x8c013e7c, 0x8c013e84, 0x8c0b70ac)):
    b = program(i); op = half(b, load); where = (load + 4 & ~3) + 4 * (op & 255)
    assert op >> 12 == 13 and struct.unpack_from('<I', b, where - BASE)[0] == target
    reads = sum(1 for o in range(0, min(len(b), 0x140000) - 1, 2)
                if struct.unpack_from('<H', b, o)[0] >> 12 == 13
                and struct.unpack_from('<I', b, ((BASE + o + 4 & ~3) + 4 * (b[o]) - BASE))[0] == target)
    print('%-16s opens %d one-shot ports (loop at %08x); the open routine %08x is named by %d loads (1 is its own error report)'
          % (name, number(b, count, 13), count, target, reads))
b = program('662')
print('L.O.L. (J)       gives the library the split %d MIDI, %d one-shot, %d stream (call at 8c028a0c); opens %d one-shot ports; %d stream slots'
      % (number(b, 0x8c028a0e, 4), number(b, 0x8c028a08, 5), number(b, 0x8c028a0a, 6),
         half(b, 0x8c029584) // 12, half(b, 0x8c029896) // 76))
spec = importlib.util.spec_from_file_location('driver_split', os.path.join(
    root, 'docs/evidence/cdda-stream-ports-2026-12-12/driver_split.py'))
ds = importlib.util.module_from_spec(spec); spec.loader.exec_module(ds)
whole = open('%s/%s/DATA/SOUND/MANATEE.DRV' % (games, find('662')), 'rb').read()
data = whole[32:] if whole[:4] == b'SDRV' else whole
print('its driver %s, %d bytes, version %d.%02x.%02x:' % (hashlib.sha256(whole).hexdigest()[:16], len(whole), data[0x20], data[0x21], data[0x22]))
print(ds.sequence(ds.load_tool(root), data, ((48, 8, 8), (0, 48, 4))))
