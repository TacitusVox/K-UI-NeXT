#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCI route re-bind spec: which registers the SDK hardware initializer's
table writes.
The initializer walks a table of (address, value) pairs that ends at a zero
address and stores each value at its address. This prints how many pairs
the table at TABLE holds and where their addresses lie, by area: the
system bus controller (A05F6800 to A05F7FFF), the processor's own
registers (FF000000 and above: the serial interface, the DMA controller,
the ports and the timers are there), and anything else. It also prints the
two words the initializer passes to the vector installer.
Prints counts and addresses only.
usage: python3 -I hwinit_table.py PROGRAM TABLE ARG_WORD ARG_WORD [--base 8c010000]"""
import sys, struct
args = sys.argv[1:]; base = 0x8c010000
if '--base' in args:
    i = args.index('--base'); base = int(args[i + 1], 16); del args[i:i + 2]
d = open(args[0], 'rb').read()
def word(a): return struct.unpack_from('<I', d, a - base)[0]
at = int(args[1], 16); pairs = []
while len(pairs) < 256:
    reg = word(at)
    if reg == 0: break
    pairs.append(reg); at += 8
bus = [r for r in pairs if 0xa05f6800 <= r <= 0xa05f7fff]
cpu = [r for r in pairs if r >= 0xff000000]
other = [r for r in pairs if r not in bus and r not in cpu]
print('table at %s: %d pairs, ending at %08x' % (args[1], len(pairs), at))
print('  system bus controller: %d (%08x to %08x)' % (len(bus), min(bus), max(bus)) if bus else '  system bus controller: 0')
print('  processor registers (FF000000 and above): %d%s' % (len(cpu), ' ' + ' '.join('%08x' % r for r in cpu) if cpu else ''))
print('  elsewhere: %d%s' % (len(other), ' ' + ' '.join('%08x' % r for r in other) if other else ''))
for a in args[2:]:
    print('word at %s: %08x' % (a, word(int(a, 16))))
