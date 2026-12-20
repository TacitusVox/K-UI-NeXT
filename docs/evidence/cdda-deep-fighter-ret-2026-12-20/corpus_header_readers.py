#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter RET study: which programs of the 426-program corpus read
the current disc's header at 8C008100 (what the BIOS's disc check, system
function 2, leaves there), and which of them reach that read from code.

Reads the owner's programs in place (run with python3 -I) and checks each
one's size and SHA-256 against the corpus record. Prints ids, titles,
counts and addresses only; never program bytes.

A program "names" 8C008100 when a mov.l @(disp,PC),Rn loads that value (or
its uncached alias AC008100). The SDK's current-header parse has a fixed
start (sts.l pr,@-r15; add #-4,r15; mov r4,r5; mov.l r4,@r15; then
mov.l =8C008100,r4), as in Deep Fighter (8C186656 in disc 226). For each
use of that parse, it finds the start of the routine that holds it (the
nearest push after padding, a return or a literal pool) and lists the code
that reaches that start: a literal load of its address or a bsr to it.
Calls through a table of pointers in data are not followed, so "no place
found" is not proof that the code never runs; and a found caller is not
proof that it runs at the start.

usage: python3 -I corpus_header_readers.py <games folder> <games.json> <out.txt>
"""
import hashlib
import json
import os
import struct
import sys

BASE = 0x8C010000
CURRENT = 0x0C008100            # 8C008100 with its region bits masked
FN = 0x0C0000E0                 # the BIOS system vector 8C0000E0, masked
PARSE_SHAPE = (0x4F22, 0x7FFC, 0x6543, 0x2F42)


def h(b, a):
    o = a - BASE
    return b[o] | b[o + 1] << 8 if 0 <= o < len(b) - 1 else None


def word_hits(b, value):
    """4-aligned file offsets holding the little-endian word `value`."""
    pat, out, i = struct.pack('<I', value), [], -1
    while True:
        i = b.find(pat, i + 1)
        if i < 0:
            return out
        if i % 4 == 0:
            out.append(i)


def loads_of(b, values):
    """(pc, register, value) of the mov.l @(disp,PC),Rn that load one of
    `values` (any of 8C/AC/0C region forms of each)."""
    out = []
    for v in values:
        for region in (0x80000000, 0xA0000000, 0x00000000):
            for lit in word_hits(b, (v & 0x1FFFFFFF) | region):
                at = BASE + lit
                for pc in range(max(BASE, at - 1024 - 4) & ~1, at, 2):
                    op = h(b, pc)
                    if op is not None and (op & 0xF000) == 0xD000 and \
                            (pc & ~3) + 4 + (op & 0xFF) * 4 == at:
                        out.append((pc, op >> 8 & 15, (v & 0x1FFFFFFF) | region))
    return sorted(set(out))


def bsr_to(b, target):
    out = []
    for pc in range(max(BASE, target - 4100), min(BASE + len(b) - 1, target + 4100), 2):
        op = h(b, pc)
        if op is not None and (op & 0xF000) == 0xB000:
            d = op & 0xFFF
            if pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d) == target:
                out.append(pc)
    return out


def reached(b, entry):
    return [pc for pc, _, _ in loads_of(b, [entry])] + bsr_to(b, entry)


def is_literal(b, addr):
    """True when some mov.l (or, for a halfword, mov.w) @(disp,PC) loads from addr."""
    for pc in range(max(BASE, addr - 1024 - 4) & ~1, addr, 2):
        op = h(b, pc)
        if op is None:
            continue
        if (op & 0xF000) == 0xD000 and addr % 4 == 0 and (pc & ~3) + 4 + (op & 0xFF) * 4 == addr:
            return True
        if (op & 0xF000) == 0x9000 and pc + 4 + (op & 0xFF) * 2 == addr:
            return True
    return False


def routine_start(b, site):
    """The start of the routine that holds `site`: the nearest push
    (sts.l pr,@-r15 or mov.l Rm,@-r15) before it that follows padding (nop),
    a return's delay slot, or a literal pool, not another push."""
    for a in range(site - 2, max(BASE, site - 0x1000) - 2, -2):
        op = h(b, a)
        if op is None or not (op == 0x4F22 or (op & 0xFF0F) == 0x2F06):
            continue
        prev = h(b, a - 2)
        if prev is None:
            return a
        if prev == 0x4F22 or (prev & 0xFF0F) == 0x2F06:
            continue
        if prev == 0x0009 or h(b, a - 4) == 0x000B or is_literal(b, a - 4 if a % 4 == 0 else a - 2):
            return a
    return None


def fn2_sites(b):
    """Calls of BIOS system function 2: a load of 8C0000E0 with mov #2,r4
    within the next eight instructions."""
    n = 0
    for pc, _, _ in loads_of(b, [FN]):
        if any(h(b, pc + 2 * k) == 0xE402 for k in range(-4, 9)):
            n += 1
    return n


def main():
    games, record, out_path = sys.argv[1:4]
    rows = json.load(open(record))
    lines, named, parse_users, checked, bad = [], 0, [], 0, []
    for g in rows:
        path = os.path.join(games, g['id'], g['boot'])
        try:
            b = open(path, 'rb').read()
        except OSError:
            bad.append((g['id'], 'missing'))
            continue
        if len(b) != g['program_bytes'] or hashlib.sha256(b).hexdigest() != g['program_sha256']:
            bad.append((g['id'], 'hash differs'))
            continue
        checked += 1
        uses = loads_of(b, [CURRENT])
        if not uses:
            continue
        named += 1
        parse = [pc - 8 for pc, reg, _ in uses
                 if reg == 4 and tuple(h(b, pc - 8 + 2 * k) for k in range(4)) == PARSE_SHAPE]
        line = '%-58s names 8C008100 at %d places; function 2 calls: %d' % (g['id'][:58], len(uses), fn2_sites(b))
        for p in parse:
            sites = reached(b, p)
            line += '; current-header parse %08X used at %s' % (p, ['%08X' % s for s in sites] or 'no place')
            for s in sites:
                e = routine_start(b, s)
                callers = reached(b, e) if e else []
                line += '\n      use %08X: routine start %s; reached by literal load or bsr from %d places%s' % (
                    s, '%08X' % e if e else 'not found', len(callers),
                    ', the first: %s' % ['%08X' % c for c in callers[:8]] if callers else ' (none found)')
            if sites:
                parse_users.append(g['id'])
        lines.append(line)
    lines.append('')
    lines.append('programs checked against the record: %d of %d; not checked: %s' % (checked, len(rows), bad))
    lines.append('programs that name 8C008100: %d' % named)
    lines.append('programs whose current-header parse is used from code: %d: %s' % (len(parse_users), parse_users))
    open(out_path, 'w').write('\n'.join(lines) + '\n')
    print('\n'.join(lines))


if __name__ == '__main__':
    main()
