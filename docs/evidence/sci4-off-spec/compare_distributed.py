#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Today's residents against the residents inside a distributed module.

usage: compare_distributed.py DISTRIBUTED.kui BUILD_RETAIL_DIR

The stage carries its residents as plain bytes (src/loader/retail_stage.S,
.incbin). A distributed module has no symbols, so each of today's residents
(BUILD_RETAIL_DIR/resident-{scif,sci,ide,scia}.bin, load address from its
.elf) is found in the module by the entry code the four share (its first 24
bytes, four times, in .incbin order) and aligned byte by byte (difflib).
Every differing run is widened to whole 32-bit words where both sides have
the same length, and put in one of three classes:

  text     both sides, with the four bytes before and after, are printable
           ASCII or NUL (a version or build string)
  address  32-bit little-endian words that each differ by exactly the bytes
           the text grew by, the old value pointing into the resident at or
           after the text that grew
  OTHER    anything else: a real difference in code or data

Then the part in front of the residents (the entry and the stage): its size
in both modules, and every text of eight characters or more that today's
holds there and the distributed module holds nowhere.

Host only. Exit 1 if any run is OTHER."""
import difflib
import re
import struct
import sys
from pathlib import Path

module = Path(sys.argv[1]).read_bytes()[64:]
directory = Path(sys.argv[2])


def load_address(elf):
    data = elf.read_bytes()
    assert data[:6] == b'\x7fELF\x01\x01', 'not a little-endian ELF32'
    phoff, = struct.unpack_from('<I', data, 28)
    phentsize, phnum = struct.unpack_from('<HH', data, 42)
    loads = [struct.unpack_from('<IIIIIIII', data, phoff + i * phentsize) for i in range(phnum)]
    return min(entry[2] for entry in loads if entry[0] == 1 and entry[4])


def printable(data):
    return all(byte == 0 or 32 <= byte < 127 for byte in data)


def show(data):
    return repr(data.decode('latin1')) if printable(data) else data.hex()


# The four residents begin with the same entry code and stand in this order (.incbin order).
order = ('scif', 'sci', 'ide', 'scia')
entry = (directory / 'resident-sci.bin').read_bytes()[:24]
starts = [i for i in range(len(module) - 24) if module.startswith(entry, i)]
assert len(starts) == 4, 'expected four residents in the module, found %d' % len(starts)
others = 0
for name in order:
    new = (directory / ('resident-%s.bin' % name)).read_bytes()
    assert new[:24] == entry, '%s does not begin with the shared entry code' % name
    base = load_address(directory / ('resident-%s.elf' % name))
    start = starts[order.index(name)]
    following = starts[order.index(name) + 1:order.index(name) + 2]
    window = module[start:following[0]] if following else module[start:start + len(new) + 64]
    runs = [op for op in difflib.SequenceMatcher(None, window, new, autojunk=False).get_opcodes() if op[0] != 'equal']
    old_bytes = len(window)
    if not following and runs and runs[-1][0] == 'delete' and runs[-1][2] == len(window):
        old_bytes = runs.pop()[1]  # the last resident: the window's surplus is not the resident
    text = [run for run in runs if printable(window[run[1]:run[2]]) and printable(new[run[3]:run[4]])
            and run[2] - run[1] != run[4] - run[3]]
    growth = sum((run[4] - run[3]) - (run[2] - run[1]) for run in text)
    grown_at = min((run[1] for run in text), default=old_bytes)
    counts = {'text': 0, 'address': 0, 'OTHER': 0}
    print('%s: at module offset %d, loaded at %08x; distributed %d bytes, today %d bytes' % (
        name, start, base, old_bytes, len(new)))
    for run in runs:
        tag, a0, a1, b0, b1 = run
        old, now = window[a0:a1], new[b0:b1]
        kind = 'OTHER'
        if a1 - a0 == b1 - b0 and (b0 - a0) % 4 == 0:
            lo, hi, shift = b0 & ~3, (b1 + 3) & ~3, b0 - a0
            pairs = list(zip(struct.unpack_from('<%dI' % ((hi - lo) // 4), window, lo - shift),
                             struct.unpack_from('<%dI' % ((hi - lo) // 4), new, lo)))
            if growth and all(n == o or (n - o == growth and base + grown_at <= o < base + 0x10000) for o, n in pairs):
                kind = 'address'
                old, now = window[lo - shift:hi - shift], new[lo:hi]
        # Text only inside a string: the bytes around the run are text on both sides too.
        if kind == 'OTHER' and printable(window[max(a0 - 4, 0):a1 + 4]) and printable(new[max(b0 - 4, 0):b1 + 4]):
            kind = 'text'
        counts[kind] += 1
        print('  %-7s distributed+%05x %-30s today+%05x %s' % (kind, a0, show(old)[:30], b0, show(now)[:30]))
    others += counts['OTHER']
    print('  => %d differing runs: %d text, %d address, %d OTHER; the text grew by %d bytes at distributed+%05x' % (
        len(runs), counts['text'], counts['address'], counts['OTHER'], growth, grown_at))
print('OTHER runs in the four residents: %d' % others)

today = (directory / 'retail-physical.kui').read_bytes()[64:]
front = min(i for i in range(len(today) - 24) if today.startswith(entry, i))
texts = re.compile(rb'[ -~]{8,}')
print('\nin front of the residents: distributed %d bytes, today %d bytes' % (starts[0], front))
print('texts there today that the distributed module holds nowhere (code can read as text too):')
for text in sorted(set(texts.findall(today[:front])) - set(texts.findall(module))):
    print('  %r' % text.decode('latin1'))
sys.exit(1 if others else 0)
