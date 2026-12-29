# SPDX-License-Identifier: GPL-3.0-only
"""Incoming (E, US): the pool at the largest start-up request (the language's sound bank) and in play, by the
allocator's own arithmetic, from the disc's file sizes. The model (model.sh) runs the same allocator; its figures
are repeated here where it was run, and must be equal.
A block takes n + 32 bytes, rounded up to 32. The reader's memory takes lease + 32 bytes at the pool's bottom
(include/kui/vmu_native_heap.h, "bottom_fresh ..."). Without a reader 32 bytes less count as free, as runs.py counts.
usage: B2_CORPUS=... python3 -I incoming_memory.py"""
import json, os
root = os.environ['B2_CORPUS'] + '/games'
POOL = {'581': 0x8cafb120, '582': 0x8cafc640}; END = 0x8d000000
LEASES = (0, 0x37000, 0x47000)
VERTEX, SOUND = 0x3a9800, 0x4000            # allocated at 8C050446 and 8C048298 (581); US + 0xFC
LATER = [0x3c00] + [0x801] * 11             # kept: 8C02B06E and the eleven level texts of 8C04F650
TEXT = [76800, 76800]                       # kept later: 8C020704 and 8C042058, 76,832 with their headers
# left under the lowest block in the model: (program, bank, lease) -> bytes, or None for a refusal
MODEL = {('581', 'ENGLISH', 0): 558656, ('581', 'ITALIAN', 0): 278080, ('581', 'ENGLISH', 0x37000): 333376,
         ('581', 'ITALIAN', 0x37000): 52800, ('581', 'ENGLISH', 0x47000): 267840, ('581', 'ITALIAN', 0x47000): None,
         ('582', 'ENGLISH', 0): 553248, ('582', 'ITALIAN', 0): 272672, ('582', 'ENGLISH', 0x37000): 327968,
         ('582', 'ITALIAN', 0x37000): 47392, ('582', 'ENGLISH', 0x47000): 262432, ('582', 'ITALIAN', 0x47000): None}
AFTER = {('581', 0x47000): 1077152, ('582', 0x47000): 1071744}   # the model's lowest kept block, less the reader's end
def block(n): return n + 63 & ~31
for i in ('581', '582'):
    d = [x for x in os.listdir(root) if x.split('-')[0] == i][0]
    inv = {e['path'].upper(): e['bytes'] for e in json.load(open('%s/%s/startup-info.json' % (root, d)))['inventory'] if not e['flags'] & 2}
    pool = END - POOL[i]
    print('%s: pool %08X-%08X, %d bytes' % (d, POOL[i], END, pool))
    banks = {p.rsplit('/', 1)[-1][:-4]: n for p, n in inv.items() if p.endswith('.OSB')}
    at_bank = pool - block(VERTEX) - block(SOUND)
    kept = at_bank - sum(block(n) for n in LATER)
    for lease in LEASES:
        room = at_bank - 32 - lease
        out = []
        for b in ('ENGLISH', 'FRENCH', 'SPANISH', 'GERMAN', 'ITALIAN'):
            want = (banks[b] + 2047 & ~2047) + 1
            left = room - block(want)
            if (i, b, lease) in MODEL:
                m = MODEL[i, b, lease]
                assert (left < 0) == (m is None) and (m is None or m == left), (i, b, lease, left, m)
            out.append('%s %s' % (b, left if left >= 0 else 'REFUSED (%d short)' % -left))
        print('  reader 0x%X: left at the bank: %s' % (lease, ', '.join(out)))
        assert AFTER.get((i, lease), kept - 32 - lease) == kept - 32 - lease
        print('    after start-up %d bytes free in one piece; with the two text buffers kept %d' %
              (kept - 32 - lease, kept - 32 - lease - sum(block(n) for n in TEXT)))
    print('  banks:', ', '.join('%s %d' % (b, banks[b]) for b in ('ENGLISH', 'FRENCH', 'SPANISH', 'GERMAN', 'ITALIAN')))
