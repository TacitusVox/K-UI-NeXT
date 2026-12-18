#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only CE layout checks on a normal RC1 build, before historical-label replay.

Run from the K-UI checkout with the KOS environment sourced.
python3 -B audit_ce_layout.py SCRATCH/pre SCRATCH/pre-evidence > layout.csv
The arguments are the build tree and packaged reader directory from replay.py.
"""
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

sys.path.insert(0, str(Path.cwd() / 'tools'))
from rebuild_distribution_wince import recipes
from runtime_package import verify

if not __debug__:
    raise SystemExit("Enable Python assertions to run this check")
tree, packages = map(Path, sys.argv[1:])
pins = json.loads(Path('config/distribution.json').read_text())['files']
old_text = b'K-UI V2.0.0 LAUNCH\0\0'
new_text = b'K-UI V3.0.0-rc.1 LAUNCH\0'
order = ['stage', 'resident-scif', 'resident-sci', 'resident-ide', 'resident-scia']


def sections(path):
    raw = subprocess.check_output(['sh-elf-objdump', '-h', path], text=True)
    matches = re.findall(r'\s+\d+ (\S+)\s+([0-9a-f]+)\s+(8[0-9a-f]{7})', raw)
    return {n: (int(addr, 16), int(size, 16)) for n, size, addr in matches}


def changed_words(a, b):
    assert len(a) == len(b) and len(a) % 4 == 0
    for i in range(0, len(a), 4):
        x, y = (struct.unpack_from('<I', data, i)[0] for data in (a, b))
        if x != y:
            yield i, x, y


def check(name, target):
    path = 'apps/games/' + name
    old = (Path('resources/distribution') / path).read_bytes()
    new = (packages / name).read_bytes()
    assert hashlib.sha256(old).hexdigest() == pins[path]
    assert verify(old)['build'] == verify(new)['build']
    assert len(new) == len(old) + 16
    assert old.count(old_text) == new.count(new_text) == 5
    # The two package-level sizes and two CRCs change. Inside the payload,
    # two stage-size words change, leaving the maps and capabilities intact.
    assert [i for i, _, _ in changed_words(old[:64], new[:64])] == [16, 28, 32, 60]
    root = (tree / target).parent
    stage = (root / 'stage.bin').read_bytes()
    pos = new.index(stage)
    assert pos == 0x2040 and new[pos:] == stage
    sizes = [(i, x, y) for i, x, y in changed_words(old[64:pos], new[64:pos])]
    assert sizes == [(i, len(stage)-16, len(stage)) for i in (0x2c, 0x11c)]
    # Compare with string positions and padding accounted for in memory.
    # Access to the files under review is strictly read-only.
    normalized = bytearray(new[:pos])
    addresses = 0
    offsets = []
    for index, part in enumerate(order):
        m = sections(root / (part + '.elf'))
        base = m['.entry'][0]
        raw = (root / (part + '.bin')).read_bytes()
        loc = new.index(raw)
        assert loc - 4*index == len(normalized)
        if part == 'stage':
            raw = raw[:m['.resident_blob'][0] - base]
        assert raw.count(new_text) == 1
        off = raw.index(new_text)
        assert old.index(old_text, len(normalized)) == len(normalized) + off
        offsets.append(hex(loc + off))
        if part == 'resident-scia':
            # The final string table ends just before 32-byte aligned data.
            text = (root / (part + '.map')).read_text().split('\n.rodata ', 1)[1]
            fill = re.search(r'\*fill\*\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)', text)
            pad = int(fill[1], 16) - base
            spare = int(fill[2], 16)
            assert (base + pad + spare) % 32 == 0 and pad > off
            assert raw[pad:pad+spare] == bytes(spare)
            raw = raw[:pad] + bytes(4) + raw[pad:]
        block = raw.replace(new_text, old_text)
        block += bytes(-len(block) % 4)
        before = old[len(normalized):len(normalized)+len(block)]
        for where, x, y in changed_words(before, block):
            assert 0x8c000000 <= x < y < 0x8d000000 and y-x in (4, 8, 12, 16, 32)
            assert any(m[k][0] <= base + where < sum(m[k])
                       for k in ('.entry', '.text', '.rodata'))
            addresses += 1
        normalized += block
    # Includes the CD music binding and excerpt blobs, and Armada's VMU hook.
    tail = len(normalized)
    assert new[tail+16:] == old[tail:]
    return [name, len(old), len(new), *offsets, spare, addresses, len(old)-tail]


roles = recipes(tree)
assert len(roles) == 24
writer = csv.writer(sys.stdout, lineterminator='\n')
writer.writerow(['file', 'shipped_bytes', 'rc1_bytes', *['rc1_banner_' + p for p in order],
                 'rc1_async_padding', 'shifted_address_words', 'unchanged_tail_bytes'])
for name, recipe in sorted(roles.items()):
    writer.writerow(check(name, recipe.target))
