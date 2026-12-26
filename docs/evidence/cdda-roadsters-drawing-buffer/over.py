# SPDX-License-Identifier: GPL-3.0-only
"""Call one of the delivered reader's own linked routines with the game's drawing data lying where the
game's buffer meets the reader's memory, faults blocked as in the reader's disc service.
usage: over.py EMULATOR READER.elf LIST us|eu ROUTINE PLACEMENTS (the current folder holds stub.bin)"""
import json, os, struct, subprocess, sys, tempfile
emu, elf, lst, which, fn, count = sys.argv[1:7]
P = 0x8C40E000                                  # the lease as this file is linked (its front, lease + 0x12000, is at 8C420000)
STATE = 0x3D9A0                                 # the card stream's state, from the lease's start
TOP = {'us': 0x379C0, 'eu': 0x2FFC0}[which]     # where 8CC00000 lies in the lease
b = open(elf, 'rb').read(); ph, = struct.unpack_from('<I', b, 28); pe, pn = struct.unpack_from('<HH', b, 42)
img = bytearray(0x460000)
for i in range(pn):
    t, o, v, _, fs, *_ = struct.unpack_from('<8I', b, ph + pe * i)
    if t == 1: q = (v & 0x1FFFFFFF) - 0x0C010000; img[q:q + fs] = b[o:o + fs]
sym = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run(['sh-elf-nm', elf], capture_output=True, text=True).stdout.splitlines()}
stub = open('stub.bin', 'rb').read().replace(struct.pack('<I', 0x11111111), struct.pack('<I', P + STATE)).replace(struct.pack('<I', 0x22222222), struct.pack('<I', sym[fn]))
img[:len(stub)] = stub
data = open(lst, 'rb').read(); room = 0x47000 - TOP; at = P + TOP - 0x8C010000; res = {}
for k in range(int(count)):
    j = bytearray(img); j[at:at + room] = (data[32 * 7 * k % len(data) // 32 * 32:] + data * 2)[:room]
    with tempfile.NamedTemporaryFile(dir='.', delete=False) as f: f.write(j)
    r = subprocess.run([emu, '/dev/null', f.name, '3000000', '8c010012'], capture_output=True, text=True, timeout=60, env=dict(os.environ, EMU_ALIGN='1', EMU_DISC='/dev/null'))
    os.unlink(f.name)
    e = [json.loads(l) for l in r.stderr.splitlines() if l.startswith('{"address_error')]
    if e: key = 'an odd address at ' + e[0]['at'] + (', faults blocked' if e[0]['blocked'] else '')
    else: key = {'six hits': 'came back', 'step limit': 'did not come back'}.get(json.loads(r.stdout.strip().splitlines()[-1])['end'], 'other')
    res[key] = res.get(key, 0) + 1
print(' ', which, fn, 'of', count, 'placements:', '; '.join('%s: %d' % x for x in sorted(res.items(), key=lambda x: -x[1])))
