#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TMU2's reload and count set back before bootstrap 2: the linked stage.

docs/cdda-tmu2-reset-spec.md, sections 2 and 4.2. NEW is a TOY_TMU2_RESET=1
build and OFF the same recipe without the switch. These are linked checks
on the built stages, not console runs.

- The order. Each call to _kui_retail_bootstrap_enter is preceded, in the
  same function, by two 32-bit stores of FFFFFFFF: first to TCOR2
  (FFD80020), then to TCNT2 (FFD80024). No call lies between the first
  store and the bootstrap call, apart from the low check's snapshot.
- The new literals. FFD80020 and FFD80024 appear in NEW's stage only in the
  literal words those stores load, and not in OFF's stage at all.
- The other timer literals (FFD80000 to FFD8002C) are the same set in NEW
  and OFF.
- TCR2. Nothing stores to FFD80028 in either build.

"The stage" here is stage.bin without the module images it carries (the
SD profile, the worker, the auxiliary and the low readers, each with its
relocations): those are other parts, compared byte for byte elsewhere. Their
timer words are only required to be the same in NEW and OFF. The store
checks read the stage's own code (.entry, .text, .trampoline).

usage: test_stage_tmu2_reset.py --build NEW --off OFF [--tools sh-elf-]"""
import argparse
import re
import struct
import subprocess
from pathlib import Path

TCOR2, TCNT2, TCR2 = 0xffd80020, 0xffd80024, 0xffd80028
TIMER_LOW, TIMER_HIGH = 0xffd80000, 0xffd8002c
ONES = 0xffffffff
BOOT = '_kui_retail_bootstrap_enter'
ALLOWED_CALLS = {'_low_check_snapshot'}
CODE_SECTIONS = ('.entry', '.text', '.trampoline')
# The module images stage.bin carries: [begin, end) symbol pairs.
EMBEDDED = (
    ('__vmu_sd_profile_blob_start', '__vmu_sd_profile_blob_end'),
    ('__native_worker_blob_begin', '__native_worker_blob_end'),
    ('__native_worker_reloc_begin', '__native_worker_reloc_end'),
    ('_native_ra_aux_blob_start', '_native_ra_aux_blob_end'),
    ('_native_ra_aux_reloc_start', '_native_ra_aux_reloc_end'),
    ('__retail_resident_scif_blob_start', '__retail_resident_legacy_blob_end'),
)

INSN = re.compile(r'^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*(\S+)\s*([^!]*?)\s*(?:!\s*(.*))?$')
LABEL = re.compile(r'^([0-9a-f]+) <(.+)>:$')
REG = r'(r\d+)'


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def symbols(nm, elf):
    out = subprocess.run([nm, str(elf)], check=True, capture_output=True, text=True).stdout
    table = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            table[parts[2]] = int(parts[0], 16)
    return table


def disassemble(objdump, elf):
    """Each function of the stage's own code: name -> [(address, op, args, note)]."""
    cmd = [objdump, '-d']
    for name in CODE_SECTIONS:
        cmd += ['-j', name]
    out = subprocess.run(cmd + [str(elf)], check=True, capture_output=True, text=True).stdout
    funcs, current = {}, None
    for line in out.splitlines():
        m = LABEL.match(line)
        if m:
            current = funcs.setdefault(m.group(2), [])
            continue
        m = INSN.match(line)
        if m and current is not None:
            current.append((int(m.group(1), 16), m.group(2), m.group(3).replace(' ', ''),
                            m.group(4) or ''))
    require(funcs, f'{elf}: no code disassembled')
    return funcs


def literal(args, note):
    """A PC-relative mov.l: (pool address, value, destination) or None."""
    m = re.fullmatch(r'([0-9a-f]+)<[^>]*>,' + REG, args)
    n = re.match(r'([0-9a-f]+)', note)
    if not m or not n:
        return None
    return int(m.group(1), 16), int(n.group(1), 16), m.group(2)


def destination(op, args):
    """The register an instruction writes, as far as these checks need it."""
    if op.startswith('mov') and not re.search(r',@', args):
        m = re.search(r',' + REG + r'$', args)
        return m.group(1) if m else None
    m = re.search(r'@' + REG + r'\+', args) or re.search(r'@-' + REG, args)
    if m:
        return m.group(1)
    m = re.search(r',' + REG + r'$', args)
    return m.group(1) if m else None


def stores(lines):
    """Every store through a register with a known value.

    Yields (index, address, width, value or None, pools): the store's
    effective address, its width in bytes, the stored value where it is
    known, and the literal words its address came from. Values are tracked
    from PC-relative loads, mov #imm and register copies. A register's value
    is dropped when an instruction writes it; all are dropped after a call's
    delay slot and at each branch target (any address another instruction
    branches to)."""
    targets = set()
    for _, op, args, _ in lines:
        if op in ('bra', 'bt', 'bf', 'bt.s', 'bf.s', 'bsr'):
            m = re.match(r'([0-9a-f]+)', args)
            if m:
                targets.add(int(m.group(1), 16))
    known, out, clear = {}, [], False
    for i, (addr, op, args, note) in enumerate(lines):
        if addr in targets or clear:
            known = {}
        clear = op in ('jsr', 'bsr', 'bsrf')
        lit = literal(args, note) if op == 'mov.l' else None
        if lit:
            known[lit[2]] = (lit[1], {lit[0]})
            continue
        m = re.fullmatch(r'#(-?\d+),' + REG, args)
        if op == 'mov' and m:
            known[m.group(2)] = (int(m.group(1)) & ONES, set())
            continue
        m = re.fullmatch(REG + ',' + REG, args)
        if op == 'mov' and m:
            if m.group(1) in known:
                known[m.group(2)] = known[m.group(1)]
            else:
                known.pop(m.group(2), None)
            continue
        m = re.fullmatch(r'mov\.([bwl])', op)
        s = re.fullmatch(REG + r',@(?:\((\d+|r0),' + REG + r'\)|' + REG + r')', args) if m else None
        if s:
            base, disp = s.group(3) or s.group(4), s.group(2) or '0'
            offset = known.get('r0') if disp == 'r0' else (int(disp), set())
            if base in known and offset is not None:
                width = {'b': 1, 'w': 2, 'l': 4}[m.group(1)]
                value = known.get(s.group(1))
                out.append((i, (known[base][0] + offset[0]) & ONES, width,
                            value[0] if value else None, set(known[base][1]) | offset[1]))
            continue
        dest = destination(op, args)
        if dest:
            known.pop(dest, None)
    return out


def call_targets(lines):
    """Each jsr with the symbol its register was last loaded with."""
    loaded, out = {}, []
    for i, (_, op, args, note) in enumerate(lines):
        lit = literal(args, note) if op == 'mov.l' else None
        if lit:
            m = re.search(r'<([^>+]+)>', note)
            loaded[lit[2]] = m.group(1) if m else '?'
        m = re.fullmatch(r'@' + REG, args)
        if op == 'jsr' and m:
            out.append((i, loaded.get(m.group(1), '?')))
        elif op in ('bsr', 'bsrf'):
            m = re.search(r'<([^>+]+)>', args + note)
            out.append((i, m.group(1) if m else '?'))
    return out


def own_words(build, table):
    """Timer-range words of stage.bin, split into the stage's own and the
    module images': ({value: [address]}, {value: [offset in its image]})."""
    data = (build / 'stage.bin').read_bytes()
    base = table['_start']
    ranges = [(table[a], table[b]) for a, b in EMBEDDED]
    for begin, end in ranges:
        require(base <= begin <= end <= base + len(data), f'image {begin:08x}-{end:08x}')
    own, images = {}, {}
    for off in range(0, len(data) - 3, 2):
        value = struct.unpack_from('<I', data, off)[0]
        if not TIMER_LOW <= value <= TIMER_HIGH:
            continue
        addr = base + off
        inside = [(k, b) for k, (b, e) in enumerate(ranges) if b <= addr < e]
        if inside:
            k, b = inside[0]
            images.setdefault(value, []).append((k, addr - b))
        else:
            own.setdefault(value, []).append(addr)
    return own, images


def check_build(build, tools, switch):
    nm, objdump = tools + 'nm', tools + 'objdump'
    config = (build / 'toy-suite-config').read_text().split()
    require(('TOY_TMU2_RESET=1' in config) == switch,
            f'{build}: TOY_TMU2_RESET=1 {"missing from" if switch else "in"} its configuration')
    elf = build / 'stage.elf'
    table = symbols(nm, elf)
    funcs = disassemble(objdump, elf)
    all_stores = {name: stores(lines) for name, lines in funcs.items()}
    # TCR2 is 16 bits wide: any store that overlaps FFD80028-FFD80029.
    tcr2 = [(name, f'{funcs[name][i][0]:08x}') for name, found in all_stores.items()
            for i, addr, width, _, _ in found if addr < TCR2 + 2 and TCR2 < addr + width]
    require(not tcr2, f'{build}: stores to TCR2 (FFD80028): {tcr2}')
    tmu2 = [(name, i, addr, width, value, pools) for name, found in all_stores.items()
            for i, addr, width, value, pools in found if TCOR2 <= addr < TCOR2 + 8]
    loads = sorted({(name, lit[1]) for name, lines in funcs.items() for _, op, args, note in lines
                    if op == 'mov.l' for lit in [literal(args, note)] if lit
                    and lit[1] in (TCOR2, TCNT2)})
    calls = [(name, i) for name, lines in funcs.items()
             for i, target in call_targets(lines) if target == BOOT]
    require(calls, f'{build}: no call to {BOOT}')
    own, images = own_words(build, table)
    return {'funcs': funcs, 'tmu2': tmu2, 'loads': loads, 'calls': calls, 'own': own,
            'images': images, 'end': table['__retail_stage_bss_end']}


def check_order(new):
    used = set()
    for name, call in new['calls']:
        lines = new['funcs'][name]
        before = [(i, addr, width, value, pools) for f, i, addr, width, value, pools in new['tmu2']
                  if f == name and i <= call + 1]
        require(len(before) >= 2, f'{name}: no TMU2 stores before the call at {lines[call][0]:08x}')
        last = before[-2:]
        require([(a, w, v) for _, a, w, v, _ in last] == [(TCOR2, 4, ONES), (TCNT2, 4, ONES)],
                f'{name}: the last TMU2 stores before bootstrap 2 are '
                f'{[(hex(a), w, v if v is None else hex(v)) for _, a, w, v, _ in last]}')
        between = [t for i, t in call_targets(lines) if last[0][0] < i < call]
        require(set(between) <= ALLOWED_CALLS,
                f'{name}: calls between the stores and bootstrap 2: {between}')
        for _, _, _, _, pools in last:
            used |= pools
        print(f'PASS {name}: TCOR2 at {lines[last[0][0]][0]:08x}, TCNT2 at '
              f'{lines[last[1][0]][0]:08x}, FFFFFFFF each, then bootstrap 2 at '
              f'{lines[call][0]:08x} (calls between: {between or "none"})')
    extra = [(f, hex(a)) for f, i, a, w, v, p in new['tmu2']
             if not any(f == n and i <= c + 1 for n, c in new['calls'])]
    require(not extra, f'other TMU2 stores in NEW: {extra}')
    return used


def check_literals(new, off, used):
    for value in (TCOR2, TCNT2):
        require(value not in off['own'], f'OFF stage holds {value:08X} at '
                f'{[hex(a) for a in off["own"].get(value, [])]}')
    words = sorted(a for v in (TCOR2, TCNT2) for a in new['own'].get(v, []))
    require(words == sorted(used), f'NEW stage holds TMU2 words at {[hex(a) for a in words]}; '
            f'the stores\' addresses come from {sorted(hex(a) for a in used)}')
    require(not off['loads'], f'OFF code loads a TMU2 literal: {off["loads"]}')
    require({v for _, v in new['loads']} <= {TCOR2, TCNT2} and
            len(new['loads']) == len({v for _, v in new['loads']}) and
            all(f in {n for n, _ in new['calls']} for f, _ in new['loads']),
            f'NEW code loads TMU2 literals elsewhere: {new["loads"]}')
    print('PASS new literals: ' + ', '.join(
        f'{v:08X} at {[hex(a) for a in new["own"].get(v, [])] or "none (a displacement)"}'
        for v in (TCOR2, TCNT2)) + ' in NEW, used by the stores only; none in OFF')
    others_new = {v for v in new['own'] if v not in (TCOR2, TCNT2)}
    others_off = {v for v in off['own'] if v not in (TCOR2, TCNT2)}
    require(others_new == others_off,
            f'other timer literals differ: NEW {sorted(map(hex, others_new))} '
            f'OFF {sorted(map(hex, others_off))}')
    print('PASS other timer literals, the same set in NEW and OFF: ' + ', '.join(
        f'{v:08X}x{len(new["own"][v])}/{len(off["own"][v])}' for v in sorted(others_new)))
    require(new['images'] == off['images'], 'timer words in the module images differ')
    print('PASS module images in the stage: the same timer words in NEW and OFF ('
          + ', '.join(f'{v:08X}x{len(new["images"][v])}' for v in sorted(new['images'])) + ')')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--off', type=Path, required=True)
    parser.add_argument('--tools', default='sh-elf-')
    args = parser.parse_args()
    new = check_build(args.build, args.tools, True)
    off = check_build(args.off, args.tools, False)
    print('PASS TCR2 (FFD80028): no store in NEW or OFF')
    require(not off['tmu2'], f'OFF stores to TMU2: {off["tmu2"]}')
    print('PASS OFF: no store to TCOR2 or TCNT2')
    used = check_order(new)
    check_literals(new, off, used)
    print(f'stage end: NEW {new["end"]:08X}, OFF {off["end"]:08X}')


if __name__ == '__main__':
    main()
