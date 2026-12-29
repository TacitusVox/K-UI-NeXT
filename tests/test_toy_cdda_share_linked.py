#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Room round 2 (SHARE) in the linked worker: who uses the shared block.

usage: test_toy_cdda_share_linked.py WORKER_ELF [--self-test]

With TOY_CDDA_SHARE the worker's Maple chain copy (`captured`) and arm's list
of protected ranges (`protected_ranges`) are members of the report's 4 KiB
workspace (`issued_chain_storage`). Their lives never overlap only while the
block's users and their callers are the ones docs/cdda-room-round-2-spec.md
reads in the source. This check reads them in the linked worker
(sh-elf-nm, sh-elf-readelf and sh-elf-objdump of WORKER_ELF):

- There is no `_captured` and no `_protected_ranges` symbol.
  `_issued_chain_storage` is 4,096 bytes at a 32-byte boundary.
- A function uses the block when a literal word it loads lies inside the
  block, at any offset and through any alias (objdump names only the words
  at the block's start). The users are exactly chain,
  kui_vmu_native_passive_arm, protect_range, report, toy_report_format,
  toy_report_pause and kui_vmu_native_persistent_sd_transaction (a
  `.constprop`, `.isra` or `.part` suffix aside). toy_report_pause is the
  report's wait for Start; it uses the controller's buffers at +2,048, which
  the spec gives to the report. No word outside the code (the exports,
  read-only data, data) lies inside the block.
- Calls (a literal word or a branch that names a function's start):
  chain only from kui_vmu_native_passive_submit,
  kui_vmu_native_passive_complete and controller_suspended; protect_range
  only from arm; arm from no function, only from a table (the exports);
  report only from fail and kui_vmu_native_passive_report; that one only
  from the terminal stub (kui_vmu_native_passive_terminal); toy_report_format,
  toy_report_pause and the card write only from report. None of these but
  arm and the card write has its address in a table.
- The submit, completion, release and restart hook entries and the terminal
  stub each set the interrupt mask to 15 (`or #0xf0,r0`, then `ldc r0,sr`)
  before their first call or jump.

--self-test: the same check refuses doctored readings (another user of the
block, chain called from arm, a hook entry without its mask, and others) and
passes the real one. No module byte is read for that but the reading itself.
"""
import argparse
import copy
import re
import struct
import subprocess
import sys

BLOCK = '_issued_chain_storage'
BLOCK_BYTES = 4096
GONE = ('_captured', '_protected_ranges')
USERS = {'chain', 'kui_vmu_native_passive_arm', 'protect_range', 'report', 'toy_report_format',
         'toy_report_pause', 'kui_vmu_native_persistent_sd_transaction'}
CALLERS = {
    'chain': {'kui_vmu_native_passive_submit', 'kui_vmu_native_passive_complete', 'controller_suspended'},
    'protect_range': {'kui_vmu_native_passive_arm'},
    'kui_vmu_native_passive_arm': set(),
    'report': {'fail', 'kui_vmu_native_passive_report'},
    'kui_vmu_native_passive_report': {'kui_vmu_native_passive_terminal'},
    'toy_report_format': {'report'},
    'toy_report_pause': {'report'},
    'kui_vmu_native_persistent_sd_transaction': {'report'},
}
# Callers must be exactly these, except chain's, which must be among them.
SUBSET_ONLY = {'chain'}
IN_TABLE = {'kui_vmu_native_passive_arm': True, 'kui_vmu_native_persistent_sd_transaction': None}
ENTRIES = ('kui_vmu_native_passive_submit_hook', 'kui_vmu_native_passive_complete_hook',
           'kui_vmu_native_readonly_release_hook', 'kui_native_heap_restart_entry',
           'kui_vmu_native_passive_terminal')
CALLS = {'jsr', 'bsr', 'bsrf', 'jmp', 'braf'}
BRANCHES = {'bsr', 'bra', 'bt', 'bf', 'bt.s', 'bf.s'}
INSN = re.compile(r'^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$')


def run(*cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def physical(value):
    return value & 0x1FFFFFFF


def base(name):
    """A linked C function's name without its leading underscore and GCC's suffixes."""
    return name[1:].split('.')[0] if name.startswith('_') else name.split('.')[0]


def reading(elf):
    """What the check needs from the linked worker, as plain data."""
    data = open(elf, 'rb').read()
    sections = []
    for line in run('sh-elf-readelf', '-W', '-S', elf).splitlines():
        if not line.strip().startswith('[') or 'Nr' in line:
            continue
        p = line.split(']', 1)[1].split()
        name, kind, addr, off, size, flags = p[0], p[1], int(p[2], 16), int(p[3], 16), int(p[4], 16), p[6]
        if kind == 'PROGBITS' and 'A' in flags and addr:
            sections.append((name, addr, off, size))

    def word(address):
        for name, addr, off, size in sections:
            at = physical(address) - physical(addr)
            if 0 <= at <= size - 4:
                return struct.unpack_from('<I', data, off + at)[0]
        return None

    symbols, text = {}, []
    for line in run('sh-elf-nm', '-S', '-n', elf).splitlines():
        p = line.split()
        if len(p) == 4:
            addr, size, kind, name = int(p[0], 16), int(p[1], 16), p[2], p[3]
        elif len(p) == 3:
            addr, size, kind, name = int(p[0], 16), 0, p[1], p[2]
        else:
            continue
        symbols.setdefault(name, (addr, size, kind))
        if kind in 'tT':
            text.append((addr, size, name))
    # A code label without a size (an assembly entry) runs to the next one.
    text.sort()
    functions = {}
    for i, (addr, size, name) in enumerate(text):
        if not size:
            later = [a for a, s, n in text[i + 1:] if a > addr]
            size = later[0] - addr if later else 0
        if size and name not in functions:
            functions[name] = (addr, size)
    starts = {}
    for name, (addr, size) in functions.items():
        starts.setdefault(physical(addr), set()).add(name)

    block = symbols.get(BLOCK)
    literals, branches, code = {}, {}, {}
    # A word with an address relocation is a literal, never code: objdump
    # shows 0xAC10D5DC as a load through D5DC.
    data_words = set()
    for line in run('sh-elf-readelf', '-W', '-r', elf).splitlines():
        p = line.split()
        if len(p) > 3 and p[2] == 'R_SH_DIR32':
            data_words.update((int(p[0], 16), int(p[0], 16) + 2))
    current = None
    for line in run('sh-elf-objdump', '-d', '--no-show-raw-insn', elf).splitlines():
        m = re.match(r'^([0-9a-f]{8}) <([^>]+)>:$', line)
        if m:
            current = m.group(2) if m.group(2) in functions else None
            continue
        m = INSN.match(line)
        if not m or current is None or int(m.group(1), 16) in data_words:
            continue
        address, op, args = int(m.group(1), 16), m.group(2), m.group(3)
        code.setdefault(current, []).append((address, op, args.split('!')[0].strip()))
        target = re.match(r'^([0-9a-f]{8})\b', args)
        if not target:
            continue
        target = int(target.group(1), 16)
        if op == 'mov.l':
            value = word(target)
            if value is not None:
                literals.setdefault(current, set()).add(value)
        elif op in BRANCHES:
            branches.setdefault(current, set()).add(target)

    def named(value):
        return starts.get(physical(value), set())

    users = {}
    if block:
        b, n = physical(block[0]), block[1]
        for fn, values in literals.items():
            offsets = sorted({physical(v) - b for v in values if b <= physical(v) < b + n})
            if offsets:
                users[fn] = offsets
    callers = {}
    for fn in functions:
        for v in literals.get(fn, set()) | branches.get(fn, set()):
            for g in named(v):
                if g != fn:
                    callers.setdefault(g, set()).add(fn)
    tables, table_block = set(), []
    for name, addr, off, size in sections:
        if name == '.text':
            continue
        for i in range(0, size - 3, 4):
            v = struct.unpack_from('<I', data, off + i)[0]
            tables |= named(v)
            if block and physical(block[0]) <= physical(v) < physical(block[0]) + block[1]:
                table_block.append((name, addr + i, physical(v) - physical(block[0])))
    entries = {}
    for name in ENTRIES:
        entries[name] = [(op, args) for address, op, args in code.get('_' + name, [])]
    return {'symbols': sorted(symbols), 'block': block, 'users': users, 'callers': callers,
            'tables': tables, 'table_block': table_block, 'entries': entries}


def mask_first(insns):
    """True when `or #0xf0,r0` then `ldc r0,sr` come before the first call or jump."""
    for i, (op, args) in enumerate(insns):
        if op in CALLS:
            return False
        if (op == 'or' and args.replace(' ', '') in ('#240,r0', '#0xf0,r0', '#-16,r0') and i + 1 < len(insns)
                and insns[i + 1][0] == 'ldc' and insns[i + 1][1].replace(' ', '') == 'r0,sr'):
            return True
    return False


def verify(r):
    """Every rule; raises AssertionError naming the first one broken. Returns the summary."""
    gone = [s for s in r['symbols'] if any(s == g or s.startswith(g + '.') for g in GONE)]
    assert not gone, 'symbols that SHARE removes are linked: %s' % gone
    block = r['block']
    assert block, 'no %s in the linked worker' % BLOCK
    assert block[1] == BLOCK_BYTES, '%s is %d bytes, not %d' % (BLOCK, block[1], BLOCK_BYTES)
    assert block[0] % 32 == 0, '%s at %08x, not at a 32-byte boundary' % (BLOCK, block[0])
    users = {}
    for fn, offsets in r['users'].items():
        users.setdefault(base(fn), set()).update(offsets)
    assert set(users) == USERS, 'the block is used by %s; expected exactly %s (more: %s; missing: %s)' % (
        sorted(users), sorted(USERS), sorted(set(users) - USERS), sorted(USERS - set(users)))
    assert not r['table_block'], 'a word outside the code lies inside the block: %s' % r['table_block']
    callers = {}
    for g, fs in r['callers'].items():
        callers.setdefault(base(g), set()).update(base(f) for f in fs)
    for fn, allowed in CALLERS.items():
        got = callers.get(fn, set())
        if fn in SUBSET_ONLY:
            assert got and got <= allowed, '%s is called from %s; allowed only %s' % (fn, sorted(got), sorted(allowed))
        else:
            assert got == allowed, '%s is called from %s, not exactly %s' % (fn, sorted(got), sorted(allowed))
    tabled = {base(t) for t in r['tables']}
    for fn in CALLERS:
        want = IN_TABLE.get(fn, False)
        if want is True:
            assert fn in tabled, '%s is in no table (the exports name it)' % fn
        elif want is False:
            assert fn not in tabled, '%s has its address in a table' % fn
    for name in ENTRIES:
        assert r['entries'].get(name), 'the entry %s is not in the linked worker' % name
        assert mask_first(r['entries'][name]), '%s does not set the mask to 15 before its first call' % name
    return users


def self_test(r):
    cases = []

    def case(name, change):
        altered = copy.deepcopy(r)
        change(altered)
        try:
            verify(altered)
        except AssertionError as e:
            cases.append((name, 'refused', str(e).splitlines()[0][:100]))
            return
        cases.append((name, 'ACCEPTED', ''))

    def add_caller(callee, caller):
        def change(a):
            key = next((g for g in a['callers'] if base(g) == callee), '_' + callee)
            a['callers'].setdefault(key, set()).add('_' + caller)
        return change

    def entry_change(name, edit):
        def change(a):
            a['entries'][name] = edit(list(a['entries'][name]))
        return change

    case('the chain copy still linked', lambda a: a['symbols'].append('_captured'))
    case('the ranges still linked', lambda a: a['symbols'].append('_protected_ranges.lto_priv.0'))
    case('a smaller block', lambda a: a.__setitem__('block', (a['block'][0], 4092, a['block'][2])))
    case('a block off its boundary', lambda a: a.__setitem__('block', (a['block'][0] + 4, *a['block'][1:])))
    case('one more user of the block', lambda a: a['users'].__setitem__('_kui_toy_cdda_output_heartbeat', [0x800]))
    case('one more user, by an offset only', lambda a: a['users'].__setitem__('_driver_restart', [0xffc]))
    case('a user fewer', lambda a: a['users'].pop(next(f for f in a['users'] if base(f) == 'protect_range')))
    case('a table word inside the block', lambda a: a['table_block'].append(('.rodata', 0x8c10c000, 0x10)))
    case('chain called from arm', add_caller('chain', 'kui_vmu_native_passive_arm'))
    case('chain called from the release check', add_caller('chain', 'kui_vmu_native_readonly_release_check'))
    case('chain in a table', lambda a: a['tables'].add('_chain'))
    case('protect_range called from the submit', add_caller('protect_range', 'kui_vmu_native_passive_submit'))
    case('arm called from a function', add_caller('kui_vmu_native_passive_arm', 'kui_vmu_native_passive_submit'))
    case('arm in no table', lambda a: a.__setitem__('tables', {t for t in a['tables'] if base(t) != 'kui_vmu_native_passive_arm'}))
    case('report called from chain', add_caller('report', 'chain'))
    case('the report entry called from arm', add_caller('kui_vmu_native_passive_report', 'kui_vmu_native_passive_arm'))
    case('the report entry in a table', lambda a: a['tables'].add('_kui_vmu_native_passive_report'))
    case('the report\'s wait called from the completion', add_caller('toy_report_pause', 'kui_vmu_native_passive_complete'))
    case('the report\'s text called from the submit', add_caller('toy_report_format', 'kui_vmu_native_passive_submit'))
    case('the card write called from the completion', add_caller('kui_vmu_native_persistent_sd_transaction',
                                                                'kui_vmu_native_passive_complete'))
    case('a completion entry without its mask', entry_change(
        'kui_vmu_native_passive_complete_hook', lambda e: [x for x in e if x[0] != 'or']))
    case('a call before the terminal stub\'s mask', entry_change(
        'kui_vmu_native_passive_terminal', lambda e: [('jsr', '@r0')] + e))
    case('a restart entry that sets the mask but not SR', entry_change(
        'kui_native_heap_restart_entry', lambda e: [x for x in e if x[0] != 'ldc']))
    case('a release entry missing', lambda a: a['entries'].__setitem__('kui_vmu_native_readonly_release_hook', []))
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('worker_elf')
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    r = reading(args.worker_elf)
    try:
        users = verify(r)
    except AssertionError as e:
        print('FAIL room round 2 (SHARE), linked: %s' % e)
        return 1
    if args.self_test:
        cases = self_test(r)
        for name, verdict, why in cases:
            print('  %-8s %s%s' % (verdict, name, (': ' + why) if why else ''))
        accepted = [c for c in cases if c[1] != 'refused']
        if accepted:
            print('FAIL room round 2 (SHARE) linked, self-test: %d altered readings accepted' % len(accepted))
            return 1
        print('PASS room round 2 (SHARE) linked, self-test: all %d altered readings refused' % len(cases))
        return 0
    block = r['block']
    print('PASS room round 2 (SHARE) linked: %s is %d bytes at %08x; no _captured or _protected_ranges; '
          'its users are exactly %s; no table word inside it; chain called from %s only; report from %s; '
          'arm only from the exports; the %d entries set the mask to 15 before their first call' % (
              BLOCK, block[1], block[0],
              ', '.join('%s (+%s)' % (u, ',+'.join('%#x' % o for o in sorted(users[u]))) for u in sorted(users)),
              ', '.join(sorted({base(f) for g, fs in r['callers'].items() if base(g) == 'chain' for f in fs})),
              ', '.join(sorted({base(f) for g, fs in r['callers'].items() if base(g) == 'report' for f in fs})),
              len(ENTRIES)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
