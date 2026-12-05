#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 104: the delivered build beside Test 103's, at one label.

usage: compare_whose.py T103_DIR PAD_DIR DELIVERED_DIR --tools DIR

T103_DIR       the delivered source built with TOY_WIRE_WHOSE off: Test 103's
               file byte for byte at its own label.
PAD_DIR        the same, with seven unused words added at the end of the
               report's struct and nothing else: the control that shows which
               differences come from the kept block's fields moving by 28
               bytes and from nothing else.
DELIVERED_DIR  the delivered build (TOY_WIRE_WHOSE on).

It reads built files only, runs Test 103's compare_linked.py for the
function-by-function part, and exits 1 if anything is not of the expected
form. Nothing here ran on a console.
"""
import argparse
import hashlib
import re
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
LINKED = HERE.parent / 'cdda-background-test-103' / 'compare_linked.py'
FRONT, HEADER, CODE = 0x8C420000, 0x8C421000, 0x8C422000
FAILED = []

# What the spec expects to differ in the auxiliary, and why.
RULE = {
    '_kui_wire_start': "the timer's choice left it for the front page",
    '_kui_wire_stop': 'gives the timer back by the rule',
    '_kui_wire_service': "a wait's arming and end go through the look",
    '_kui_wire_overdue': 'the clock behind an armed wait',
    '_kui_wire_timer': 'the callback calls the look',
    '_wire_fault': "a fault's end of a wait goes through the look",
}
# The stream's users: they hand the session's memory to the start, and the
# reset keeps it.
USERS = {
    '_toy_ahead_pump': 'toy_wire_take_over is inlined here: one more argument to the start',
    '_toy_cdda_fill': 'toy_cdda_take_over is inlined here: one more argument to the start',
    '_kui_native_readahead_aux_dispatch': 'toy_wire_reset is inlined here: it keeps the session memory',
}
NEW = {'_timer_look', '_timer_choose', '_timer_take', '_wire_resume'}
GONE = {'_timer_release'}
# Functions that only read or write kept fields behind the report.
SHIFT = {
    '_kui_native_readahead_aux_dispatch', '_kui_native_readahead_aux_init', '_kui_toy_movie_ahead_update',
    '_toy_ahead_pump', '_toy_ahead_write', '_toy_cdda_fill', '_toy_cdda_halt', '_toy_cdda_seen',
    '_toy_movie_ahead', '_toy_wire_foreground_due', '_toy_wire_halt', '_toy_wire_rewind', '_toy_wire_stand',
}


def fail(text):
    FAILED.append(text)
    print('  FAIL ' + text)


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def linked(tools, a, b):
    text = run(sys.executable, str(LINKED), str(a), str(b), '--tools', tools)
    differs = set(re.findall(r'^DIFFERS: (\S+),', text, re.M))
    first = set(re.findall(r'^only in the first:\s+(\S+)', text, re.M))
    second = set(re.findall(r'^only in the second:\s+(\S+)', text, re.M))
    equal = re.search(r'^equal functions: (\d+)', text, re.M)
    return dict(text=text, differs=differs, first=first, second=second, equal=int(equal.group(1)))


def symbols(tools, elf):
    """Functions as (address, size, name), by address."""
    out = []
    for line in run(tools + '/sh-elf-nm', '-n', '-S', str(elf)).splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[2] in 'tT':
            out.append((int(parts[0], 16), int(parts[1], 16), parts[3]))
    return out


def owner(funcs, address):
    for at, size, name in funcs:
        if at <= address < at + size:
            return name
    return None


def page(address):
    return 'front page' if address < HEADER else 'main code'


def reloc(data):
    if data[:8] != b'KUIVRL01':
        raise SystemExit('not a fix-up table')
    _version, header, binary, span, base, count, _total, _zero = struct.unpack_from('<8I', data, 8)
    return dict(binary=binary, span=span, base=base, digest=data[40:72],
                records=[struct.unpack_from('<2I', data, header + 8 * i) for i in range(count)])


def main():
    p = argparse.ArgumentParser()
    p.add_argument('t103'), p.add_argument('pad'), p.add_argument('delivered'), p.add_argument('--tools', required=True)
    a = p.parse_args()
    t103, pad, new = Path(a.t103), Path(a.pad), Path(a.delivered)

    print('Parts, Test 103 / the padded control / the delivered build')
    for name, same in (('resident-sci.bin', True), ('resident-legacy.bin', True), ('vmu-sd-profile.bin', True),
                       ('worker.bin', True), ('native-ra-aux.bin', False), ('native-ra-aux.reloc', False),
                       ('native-worker.bin', False), ('native-worker.reloc', False), ('stage.bin', False)):
        x, y, z = ((d / name).read_bytes() for d in (t103, pad, new))
        print('  %-22s %7d %7d %7d  %s' % (name, len(x), len(y), len(z),
              'equal in every byte in all three' if x == y == z else
              'differs' if x != z else 'EQUAL'))
        if same != (x == y == z) or (not same and x == z):
            fail(name + (' differs' if same else ' does not differ'))

    funcs = symbols(a.tools, new / 'native-ra-aux.elf')
    where = {name: at for at, _size, name in funcs}
    sizes = {name: size for _at, size, name in funcs}
    old = {name: size for _at, size, name in symbols(a.tools, t103 / 'native-ra-aux.elf')}

    print('\nAuxiliary, the padded control beside the delivered build (what the rule changes)')
    c = linked(a.tools, pad / 'native-ra-aux.elf', new / 'native-ra-aux.elf')
    for name in sorted(c['second']):
        print('  new   %-38s %5d bytes, %s at 0x%08x' % (name, sizes[name], page(where[name]), where[name]))
    for name in sorted(c['first']):
        print('  gone  %-38s %5d bytes' % (name, old[name]))
    for name in sorted(c['differs']):
        why = RULE.get(name) or USERS.get(name) or 'NOT EXPECTED'
        print('  differs %-36s %5d -> %5d bytes, %s: %s' % (name, old[name], sizes[name], page(where[name]), why))
    print('  equal: %d functions' % c['equal'])
    if c['second'] != NEW or c['first'] != GONE:
        fail('the functions added or gone are not the expected ones')
    if c['differs'] != set(RULE) | set(USERS):
        fail('the control and the delivered build differ in other functions: %s' %
             sorted(c['differs'] ^ (set(RULE) | set(USERS))))
    front = {name for at, _size, name in funcs if at < HEADER}
    if front != {'_kui_toy_cdda_page_probe', '_timer_look', '_timer_choose', '_timer_take'}:
        fail('the front page holds %s' % sorted(front))
    if where.get('_kui_toy_cdda_page_probe') != FRONT:
        fail('the probe is not at the front page\'s first address')
    used = max(at + size for at, size, name in funcs if at < HEADER) - FRONT
    print('  front page: the probe at 0x%08x, then %s; %d bytes used, %d free' % (
        where['_kui_toy_cdda_page_probe'], ', '.join('%s %d' % (n[1:], sizes[n]) for n in ('_timer_look', '_timer_choose', '_timer_take')),
        used, 0x1000 - used))

    print('\nAuxiliary, Test 103 beside the padded control (the kept block\'s fields 28 bytes further on, nothing else)')
    s = linked(a.tools, t103 / 'native-ra-aux.elf', pad / 'native-ra-aux.elf')
    print('  differ: %s' % ', '.join(sorted(n[1:] for n in s['differs'])))
    print('  added or gone: %s; equal: %d functions' % (sorted(s['first'] | s['second']) or 'none', s['equal']))
    if s['differs'] != SHIFT or s['first'] or s['second']:
        fail('the control differs from Test 103 in other functions than the kept block\'s users')

    print('\nAuxiliary, Test 103 beside the delivered build')
    d = linked(a.tools, t103 / 'native-ra-aux.elf', new / 'native-ra-aux.elf')
    print('  %d functions differ, %d equal; added %s; gone %s' % (
        len(d['differs']), d['equal'], sorted(n[1:] for n in d['second']), sorted(n[1:] for n in d['first'])))
    if d['differs'] != set(RULE) | SHIFT or d['second'] != NEW or d['first'] != GONE:
        fail('Test 103 and the delivered build differ in other functions than the rule\'s and the kept block\'s users')
    else:
        print('  the %d are the rule\'s %d and the kept block\'s %d users; every other function is equal' % (
            len(d['differs']), len(RULE), len(SHIFT)))
    shift_only = SHIFT - set(USERS)
    if shift_only & c['differs']:
        fail('a function that only moves with the kept block differs from the control too')
    else:
        print('  %d of the kept block\'s users are equal to the control in every instruction: %s' % (
            len(shift_only), ', '.join(sorted(n[1:] for n in shift_only))))
    hot = ['_kui_wire_next', '_wire_arm', '_wire_tables', '_wire_capture', '_wire_handoff', '_wire_hole']
    present = [n for n in hot if n in sizes]
    if any(n in d['differs'] for n in present) or not present:
        fail('a function of the reception path differs from Test 103')
    else:
        print('  the reception path is Test 103\'s: %s' % ', '.join(n[1:] for n in present))

    print('\nFix-up table of the delivered auxiliary')
    image = (new / 'native-ra-aux.bin').read_bytes()
    table, before = reloc((new / 'native-ra-aux.reloc').read_bytes()), reloc((t103 / 'native-ra-aux.reloc').read_bytes())
    if table['digest'] != hashlib.sha256(image).digest() or table['binary'] != len(image):
        fail('the fix-up table is not of this image')
    print('  base 0x%08x span 0x%x, %d places (Test 103: %d)' % (
        table['base'], table['span'], len(table['records']), len(before['records'])))
    if (table['base'], table['span']) != (FRONT, 0x8000):
        fail('the table\'s base or span')
    in_front = [(at, value) for at, value in table['records'] if at < 0x1000]
    print('  places inside the front page: %s' % ', '.join('offset 0x%x' % at for at, _ in in_front))
    if [at for at, _ in in_front] != [8]:
        fail('a fixed-up word inside the front page other than the probe\'s')
    naming = [(at, value) for at, value in table['records'] if FRONT <= value < HEADER]
    for at, value in naming:
        place, target = owner(funcs, FRONT + at), owner(funcs, value)
        print('  0x%08x in %s names %s (0x%08x)' % (FRONT + at, (place or '?')[1:], (target or '?')[1:], value))
        if place not in RULE or target not in NEW or value != where[target]:
            fail('a word that names the front page is not a call of the rule\'s from a function of the rule\'s')
    if not naming:
        fail('no main-code word names the front page\'s code')
    # Every other place: the same count in every function that is equal to
    # Test 103's, so the places added are in the changed functions only.
    old_funcs = symbols(a.tools, t103 / 'native-ra-aux.elf')

    def per(records, fs):
        out = {}
        for at, _value in records:
            name = owner(fs, FRONT + at)
            out[name] = out.get(name, 0) + 1
        return out

    now, was = per(table['records'], funcs), per(before['records'], old_funcs)
    changed = sorted(n for n in set(now) | set(was) if now.get(n, 0) != was.get(n, 0))
    for name in changed:
        print('  places in %-36s %d -> %d' % ((name or 'outside a function')[1:] if name else 'outside a function',
                                             was.get(name, 0), now.get(name, 0)))
    bad = [n for n in changed if n not in d['differs'] and n not in NEW and n not in GONE]
    if bad:
        fail('the number of fixed-up places changed in an unchanged function: %s' % bad)
    else:
        print('  every function equal to Test 103\'s keeps its number of places')

    print('\nWorker, Test 103 beside the delivered build')
    w = linked(a.tools, t103 / 'native-worker.elf', new / 'native-worker.elf')
    print('  differ: %s; added or gone: %s; equal: %d functions' % (
        ', '.join(sorted(n[1:] for n in w['differs'])), sorted(w['first'] | w['second']) or 'none', w['equal']))
    if w['differs'] != {'_toy_report_format.constprop.0.isra.0', '_toy_report_wire.isra.0'} or w['first'] or w['second']:
        fail('the worker differs in other functions than the report\'s two')

    if FAILED:
        print('\nFAIL: %d' % len(FAILED))
        return 1
    print('\nPASS Test 104 beside Test 103: the low readers, the VMU profile and the worker\'s resident copy are equal in '
          'every byte; in the auxiliary the rule\'s functions and the stream\'s users differ, the kept block\'s other users '
          'differ only as the padded control does, and every other function is equal; the worker differs in the report\'s '
          'two functions')
    return 0


if __name__ == '__main__':
    sys.exit(main())
