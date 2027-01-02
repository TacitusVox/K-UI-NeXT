#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The pack New reader takes the card's interrupt again in the program a pack
disc's first program starts (docs/pack-new-spec.md).

    python3 tests/test_pack_rebind.py [PROGRAM ...]

The delivered reader's own code runs in tests/sh4_mini.py through
tests/pack_hook_model.py. The programs here are authored: no SDK code, but
words with the sums the reader knows. With PROGRAM files (private, loaded at
8C010000) it also gives the reader each of them as the second program and
compares what it derives with K-UI's own search, src/core/
native_sdk_sci_family.c. No cache, interrupt, disc or card is modelled.
"""
import hashlib
import os
import random
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from pack_hook_model import LOAD, SOURCE, VBR, Hand, place, poke, word
from pack_rebind_layouts import pointer, rows

MODULE = ROOT / 'docs/evidence/pack-new/retail-native-pack-e721601c9dd6.kui'
MODULE_SHA = '9b82e9a9e1dbe9fbbe97de85f49754bda60611a10537f74a65e0535d9413b3de'
RESIDENT = (62188, 14780)                  # the low resident in the module
ENTRY, CALLBACK, FIRMWARE = 0x8C006F6A, 0x8C007070, 0x8C007A50
M32, PHYSICAL = 0xFFFFFFFF, 0x1FFFFFFF
FIRST = dict(at=0x8C020000, layout=1)


def reader():
    if 'KUI_PACK_REBIND_BUILD' in os.environ:   # a build that is not committed yet
        folder = Path(os.environ['KUI_PACK_REBIND_BUILD'])
        names = subprocess.run([os.environ.get('NM', 'sh-elf-nm'), str(folder / 'resident-sci.elf')], check=True,
                               capture_output=True, text=True).stdout
        return ((folder / 'resident-sci.bin').read_bytes(),
                *(int(re.search(r'(\w+) [TB] _%s\n' % name, names)[1], 16)
                  for name in ('kui_retail_gd_c0_hook', 'kui_retail_sdk_sci_entry', 'kui_retail_original_menu')))
    module = MODULE.read_bytes()
    assert hashlib.sha256(module).hexdigest() == MODULE_SHA, 'another pack New module'
    return module[RESIDENT[0]:sum(RESIDENT)], ENTRY, CALLBACK, FIRMWARE


class Program:
    """An authored program: an SDK family of one layout, and the table it installs."""

    def __init__(self, at, layout, p1=False, nested=False, seed=1):
        event, total = rows()[layout]
        self.early = layout == 3
        form = at if p1 else at & PHYSICAL
        self.at, self.end, pick = at, event, random.Random(seed)
        normal = form + (0x34 if self.early else 0x8C)
        fpu = form + (0x180 if self.early else event // 2 + 0x28)
        self.original = (at - 0x900) & (M32 if p1 else PHYSICAL)
        self.roles = at, normal, fpu, self.original
        code = [pick.randrange(0x10000000) | 0x40000000 for _ in range(event // 4)]
        code[10 if self.early else 19] = form + event
        code[12 if self.early else 22] = fpu if nested else normal
        code[40] = 0
        code[40] = (total - sum(w for w in code[:-2] if not pointer(w))) & M32
        assert not pointer(code[40])
        self.code, self.selected = code, fpu if nested else normal
        self.literal = form + event + 4

    def load(self, m):
        place(m, self.at, struct.pack('<%dI' % len(self.code), *self.code))
        if self.early:
            poke(m, self.at - 4, self.selected)
        poke(m, self.original + (0xB8 if self.early else 0xE8), self.literal)

    def install(self, m):
        count = 13 if self.early else 24
        for i in range(count):
            poke(m, VBR + 0x600 + 4 * i, word(m, self.at + 4 * i))
        poke(m, VBR + 0x600 + 4 * (11 if self.early else 20), 0x11223344)   # the vector's own scratch word
        poke(m, VBR + 0x25C, self.original)
        poke(m, VBR + 0x260, self.original)


def state(hand):
    return [word(hand.m, hand.region + a) for a in (0, 4, 8, 12, 16, 0x530, 0x534, 0x538)]


def started(image):
    """The first program, with the route the reader makes for it."""
    first = Program(**FIRST)
    hand = Hand(first.roles, *image)
    first.load(hand.m)
    first.install(hand.m)
    hand.first_call()
    assert hand.bound() and state(hand)[:5] == [*first.roles, SOURCE]
    return hand


def hand_over(hand):
    """Another program's SDK starts: a new table, and nothing of the old program."""
    hand.m.ram[0xF400:0x10000] = bytes(0xC00)
    hand.m.ram[0x10000:0x40000] = bytes(0x30000)


def authored(image):
    made = refused = 0
    for layout in range(4):
        for p1 in (False, True):
            for nested in (False, True):
                hand = started(image)
                hand_over(hand)
                second = Program(0x8C031234 & ~3, layout, p1, nested, seed=layout + 7)
                second.load(hand.m)
                hand.first_call()               # before its SDK has made the table
                assert not hand.bound()
                second.install(hand.m)
                hand.first_call()
                assert hand.bound(), (layout, p1, nested)
                assert state(hand)[:5] == [*second.roles, SOURCE]
                before = bytes(hand.m.ram)
                hand.first_call()               # and it stays as it is
                assert hand.bound() and bytes(hand.m.ram[0xF400:0x40000]) == before[0xF400:0x40000]
                made += 1
        scratch = 11 if layout == 3 else 20
        changes = [('code word %d' % i, lambda m, s, i=i: poke(m, s.at + 4 * i, word(m, s.at + 4 * i) ^ 4))
                   for i in (0, 9, 30, 100, rows()[layout][0] // 4 - 3)]
        changes += [('vector word %d' % i, lambda m, s, i=i: poke(m, VBR + 0x600 + 4 * i, word(m, VBR + 0x600 + 4 * i) ^ 4))
                    for i in range(12) if i != scratch]
        changes += [
            ('the literal', lambda m, s: poke(m, s.original + (0xB8 if s.early else 0xE8), s.literal + 4)),
            ('its own handler in both', lambda m, s: [poke(m, VBR + a, 0x0C012340) for a in (0x25C, 0x260)]),
            ('its own receive handler', lambda m, s: poke(m, VBR + 0x260, 0x0C012340)),
            ('its own error handler', lambda m, s: poke(m, VBR + 0x25C, 0x0C012340)),
            ('no table', lambda m, s: [poke(m, VBR + a, 0) for a in (0x25C, 0x260)]),
            ('another table base', lambda m, s: setattr(m, 'vbr', VBR + 0x80))]
        for name, change in changes:
            hand = started(image)
            hand_over(hand)
            second = Program(0x8C031234 & ~3, layout)
            second.load(hand.m)
            second.install(hand.m)
            change(hand.m, second)
            before = bytes(hand.m.ram[0xF400:0x40000])
            hand.first_call()
            assert not hand.bound(), (layout, name)
            assert before == bytes(hand.m.ram[0xF400:0x40000]), (layout, name)
            refused += 1
    print('authored programs: route made again %d times; refused with the table unchanged %d times' % (made, refused))


def owners(image, files):
    with tempfile.TemporaryDirectory() as work:
        source, binary = Path(work) / 'find.c', Path(work) / 'find'
        source.write_text('#include "kui/native_sdk_sci_family.h"\n#include <stdio.h>\n'
                          'static unsigned char p[16u<<20];int main(int n,char **v){for(int i=1;i<n;++i){FILE *f=fopen(v[i],"rb");'
                          'size_t s=fread(p,1,sizeof(p),f);fclose(f);struct kui_native_sdk_sci_family r={0};'
                          'int k=kui_native_sdk_sci_family_find(p,s,0x8c010000u,&r);'
                          'printf("%d %x %x %x %x\\n",k,r.vector,r.normal,r.fpu,r.original);}return 0;}\n')
        subprocess.run([os.environ.get('CC', 'cc'), '-O1', '-I', str(ROOT / 'include'), '-o', str(binary), str(source),
                        *(str(ROOT / 'src/core' / n) for n in ('native_sdk_sci_family.c', 'hash.c', 'data.c'))], check=True)
        found = subprocess.run([str(binary), *files], check=True, capture_output=True, text=True).stdout.splitlines()
    hand, made, other, missed = started(image), 0, 0, []
    for name, line in zip(files, found, strict=True):
        known, *roles = [int(w, 16) for w in line.split()]
        if known != 1:
            other += 1
            continue
        hand_over(hand)
        hand.m.ram[0x10000:0xC00000] = bytes(0xBF0000)
        place(hand.m, LOAD, Path(name).read_bytes()[:0xBF0000])
        early = roles[1] & PHYSICAL == (roles[0] & PHYSICAL) + 0x34
        for i in range(13 if early else 24):
            poke(hand.m, VBR + 0x600 + 4 * i, word(hand.m, roles[0] + 4 * i))
        poke(hand.m, VBR + 0x25C, roles[3])
        poke(hand.m, VBR + 0x260, roles[3])
        hand.first_call()
        if hand.bound():
            assert state(hand)[:4] == roles, (name, [hex(x) for x in state(hand)[:4]], [hex(x) for x in roles])
            made += 1
        else:
            missed.append(name)
    print('private programs: route made with the roles of K-UI\'s search in %d, not made in %d; the search refuses %d'
          % (made, len(missed), other))
    return missed


def main():
    image = reader()
    authored(image)
    if sys.argv[1:]:
        for name in owners(image, sys.argv[1:]):
            print('  not made:', Path(name).name)
    print('PACK_REBIND PASS')


if __name__ == '__main__':
    main()
