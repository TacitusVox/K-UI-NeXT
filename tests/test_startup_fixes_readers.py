#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/startup-fixes-every-reader.md: the linked checks on each rebuilt reader.

usage: test_startup_fixes_readers.py OUTPUT [--tools PREFIX] [--cc CC]

OUTPUT is a tools/build_startup_fixes.py output. For each reader:
- tests/test_stage_leftover_clear.py executes its linked leaf;
- tests/test_stage_tv60.py checks the TV table, the handoff's order and the
  identify loads against the packaged module;
- tools/check_native_test_vga.py's checks: the relay itself references the
  VGA handoff, the stage defines the handoff, profile and catalog, and the
  packaged module carries the linked stage;
- the stage main loads the leaf after the program's CRC and before the VGA
  profile, the TV profile after the VGA one, and carries both screen lines."""
import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
sys.path.insert(0, str(ROOT / 'tools'))
from test_stage_hook_putback import symbols, functions, code, literal, calls, require  # noqa: E402
from runtime_package import verify  # noqa: E402


def defined(tools, path, *options):
    lines = subprocess.check_output([tools + 'nm', *options, str(path)], text=True).splitlines()
    return {tuple(line.split()[-2:]) for line in lines if line.split()}


def first(body, value):
    hits = [i for i, (_, op, _, c) in enumerate(body) if op in ('mov.l', 'mov.w') and c and literal(c)[0] == value]
    return hits[0] if hits else None


def crc_before(main_body, boot_crc, leaf):
    """The index of the program's CRC call: the last call before the leaf.
    It is known by its target (kui_retail_crc32 links as _kui_stage_crc32 in
    some recipes) or, where the target register was loaded on another path
    (lzo-boot at docs/freestyle-low-keep-spec.md's commit 2), by its result
    going straight into boot_crc."""
    body = code(main_body)
    before = [(i, target) for i, _, target in calls(main_body) if leaf is not None and i < leaf]
    if not before:
        return None
    i, target = before[-1]
    if target.startswith(('_kui_retail_crc32', '_kui_stage_crc32')):
        return i
    regs = {a.rsplit(',', 1)[-1] for _, op, a, c in body[max(0, i - 8):i + 2]
            if op == 'mov.l' and c and literal(c)[0] == boot_crc}
    stored = any(op == 'mov.l' and a.startswith('r0,@') and a[len('r0,@'):] in regs
                 for _, op, a, _ in body[i + 2:i + 4])
    return i if stored else None


def check(name, stage, module, tools, cc):
    run = [sys.executable, str(ROOT / 'tests/test_stage_leftover_clear.py'), str(stage / 'stage.elf'), '--cc', cc]
    subprocess.run(run, check=True, capture_output=True)
    run = [sys.executable, str(ROOT / 'tests/test_stage_tv60.py'), '--stage', str(stage),
           '--module', str(module), '--tools', tools]
    subprocess.run(run, check=True, capture_output=True)

    require(('U', '_kui_native_vga_handoff') in defined(tools, stage / 'stage_asm.o', '-u'),
            name + ': the relay does not reference the VGA handoff')
    need = {('T', '_kui_native_vga_handoff'), ('b', '_native_vga_profile'), ('r', '_kui_game_vga_profiles'),
            ('r', '_kui_game_tv60_profiles'), ('b', '_native_tv60_profile'), ('T', '_kui_stage_leftover_clear')}
    require(need <= defined(tools, stage / 'stage.elf', '--defined-only'),
            name + ': the stage lacks the handoff, a catalog or the leaf')
    blob = module.read_bytes()
    verify(blob)
    image = (stage / 'stage.bin').read_bytes()
    require(blob.count(image) == 1, name + ': the packaged module does not carry the linked stage once')

    table = symbols(tools + 'nm', stage / 'stage.elf')
    dis = subprocess.run([tools + 'objdump', '-d', str(stage / 'stage.elf')], check=True,
                         capture_output=True, text=True).stdout
    body = code(functions(dis)['_kui_retail_stage_main'])
    leaf = first(body, table['_kui_stage_leftover_clear'][0])
    crc = [i for i in [crc_before(functions(dis)['_kui_retail_stage_main'], table['_boot_crc'][0], leaf)]
           if i is not None]
    vga = first(body, table['_native_vga_profile'][0])
    tv = first(body, table['_native_tv60_profile'][0])
    require(crc and leaf is not None and vga is not None and tv is not None,
            name + ': the leaf right after the CRC call, or the VGA or TV profile, is not in the stage main')
    require(crc[-1] < leaf < vga < tv, name + ': order is not CRC, clear, VGA identify, TV identify')
    strings = image.decode('latin-1')
    for line in ('LEFTOVER CLEAR BOUNDS FAILED', 'LEFTOVER CLEARED BEGIN END VB', 'PAL 60 HZ ON TV: '):
        require(line in strings, name + ': no screen line ' + line)
    return dict(crc_call=crc[-1], leaf_load=leaf, vga_load=vga, tv_load=tv)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--tools', default='sh-elf-')
    parser.add_argument('--cc', default='cc')
    args = parser.parse_args()
    readers = json.loads((args.output / 'qualification.json').read_text())['readers']
    require(len(readers) == 6, 'expected the six round 1 readers')
    for name in sorted(readers):
        order = check(name, args.output / 'stage' / name, args.output / 'release' / (name + '.kui'),
                      args.tools, args.cc)
        print('PASS %s: leaf executed, TV table and handoff, VGA relay and package, order %d<%d<%d<%d'
              % (name, order['crc_call'], order['leaf_load'], order['vga_load'], order['tv_load']))


if __name__ == '__main__':
    main()
