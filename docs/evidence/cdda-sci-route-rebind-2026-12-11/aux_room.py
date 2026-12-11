#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCI route re-bind spec: the room around the auxiliary image in a delivered
CD music reader, read from the module itself and from the linked auxiliary of
a build whose image is the module's (parts_in_module.py shows that).
Prints: where the image and its relocation record lie in the module; the
record's header and how many of its entries fall in the front page; what
follows the record up to the next part (the fill); the auxiliary's sections
from its link map; and the low resident's route descriptor.
usage: python3 aux_room.py MODULE AUX_BIN AUX_RELOC AUX_MAP LOW_RESIDENT_BIN"""
import sys, struct, re
module = open(sys.argv[1], 'rb').read()
image = open(sys.argv[2], 'rb').read(); record = open(sys.argv[3], 'rb').read()
at = module.find(image); assert at >= 0 and module.find(image, at + 1) < 0
rat = at + len(image); assert module[rat:rat + len(record)] == record
print('image: %d bytes at module offset 0x%x; record: %d bytes at 0x%x, ends 0x%x'
      % (len(image), at, len(record), rat, rat + len(record)))
magic = record[:8].decode(); words = struct.unpack_from('<8I', record, 8)
print('record: magic %s, words %s' % (magic, ' '.join('%x' % w for w in words)))
header = words[1]; count = (len(record) - header) // 8
entries = [struct.unpack_from('<II', record, header + 8 * i) for i in range(count)]
front = [e for e in entries if e[0] < 0x1000]
print('record: header 0x%x bytes, %d entries of 8 bytes; entries whose offset lies in the front page (below 0x1000): %d%s'
      % (header, count, len(front), ' at ' + ' '.join('0x%x' % e[0] for e in front) if front else ''))
end = rat + len(record); nxt = end
while module[nxt] == 0: nxt += 1
print('after the record: %d zero bytes, then %r at 0x%x (0x%x is a multiple of 32: %s)'
      % (nxt - end, module[nxt:nxt + 8], nxt, nxt, nxt % 32 == 0))
want = ('.front', '.exports', '.context', '.bss', '.text', '.rodata', '.image_align', '.stack')
for line in open(sys.argv[4]):
    m = re.match(r'^(\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)', line)
    if m and m.group(1) in want:
        a, n = int(m.group(2), 16), int(m.group(3), 16)
        print('auxiliary %-13s %08x size 0x%x, ends %08x' % (m.group(1), a, n, a + n))
low = open(sys.argv[5], 'rb').read(); base = 0x8c004000
entry = struct.unpack_from('<I', low, 36)[0]
d = struct.unpack_from('<5I', low, entry - base)
print('low resident: %d bytes; word at +36 = %08x; descriptor there: magic %08x version %d bytes %d callback %08x region word at %08x'
      % (len(low), entry, d[0], d[1], d[2], d[3], d[4]))
