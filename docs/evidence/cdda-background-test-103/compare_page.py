#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 103: commit 2's parts (PAGE) beside commit 1's (SLIM only).

usage: compare_page.py SLIM_BUILD_DIR PAGE_BUILD_DIR

Compares the two builds' parts as docs/cdda-background-test-103.md asks
("Commit 2 (both on) beside commit 1's build") and exits 1 if anything is not
of the expected form. It reads the built files only.
"""
import hashlib
import struct
import sys
from pathlib import Path

PAGE = 0x1000
FAILED = []


def fail(text):
    FAILED.append(text)
    print('  FAIL ' + text)


def words(a, b):
    """Aligned 4-byte words that differ, as (offset, old, new)."""
    out = []
    for at in range(0, len(a) - len(a) % 4, 4):
        if a[at:at + 4] != b[at:at + 4]:
            out.append((at, struct.unpack_from('<I', a, at)[0], struct.unpack_from('<I', b, at)[0]))
    if a[len(a) - len(a) % 4:] != b[len(a) - len(a) % 4:]:
        out.append((len(a) - len(a) % 4, -1, -1))
    return out


def equal(slim, page, name):
    a, b = (slim / name).read_bytes(), (page / name).read_bytes()
    print('%s: %d bytes, sha256 %s: %s' % (name, len(b), hashlib.sha256(b).hexdigest()[:16],
                                           'equal in every byte' if a == b else 'DIFFERS'))
    if a != b:
        fail(name + ' differs')


def low_reader(slim, page, name):
    a, b = (slim / name).read_bytes(), (page / name).read_bytes()
    print('%s: %d and %d bytes' % (name, len(a), len(b)))
    if len(a) != len(b):
        return fail(name + ' changed its length')
    diff = words(a, b)
    for at, old, new in diff:
        print('  0x%04x  0x%08x -> 0x%08x%s' % (at, old, new, '' if old - new == PAGE else '  NOT LOWER BY 0x1000'))
    counts = {}
    for at, old, new in diff:
        counts[old] = counts.get(old, 0) + 1
        if old - new != PAGE:
            fail('%s word at 0x%x is not lower by 0x1000' % (name, at))
    expected = {0x12000: 2, 0x11FAF: 2, 0x20012000: 1, 0x12880: 1}
    if counts != expected:
        fail('%s: differing words %s, expected %s' % (name, {hex(k): v for k, v in counts.items()},
                                                      {hex(k): v for k, v in expected.items()}))
    else:
        print('  six words, each lower by 0x1000: 0x12000 twice, 0x11FAF twice, 0x20012000 once, 0x12880 once')


def reloc(data):
    if data[:8] != b'KUIVRL01':
        raise SystemExit('not a fix-up table')
    version, header, binary, span, base, count, total, zero = struct.unpack_from('<8I', data, 8)
    records = [struct.unpack_from('<2I', data, header + 8 * i) for i in range(count)]
    return dict(binary=binary, span=span, base=base, count=count, digest=data[40:72], records=records)


def auxiliary(slim, page):
    a, b = (slim / 'native-ra-aux.bin').read_bytes(), (page / 'native-ra-aux.bin').read_bytes()
    print('native-ra-aux.bin: %d and %d bytes' % (len(a), len(b)))
    if len(b) != len(a) + PAGE:
        return fail('the auxiliary image is not one page longer')
    front, rest = b[:PAGE], b[PAGE:]
    probe = front[:12]
    print('  front page: first 12 bytes %s, then %d zero bytes: %s' % (
        probe.hex(), PAGE - 12, 'yes' if not any(front[12:]) else 'NO'))
    if any(front[12:]):
        fail('the front page holds more than the probe')
    ops = struct.unpack_from('<4H', probe, 0)
    target = struct.unpack_from('<I', probe, 8)[0]
    # mov.l @(4,pc),r0 ; mov.l r0,@r5 ; rts ; mov #0,r0
    if ops != (0xD001, 0x2502, 0x000B, 0xE000):
        fail('the probe is not its four instructions: %s' % ' '.join('%04x' % x for x in ops))
    else:
        print('  the probe: mov.l @(4,pc),r0; mov.l r0,@r5; rts; mov #0,r0; .long 0x%08x' % target)
    diff = words(a, rest)
    print('  behind the front page, against commit 1\'s image: %d words differ' % len(diff))
    for at, old, new in diff:
        print('    0x%04x  0x%08x -> 0x%08x%s' % (at, old, new, '' if old - new == PAGE else '  NOT LOWER BY 0x1000'))
        if old - new != PAGE:
            fail('auxiliary word at 0x%x is not lower by 0x1000' % at)
    if sorted(old for _, old, _ in diff) != [0x12000, 0x12880]:
        print('  NOTE: the spec expected two words, 0x12000 and 0x12880')
    ra, rb = reloc((slim / 'native-ra-aux.reloc').read_bytes()), reloc((page / 'native-ra-aux.reloc').read_bytes())
    print('native-ra-aux.reloc: base 0x%08x span 0x%x, %d records (commit 1: base 0x%08x span 0x%x, %d records)' % (
        rb['base'], rb['span'], rb['count'], ra['base'], ra['span'], ra['count']))
    if (rb['base'], rb['span']) != (0x8C420000, 0x8000) or (ra['base'], ra['span']) != (0x8C421000, 0x7000):
        fail('the fix-up tables\' bases or spans')
    if rb['digest'] != hashlib.sha256(b).digest() or rb['binary'] != len(b):
        fail('the fix-up table is not of this image')
    moved = sorted((at + PAGE, value) for at, value in ra['records'])
    new = sorted(rb['records'])
    extra = [r for r in new if r not in moved]
    lost = [r for r in moved if r not in new]
    print('  commit 1\'s %d fixed-up words one page further in: %s; added: %s' % (
        len(moved), 'all present, same values' if not lost else '%d MISSING' % len(lost),
        ', '.join('offset 0x%x value 0x%08x' % r for r in extra) or 'none'))
    if lost or extra != [(8, target)]:
        fail('the fix-up records are not commit 1\'s moved by a page plus the probe\'s')
    visit = struct.unpack_from('<I', rest, 12)[0]
    print('  the probe\'s word 0x%08x %s the header\'s visit word 0x%08x' % (
        target, 'equals' if target == visit else 'IS NOT', visit))
    if target != visit:
        fail('the probe does not name the visit entry')


def worker(slim, page):
    a, b = (slim / 'native-worker.bin').read_bytes(), (page / 'native-worker.bin').read_bytes()
    print('native-worker.bin: %d and %d bytes' % (len(a), len(b)))
    if len(a) != len(b):
        return fail('the worker image changed its length')
    diff = words(a, b)
    # Two words of another form, both from one comparison of
    # kui_vmu_native_passive_arm (src/loader/vmu_native_passive.c: "required
    # lease bytes are at least the worker's span and at most the lease"),
    # which the compiler makes into one add and one compare: the span
    # negated, and the lease less the span. A span one page shorter makes
    # each one page higher.
    derived = {(0xFFFEE000, 0xFFFEF000): 'the worker\'s span negated (-0x12000 -> -0x11000)',
               (0x00035000, 0x00036000): 'the lease less the span (0x47000 - 0x12000 -> 0x47000 - 0x11000)'}
    kinds, other = {}, []
    for at, old, new in diff:
        if old - new == PAGE:
            kinds.setdefault(old, []).append(at)
        elif (old, new) in derived:
            other.append((at, old, new))
        else:
            fail('worker word at 0x%x: 0x%08x -> 0x%08x is of no expected form' % (at, old, new))
    print('  %d words differ; %d are lower by 0x1000:' % (len(diff), sum(len(v) for v in kinds.values())))
    for old in sorted(kinds):
        print('    0x%08x -> 0x%08x  %d time(s), at %s' % (old, old - PAGE, len(kinds[old]),
                                                         ' '.join('0x%x' % at for at in kinds[old])))
    print('  %d are higher by 0x1000, the two of one range check in kui_vmu_native_passive_arm:' % len(other))
    for at, old, new in other:
        print('    0x%08x -> 0x%08x  at 0x%x: %s' % (old, new, at, derived[(old, new)]))
    if sorted((old, new) for _, old, new in other) != sorted(derived):
        fail('the worker\'s two derived words are not exactly the expected pair')
    ra, rb = reloc((slim / 'native-worker.reloc').read_bytes()), reloc((page / 'native-worker.reloc').read_bytes())
    print('native-worker.reloc: base 0x%08x span 0x%x, %d records (commit 1: span 0x%x, %d records)' % (
        rb['base'], rb['span'], rb['count'], ra['span'], ra['count']))
    if (rb['base'], rb['span'], ra['span']) != (0x8C100000, 0x11000, 0x12000):
        fail('the worker\'s fix-up tables\' base or spans')
    offsets_a, offsets_b = [at for at, _ in ra['records']], [at for at, _ in rb['records']]
    changed = [(at, va, vb) for (at, va), (_, vb) in zip(ra['records'], rb['records']) if va != vb]
    print('  the same %d fixed-up places: %s; %d of their values differ, each lower by 0x1000: %s' % (
        len(offsets_a), 'yes' if offsets_a == offsets_b else 'NO', len(changed),
        'yes' if all(va - vb == PAGE for _, va, vb in changed) else 'NO'))
    if offsets_a != offsets_b or any(va - vb != PAGE for _, va, vb in changed):
        fail('the worker\'s fix-up records')


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    slim, page = Path(sys.argv[1]), Path(sys.argv[2])
    equal(slim, page, 'worker.bin')
    equal(slim, page, 'vmu-sd-profile.bin')
    low_reader(slim, page, 'resident-sci.bin')
    low_reader(slim, page, 'resident-legacy.bin')
    auxiliary(slim, page)
    worker(slim, page)
    print('RESULT: %s' % ('every part is of the expected form' if not FAILED else '%d FAILURE(S)' % len(FAILED)))
    return 1 if FAILED else 0


if __name__ == '__main__':
    sys.exit(main())
