#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce stack spec, sections 1 and 2: the linked low heap hook of the accepted CD music reader, the two
words its second stack check loads, and who else names them. Reads the linked files of a reader build; it
changes nothing.

usage: python3 literal_refs.py BUILD [EARLIER_BUILD]

BUILD           the accepted reader's build folder (f44a296bc308): resident-sci.elf/.bin, resident-legacy.elf/
                .bin, native-worker.bin, native-ra-aux.bin, stage.elf/.bin, toy-suite-config
EARLIER_BUILD   optional: the build before it (e6a7c70c3103), to show the low readers differ in the build
                label only."""
import hashlib, re, struct, sys
from pathlib import Path
sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tools'))
from check_vmu_native_worker_gateway import read_elf, symbol_bytes  # noqa: E402

LOW = 0x8C004000
HOOK = '_kui_vmu_observe_heap_hook'
TOP = (0x0CFF0100, 0x0D000000)
IP = (0x0C008100, 0x0C00F400)


def halves(blob):
    return struct.unpack('<%dH' % (len(blob) // 2), blob[:len(blob) & ~1])


def loads_to(blob, base, target):
    """Every even address in blob whose halfword, read as `mov.l @(disp,PC),Rn`, would load from target.
    The whole blob is read as if it were code, so data that looks like such a load is counted too."""
    out = []
    for i, op in enumerate(halves(blob)):
        at = base + 2 * i
        if op >> 12 == 0xD and ((at + 4) & ~3) + 4 * (op & 0xFF) == target:
            out.append((at, op))
    return out


def names(blob, address):
    """Byte offsets where blob holds address in any of the three aliases, at any alignment."""
    out = []
    for alias in (0x00000000, 0x80000000, 0xA0000000):
        pat = struct.pack('<I', (address & 0x1FFFFFFF) | alias)
        at = blob.find(pat)
        while at >= 0:
            out.append(at)
            at = blob.find(pat, at + 1)
    return out


def label_of(blob):
    return re.search(rb'BUILD [0-9a-fA-F]{12}', blob).group().decode()


def digest(path):
    data = Path(path).read_bytes()
    return f'{Path(path).name}: {len(data):,} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}'


def low_reader(build, name):
    elf = read_elf(build / f'{name}.elf')
    blob = (build / f'{name}.bin').read_bytes()
    symbols = elf[4]
    base, body, _ = symbol_bytes(elf, HOOK, 2)
    loads = [p for p in elf[2] if p[0] == 1]
    binary_end = max(p[2] + p[4] for p in loads)
    memory_end = max(p[2] + p[5] for p in loads)
    variables = symbols['__retail_resident_bss_begin'][0]
    control, control_bytes = symbols['_kui_vmu_observe_boot_control'][:2]
    original, original_bytes = symbols['_kui_vmu_native_heap_original'][:2]
    print(f'== {name}')
    print(f'linked bytes {LOW:08X}..{binary_end:08X} ({len(blob):,} in the file); variables from {variables:08X}: '
          f'{variables - binary_end} bytes free; memory ends {memory_end:08X}')
    print(f'the heap hook: {base:08X}..{base + len(body):08X} ({len(body)} bytes); the return hook: '
          f'{symbols["_kui_vmu_observe_return_hook"][0]:08X}; resume offset '
          f'{symbols["__kui_native_heap_resume_offset"][0]:#x}')
    print(f'the control block: {control:08X}, {control_bytes} bytes; the heap original: {original:08X}, '
          f'{original_bytes} bytes; between them {original - control - control_bytes} bytes of padding')
    assert blob[base - LOW:base - LOW + len(body)] == body, 'the .bin does not hold the hook as linked'
    markers = sorted(n for n in symbols if 'owner_stack' in n)
    print(f'markers: {", ".join(markers)}')
    found = {}
    for label, value in (('IP low', IP[0]), ('IP high', IP[1]), ('top low', TOP[0]), ('top high', TOP[1])):
        at = [i for i in range(0, len(body) - 3, 4) if struct.unpack_from('<I', body, i)[0] == value and
              not (base + i) & 3]
        anywhere = body.count(struct.pack('<I', value))
        found[label] = [base + i for i in at]
        whole = [LOW + i for i in range(0, len(blob) - 3, 4) if struct.unpack_from('<I', blob, i)[0] == value]
        print(f'  {label} {value:08X}: {len(at)} word(s) in the hook at '
              f'{", ".join(f"{a:08X}" for a in found[label]) or "-"} ({anywhere} at any alignment); '
              f'{len(whole)} aligned word(s) in the whole reader')
    if not found['top low']:
        second = [op for op in halves(body) if op in (0x3102, 0x3106)]
        print(f'  no second window: the hook holds {len(second)} compare(s) of R1 against R0 '
              '(two for the IP window alone)')
        return elf, blob, None
    low_at, high_at = found['top low'][0], found['top high'][0]
    assert high_at == low_at + 4 and len(found['top low']) == len(found['top high']) == 1
    print(f'  the pair: {low_at:08X} and {high_at:08X}, adjacent, in the cache line '
          f'{low_at & ~31:08X}..{(low_at & ~31) + 31:08X}')
    for label, at in (('top low', low_at), ('top high', high_at)):
        inside = loads_to(body, base, at)
        whole = loads_to(blob, LOW, at)
        print(f'  loads of {label} ({at:08X}): {len(inside)} in the hook at '
              f'{", ".join(f"{a:08X} ({op:04X})" for a, op in inside)}; {len(whole)} in the whole reader '
              '(every halfword read as code)')
        assert len(inside) == 1 and [a for a, _ in whole] == [a for a, _ in inside]
    # The other two PC-relative forms, over the whole reader read as code: a word load (mov.w) that would
    # read inside the pair, and mova, which would take the address of either word.
    words = [LOW + 2 * i for i, op in enumerate(halves(blob))
             if op >> 12 == 0x9 and low_at <= LOW + 2 * i + 4 + 2 * (op & 0xFF) < high_at + 4]
    movas = [LOW + 2 * i for i, op in enumerate(halves(blob))
             if op >> 8 == 0xC7 and ((LOW + 2 * i + 4) & ~3) + 4 * (op & 0xFF) in (low_at, high_at)]
    print(f'  word loads (mov.w) that read inside the pair: {len(words)}; mova of either word: {len(movas)} '
          '(the whole reader, every halfword read as code)')
    assert not words and not movas
    first = loads_to(body, base, low_at)[0][0]
    block = halves(body[first - base:first - base + 12])
    text = ('mov.l low,r0', 'cmp/hs r0,r1', 'bf (fault 11)', 'mov.l high,r0', 'cmp/hi r0,r1', 'bf (stack admitted)')
    print('  the second check, as linked:')
    for i, (op, what) in enumerate(zip(block, text)):
        print(f'    {first + 2 * i:08X}: {op:04X}  {what}')
    assert block[0] >> 8 == 0xD0 and block[1] == 0x3102 and block[2] >> 8 == 0x8B and \
        block[3] >> 8 == 0xD0 and block[4] == 0x3106 and block[5] >> 8 == 0x8B
    fault = first + 4 + 4 + 2 * ((block[2] & 0xFF) - (256 if block[2] & 0x80 else 0))
    ok = first + 10 + 4 + 2 * ((block[5] & 0xFF) - (256 if block[5] & 0x80 else 0))
    print(f'    the first branch goes to {fault:08X} (the next instruction: mov #11,r1 = '
          f'{halves(body[fault - base:fault - base + 2])[0]:04X}); the second to {ok:08X}, '
          f'{ok - base:#x} into the hook')
    line = low_at & ~31
    words = struct.unpack_from('<8I', blob, line - LOW)
    print(f'  the line {line:08X}: ' + ' '.join(f'{x:08X}' for x in words))
    return elf, blob, (low_at, high_at)


def main():
    build = Path(sys.argv[1])
    config = (build / 'toy-suite-config').read_text().split()
    print('recipe switches: ' + ' '.join(c for c in config if c.split('=')[0] in (
        'TOY_LEFTOVER_CLEAR', 'TOY_HOOK_PUTBACK', 'TOY_TOP_STACK', 'TOY_ROUTE_REBIND', 'TOY_CDDA_WAIT_ALL')))
    for name in ('retail-toy-test-105.kui', 'resident-sci.elf', 'resident-sci.bin', 'resident-legacy.elf',
                 'resident-legacy.bin', 'native-worker.bin', 'native-ra-aux.bin', 'stage.elf', 'stage.bin'):
        print('input ' + digest(build / name))
    print('the low reader\'s label: ' + label_of((build / 'resident-sci.bin').read_bytes()))
    module = (build / 'retail-toy-test-105.kui').read_bytes()
    for part in ('resident-sci.bin', 'resident-legacy.bin', 'native-worker.bin', 'native-ra-aux.bin'):
        blob = (build / part).read_bytes()
        at, count = module.find(blob), module.count(blob)
        print(f'{part} sits whole in the module: {"at offset %d" % at if at >= 0 else "NO"} ({count} time(s))')
    stage_blob = (build / 'stage.bin').read_bytes()
    print(f'the module holds the stage\'s first 4,096 bytes {module.count(stage_blob[:4096])} time(s) '
          f'(the stage is stored packed or in pieces if 0)')
    print()
    _, sci_blob, pair = low_reader(build, 'resident-sci')
    print()
    low_reader(build, 'resident-legacy')
    print()
    print('who names the pair\'s two addresses (a word equal to either, in any alias, at any byte offset):')
    for part in ('resident-sci.bin', 'resident-legacy.bin', 'native-worker.bin', 'native-ra-aux.bin', 'stage.bin'):
        blob = (build / part).read_bytes()
        hits = [len(names(blob, at)) for at in pair]
        print(f'  {part}: {hits[0]} and {hits[1]}')
    stage = read_elf(build / 'stage.elf')
    end = stage[4]['__retail_stage_bss_end'][0]
    block, copy = stage[4]['_hook_putback'], stage[4]['_hook_putback_copy']
    print()
    print(f'the stage: memory ends {end:08X}; the put-back block {block[0]:08X}, {block[1]} bytes; its copy '
          f'{copy[0]:08X}, {copy[1]} bytes ({copy[1] // 4} words from {LOW:08X}: the pair is words '
          f'{(pair[0] - LOW) // 4} and {(pair[1] - LOW) // 4}, in the copy\'s code part, below the variables)')
    for name in ('_kui_native_owner_stack_ok', '_kui_native_stack_in', '_kui_native_hook_putback_run',
                 '_native_arena_install', '_kui_vmu_observe_stage_install', '_native_installer_stack'):
        at, size = stage[4][name][:2]
        print(f'  {name}: {at:08X}, {size} bytes')
    if len(sys.argv) > 2:
        other = Path(sys.argv[2])
        print()
        for name in ('resident-sci.bin', 'resident-legacy.bin'):
            a, b = (build / name).read_bytes(), (other / name).read_bytes()
            diff = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
            print(f'{name} against the earlier build ({label_of(b)}; {digest(other / name)}): sizes {len(a)} '
                  f'and {len(b)}, {len(diff)} bytes differ, offsets {diff[0]:#x}..{diff[-1]:#x}, all inside the '
                  f'label ({label_of(a)!r} for {label_of(b)!r})')
            at = a.find(label_of(a).encode())
            assert at <= diff[0] and diff[-1] < at + len(label_of(a))


if __name__ == '__main__':
    main()
