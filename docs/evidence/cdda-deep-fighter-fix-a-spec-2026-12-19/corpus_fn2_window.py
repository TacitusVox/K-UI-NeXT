#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter fix A spec: which of the 426 corpus programs call BIOS
system function 2 (the disc check) and which name addresses in the window
fix A writes (8C008100-8C0081FF), the source it copies (8C008000-8C0080FF)
or the rest of Flycast's 7-sector reload (8C008200-8C00B8FF).

Reads the owner's programs in place (run with python3 -I), checks each one's
size and SHA-256 against the corpus record, and prints ids, counts and
addresses only, never program bytes.

A program "names" an address when a mov.l @(disp,PC),Rn loads it as a
32-bit literal, in any of its 0C/8C/AC region forms. A function 2 site is a
load of the system vector 8C0000E0 with mov #2,r4 within four instructions
before or eight after (as the diagnosis's corpus scan). For each site the
routine start and the code that reaches it by a literal load or a bsr are
found with the diagnosis's helpers; calls through tables in data are not
followed, so "no caller found" is not proof that it never runs.

A load of 8C008100 is "SDK" when it is the SDK's current-header parse
(sts.l pr,@-r15; add #-4,r15; mov r4,r5; mov.l r4,@r15; mov.l =8C008100,r4)
or loads the same literal word as that parse (its pointer accessor).

usage: python3 -I corpus_fn2_window.py <games folder> <games.json> <diag dir> <out.txt>
  <diag dir>: docs/evidence/cdda-deep-fighter-ret-2026-12-20 (its helpers)
"""
import hashlib
import importlib.util
import json
import os
import re
import sys
from collections import Counter

BASE = 0x8C010000
B1 = ('1147', '1322', '1324', '239', '226', '228', '230', '232', '1358', '1359', '1314', '1393', '449')
LITERAL = re.compile(rb'[\x00-\xff][\x80-\xbf]\x00[\x0c\x8c\xac]', re.S)


def helpers(diag):
    spec = importlib.util.spec_from_file_location('chr', os.path.join(diag, 'corpus_header_readers.py'))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def literal_loads(m, b):
    """{masked value: [(pc, reg, literal address)]} for 32-bit literals whose
    masked value lies in 0C008000-0C00BFFF and that some mov.l @(disp,PC) loads."""
    out = {}
    for hit in LITERAL.finditer(b):
        off = hit.start()
        if off % 4:
            continue
        v = int.from_bytes(b[off:off + 4], 'little')
        at = BASE + off
        for pc in range(max(BASE, at - 1024 - 4) & ~1, at, 2):
            op = m.h(b, pc)
            if op is not None and (op & 0xF000) == 0xD000 and (pc & ~3) + 4 + (op & 0xFF) * 4 == at:
                out.setdefault(v & 0x1FFFFFFF, []).append((pc, op >> 8 & 15, at, v))
    return out


def fn2_sites(m, b):
    sites = []
    for pc, _, _ in m.loads_of(b, [m.FN]):
        if any(m.h(b, pc + 2 * k) == 0xE402 for k in range(-4, 9)):
            sites.append(pc)
    return sorted(set(sites))


def main():
    games, record, diag, out_path = sys.argv[1:5]
    m = helpers(diag)
    rows = json.load(open(record))
    lines, bad, checked = [], [], 0
    tally = {k: [] for k in ('fn2', 'fn2_called', 'w8100', 'w8100_nonsdk', 'w8000', 'w8000_nonsdk',
                             'w8200', 'fn2_and_w8100_nonsdk', 'fn2_and_w8000_nonsdk',
                             'w8200_other', 'w8200_other_fn2_called')}
    route = {}
    values = {'8C008000-80FF': Counter(), '8C008100-81FF': Counter(), '8C008200-B8FF': Counter()}
    for g in rows:
        gid = g['id']
        path = os.path.join(games, gid, g['boot'])
        try:
            b = open(path, 'rb').read()
        except OSError:
            bad.append((gid, 'missing'))
            continue
        if len(b) != g['program_bytes'] or hashlib.sha256(b).hexdigest() != g['program_sha256']:
            bad.append((gid, 'hash differs'))
            continue
        checked += 1
        r = g.get('route_gui_4d4dcff77494', {}).get('new_vmu_off', '?')
        route[gid] = r
        sites = fn2_sites(m, b)
        called = []
        for s in sites:
            e = m.routine_start(b, s)
            c = m.reached(b, e) if e else []
            called.append((s, e, len(c)))
        lits = literal_loads(m, b)
        # The SDK's current-header parse and the literal word it loads 8C008100 from.
        # A load of 8C008100 is the SDK's when it is the current-header parse
        # (the diagnosis's shape), or the SDK's twin form: a load of 8C008000
        # into the same register within the 0x60 bytes before it (the twin
        # boot-header parse, padded to its own routine), or any load of
        # 8C008000 at most 4 bytes before it (the accessor that returns both).
        boot_loads = [(pc, reg) for pc, reg, at, v in lits.get(0x0C008000, [])]
        sdk_words, boot_words = set(), set()
        for pc, reg, at, v in lits.get(0x0C008100, []):
            shape = tuple(m.h(b, pc - 8 + 2 * k) for k in range(4)) == m.PARSE_SHAPE
            twin = [q for q, r in boot_loads if 0 < pc - q <= 4 or (0 < pc - q <= 0x60 and r == reg)]
            if shape or twin:
                sdk_words.add(at)
                for q in twin:
                    boot_words.update(a for p2, r2, a, v2 in lits[0x0C008000] if p2 == q)

        def window(lo, hi, sdk):
            named, non = {}, {}
            for v, uses in lits.items():
                if lo <= v < hi:
                    for pc, reg, at, raw in uses:
                        named.setdefault(raw, []).append(pc)
                        if at not in sdk:
                            non.setdefault(raw, []).append(pc)
            return named, non
        w81, w81n = window(0x0C008100, 0x0C008200, sdk_words)
        w80, w80n = window(0x0C008000, 0x0C008100, boot_words)
        w82, _ = window(0x0C008200, 0x0C00B900, set())
        w82_other = {raw: pcs for raw, pcs in w82.items() if raw & 0x1FFFFFFF != 0x0C008300}
        for key, d in (('8C008000-80FF', w80), ('8C008100-81FF', w81), ('8C008200-B8FF', w82)):
            values[key].update(set('%08X' % raw for raw in d))
        if sites:
            tally['fn2'].append(gid)
        if any(n for _, _, n in called):
            tally['fn2_called'].append(gid)
        if w81:
            tally['w8100'].append(gid)
        if w81n:
            tally['w8100_nonsdk'].append(gid)
            if sites:
                tally['fn2_and_w8100_nonsdk'].append(gid)
        if w80:
            tally['w8000'].append(gid)
        if w80n:
            tally['w8000_nonsdk'].append(gid)
            if sites:
                tally['fn2_and_w8000_nonsdk'].append(gid)
        if w82:
            tally['w8200'].append(gid)
        if w82_other:
            tally['w8200_other'].append(gid)
            if any(n for _, _, n in called):
                tally['w8200_other_fn2_called'].append(gid)
        if not (sites or w81 or w80 or w82) and gid.split('-')[0] not in B1:
            continue

        def fmt(d):
            return ' '.join('%08X@%s' % (raw, ','.join('%08X' % p for p in pcs)) for raw, pcs in sorted(d.items())) or '-'
        lines.append('%s  route(new,vmu off,4d4dcff77494)=%s' % (gid, r))
        lines.append('    function 2 sites: %s' % (' '.join('%08X(start %s, reached from %d)' % (
            s, '%08X' % e if e else '?', n) for s, e, n in called) or 'none'))
        lines.append('    8C008100-81FF named: %s; outside the SDK parse word: %s' % (fmt(w81), fmt(w81n)))
        lines.append('    8C008000-80FF named: %s; outside the SDK parse word: %s' % (fmt(w80), fmt(w80n)))
        lines.append('    8C008200-B8FF named: %s' % fmt(w82))

    def ids(k):
        return '%d: %s' % (len(tally[k]), ' '.join(x.split('-')[0] for x in tally[k]))
    standalone = [x for x in tally['fn2'] if route[x].startswith('standalone')]
    lines += ['', 'programs checked against the record: %d of %d; not checked: %s' % (checked, len(rows), bad),
              'with a function 2 site: ' + ids('fn2'),
              'with a function 2 site reached by a literal load or bsr: ' + ids('fn2_called'),
              'naming 8C008100-81FF: ' + ids('w8100'),
              'naming 8C008100-81FF outside the SDK parse word: ' + ids('w8100_nonsdk'),
              '  of them with a function 2 site: ' + ids('fn2_and_w8100_nonsdk'),
              'naming 8C008000-80FF: ' + ids('w8000'),
              'naming 8C008200-8C00B8FF: ' + ids('w8200'),
              'naming 8C008200-8C00B8FF other than 8C008300 (the bootstrap entry): ' + ids('w8200_other'),
              '  of them with a function 2 site reached by a literal load or bsr: ' + ids('w8200_other_fn2_called'),
              'function 2 site and route new/VMU off = standalone* under 4d4dcff77494 [record]: %d of %d standalone*' % (
                  len(standalone), sum(1 for v in route.values() if v.startswith('standalone')))]
    for key, c in values.items():
        lines.append('values named in %s (programs naming each): %s' % (key, ' '.join(
            '%s:%d' % kv for kv in sorted(c.items(), key=lambda kv: (-kv[1], kv[0])))))

    open(out_path, 'w').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
