#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/freestyle-low-keep-spec.md, check 5: the low-area keep list in a
linked reader. A build with TOY_LOW_KEEP_VBLANK=1 has the list's second edit
(docs/cdda-freestyle-study.md 6.2).

usage: test_stage_low_keep.py --build DIR [--tools PREFIX]
       test_stage_low_keep.py --stage DIR --module FILE [--tools PREFIX]

--build is a TOY_LOW_KEEP=1 CD music build (stage.elf, stage.bin and
retail-toy-test-105.kui in DIR); --stage/--module is one reader of a
tools/build_startup_fixes.py output. Checks: the list's one entry and edit
with the spec's values; both line texts; the stage main loads the list and
stores the matched profile, after the program's CRC call, the leftover
clear, the VGA, TV and (where linked) memory-fit identifies; the handoff
applies VGA, TV, memory fit (where linked) and then low keep, with the
stage's CRC, no SHA and no spans; only the main and the handoff use the
profile; the packaged module carries the linked stage once; the stage ends
below 8CF00000."""
import argparse
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
sys.path.insert(0, str(ROOT / 'tools'))
from test_stage_hook_putback import symbols, functions, code, literal, require  # noqa: E402
from test_stage_tv60 import STAGE, PROFILE, cstring, loads, apply_calls, catalog_apply  # noqa: E402
from runtime_package import verify  # noqa: E402
from test_startup_fixes_readers import crc_before  # noqa: E402

SPEC = ('T40214D 50', 'V1.000', 'E', 849824, 0xE3BBD1F1, '_kui_low_keep_freestyle_pal',
        [(0x09476C, 0x410B, 0x0009)])
# TOY_LOW_KEEP_RAZOR_US=1: the US disc, the same program and the same edits.
RAZOR = ('T40219N', 'V1.000', 'U') + SPEC[3:]
SECOND = (0x09A350, 0x0194, 0x0009)
LINES = (b'LOW AREA KEPT: \0', b'LOW AREA KEPT: NOT APPLIED - \0')


def first(body, value):
    hits = [i for i, (_, op, _, c) in enumerate(body) if op in ('mov.l', 'mov.w') and c and literal(c)[0] == value]
    return hits[0] if hits else None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('--stage', type=Path)
    parser.add_argument('--module', type=Path)
    parser.add_argument('--tools', default='sh-elf-')
    args = parser.parse_args()
    second = razor = False
    if args.build:
        require(not args.stage and not args.module, '--build or --stage/--module, not both')
        switches = (args.build / 'toy-suite-config').read_text().split()
        require('TOY_LOW_KEEP=1' in switches, 'not a TOY_LOW_KEEP=1 build')
        second = 'TOY_LOW_KEEP_VBLANK=1' in switches
        razor = 'TOY_LOW_KEEP_RAZOR_US=1' in switches
        stage, module = args.build, args.build / 'retail-toy-test-105.kui'
    else:
        require(args.stage and args.module, '--build or --stage and --module')
        stage, module = args.stage, args.module
    elf = stage / 'stage.elf'
    table = symbols(args.tools + 'nm', elf)
    image = (stage / 'stage.bin').read_bytes()
    blob = module.read_bytes()
    verify(blob)
    require(blob.count(image) == 1, 'the packaged module does not carry the linked stage once')

    entries = [SPEC] + ([RAZOR] if razor else [])
    profiles, psize, _ = table['_kui_game_low_keep_profiles']
    require(psize == PROFILE * len(entries), f'profile table is {psize} bytes')
    for n, (product, version, area, size, crc, edits_name, edits) in enumerate(entries):
        if second:
            edits = edits + [SECOND]
        (p_product, p_version, p_area, p_bytes, p_crc, p_edits, p_count,
         p_sha, p_adler, p_spans, p_span_count) = struct.unpack_from(
            '<IIBxxxIIIIIIII', image, profiles - STAGE + PROFILE * n)
        require(cstring(image, p_product) == product and cstring(image, p_version) == version, 'identity')
        require(chr(p_area) == area and p_bytes == size and p_crc == crc, 'size/CRC')
        require(p_sha == 0 and p_adler == 0 and p_spans == 0 and p_span_count == 0, 'proofs')
        eaddr, esize, _ = table[edits_name]
        require(p_edits == eaddr and p_count == len(edits) and esize == 8 * len(edits), 'edits')
        got = [struct.unpack_from('<IHH', image, eaddr - STAGE + 8 * k) for k in range(len(edits))]
        require(got == edits, f'edit values {got}')
    for text in LINES:
        require(text in image, f'line text {text!r} is not in the stage')

    dis = subprocess.run([args.tools + 'objdump', '-d', str(elf)], check=True,
                         capture_output=True, text=True).stdout
    funcs = functions(dis)
    low = table['_native_low_keep_profile'][0]
    vga = table['_native_vga_profile'][0]
    tv = table['_native_tv60_profile'][0]
    fit = table.get('_native_memory_fit_profile', (None,))[0]
    order = [vga, tv] + ([fit] if fit is not None else []) + [low]

    handoff = funcs['_kui_native_vga_handoff']
    seen = [v for v, _ in loads(handoff)]
    require(all(p in seen for p in order) and [seen.index(p) for p in order] == sorted(seen.index(p) for p in order),
            'handoff does not test VGA, TV, memory fit and low keep in that order')
    applies = apply_calls(funcs, handoff)
    # docs/cdda-stream-ports-spec.md: the port-split list adds one.
    expected = len(order) + ('_native_port_split_profile' in table)
    require(len(applies) == expected, f'handoff has {len(applies)} apply calls, not {expected}')
    catalog_apply(funcs, handoff, low, table['_boot_crc'][0], 'low-keep')

    main_body = funcs['_kui_retail_stage_main']
    body = code(main_body)
    leaf = first(body, table['_kui_stage_leftover_clear'][0])
    crc_call = [i for i in [crc_before(main_body, table['_boot_crc'][0], leaf)] if i is not None]
    marks = [first(body, p) for p in order]
    list_load = first(body, profiles)
    require(crc_call and leaf is not None and None not in marks and list_load is not None,
            'the CRC call, the leaf, an identify or the list is not in the stage main')
    require(crc_call[-1] < leaf < marks[0] and marks == sorted(marks) and marks[-2] < list_load,
            f'stage main order is not CRC, clear, VGA, TV, (memory fit), low keep: {crc_call, leaf, marks, list_load}')
    others = [n for n, f in funcs.items() if n not in ('_kui_native_vga_handoff', '_kui_retail_stage_main')
              and low in [v for v, _ in loads(f)]]
    require(not others, f'low-keep profile also used by {others}')

    end = table['__retail_stage_bss_end'][0]
    require(end < 0x8CF00000, f'stage memory ends at {end:08x}')
    print(f'PASS low-area keep linked: {len(entries)} entr{"ies" if razor else "y"}, {len(edits)} edit{"s" if second else ""}, both line texts, main order '
          f'{crc_call[-1]}<{leaf}<{"<".join(map(str, marks))}, handoff {len(applies)} applies, '
          f'stage end {end:08X}')


if __name__ == '__main__':
    main()
