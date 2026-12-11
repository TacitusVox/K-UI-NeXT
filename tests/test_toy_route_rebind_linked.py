#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The serial route bound again (docs/cdda-sci-route-rebind-spec.md, 5.3):
the linked CD music reader's auxiliary, on the pattern of the spec's
evidence folder's hook_sites.py.

- The routine kui_wire_route_hook lies in the front page, 8C420000 to
  8C421000, and the auxiliary's relocation record still has exactly one
  entry there (the routine adds none).
- The routine is called from exactly two places, by a literal load of its
  address and a jsr of that register, inside toy_cdda_fill and
  toy_ahead_pump (the two take-overs, inlined there).
- The two calls of the low reader's table hook under a running stream are
  still there, in the same two functions, and so is the one unhook: the
  table's address is the word at offset 56 of the auxiliary's
  configuration, hook the word at offset 20 of the table, unhook at 24.
- The routine holds no ldc and exactly one stc vbr.
- The image's and the record's sizes and the stage's end, which the
  delivery record states.

usage: test_toy_route_rebind_linked.py BUILD [IMAGE_BYTES RECORD_MOST STAGE_END]
(the defaults are this reader's: 30,688 bytes, at most 2,688, 8CED4FC8)"""
import re
import struct
import subprocess
import sys

FRONT, FRONT_END = 0x8c420000, 0x8c421000
ROUTINE = '_kui_wire_route_hook'


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def symbol(elf, name):
    for line in run('sh-elf-nm', '-S', elf).splitlines():
        part = line.split()
        if part[-1] == name:
            return int(part[0], 16), int(part[1], 16) if len(part) == 4 else 0
    raise SystemExit('FAIL %s has no %s' % (elf, name))


def main():
    build = sys.argv[1]
    image_bytes = int(sys.argv[2]) if len(sys.argv) > 2 else 30688
    record_most = int(sys.argv[3]) if len(sys.argv) > 3 else 2688
    stage_end = int(sys.argv[4], 16) if len(sys.argv) > 4 else 0x8ced4fc8
    aux = build + '/native-ra-aux.elf'
    failures = []

    def need(ok, text):
        if not ok:
            failures.append(text)

    at, size = symbol(aux, ROUTINE)
    need(FRONT <= at and size and at + size <= FRONT_END,
         'the routine lies at %08x, 0x%x bytes, outside the front page' % (at, size))

    record = open(build + '/native-ra-aux.reloc', 'rb').read()
    header = struct.unpack_from('<I', record, 12)[0]
    count = (len(record) - header) // 8
    front = [o for o, _ in (struct.unpack_from('<II', record, header + 8 * i) for i in range(count)) if o < 0x1000]
    need(len(front) == 1, 'the record has %d entries in the front page, not 1' % len(front))

    rows, func = [], '?'
    for line in run('sh-elf-objdump', '-d', aux).splitlines():
        m = re.match(r'^([0-9a-f]{8}) <(\w+)>:', line)
        if m:
            func = m.group(2)
            continue
        m = re.match(r'^([0-9a-f]{8}):\t[0-9a-f ]+\t([^!]*)(?:!\s*(.*))?$', line)
        if m:
            rows.append((int(m.group(1), 16), func, m.group(2).strip(), (m.group(3) or '').strip()))

    calls, table = [], []
    for i, (addr, func, ins, note) in enumerate(rows):
        m = re.match(r'mov\.l\t[0-9a-f]{8} <[^>]*>,(r\d+)$', ins)
        if m and note.endswith('<%s>' % ROUTINE):
            if any(rows[j][2] == 'jsr\t@%s' % m.group(1) for j in range(i + 1, min(len(rows), i + 3))):
                calls.append(func.lstrip('_'))
            continue
        m = re.match(r'mov\.l\t@\((20|24),(r\d+)\),(r\d+)$', ins)
        if not m:
            continue
        member, src, dst = m.groups()
        before = any(re.match(r'mov\.l\t@\(56,r\d+\),%s$' % src, rows[j][2]) for j in range(max(0, i - 3), i))
        after = any(rows[j][2] == 'jsr\t@%s' % dst for j in range(i + 1, min(len(rows), i + 3)))
        if before and after:
            table.append(('hook' if member == '20' else 'unhook', func.lstrip('_')))
    need(sorted(calls) == ['toy_ahead_pump', 'toy_cdda_fill'],
         'the routine is called from %s, not once each from toy_cdda_fill and toy_ahead_pump' % calls)
    hooks = sorted(f for kind, f in table if kind == 'hook')
    need(hooks == ['toy_ahead_pump', 'toy_cdda_fill'],
         'the table\'s hook is called under a running stream from %s' % hooks)
    need(sum(kind == 'unhook' for kind, _ in table) == 1, 'the table\'s unhook is called %d times' %
         sum(kind == 'unhook' for kind, _ in table))

    body = [ins for addr, func, ins, _ in rows if func == ROUTINE]
    need(body and not any(ins.startswith('ldc') for ins in body), 'the routine holds an ldc')
    vbr = sum(ins.startswith('stc\tvbr,') for ins in body)
    need(vbr == 1, 'the routine holds %d stc vbr' % vbr)

    image = len(open(build + '/native-ra-aux.bin', 'rb').read())
    need(image == image_bytes, 'the image is %d bytes, not %d' % (image, image_bytes))
    need(len(record) <= record_most, 'the record is %d bytes, over %d' % (len(record), record_most))
    end = symbol(build + '/stage.elf', '__retail_stage_bss_end')[0]
    need(end == stage_end, 'the stage ends at %08X, not %08X' % (end, stage_end))

    if failures:
        raise SystemExit('FAIL the serial route re-bind, linked:\n  ' + '\n  '.join(failures))
    print('PASS the serial route re-bind, linked: the routine at %08x, 0x%x bytes, in the front page with %d record '
          'entry there; called from toy_cdda_fill and toy_ahead_pump; the table\'s hook still under a running stream in '
          'both and unhook once; no ldc, one stc vbr; image %d bytes, record %d bytes, stage ends at %08X'
          % (at, size, len(front), image, len(record), end))


if __name__ == '__main__':
    main()
