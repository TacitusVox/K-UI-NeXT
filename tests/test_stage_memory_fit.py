#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-speed-devils-5b-spec.md, check 3: the memory-fit catalog in a
linked build.

usage: test_stage_memory_fit.py --build DIR [--tools PREFIX] [--sg2 | --viva | --space-race | --yamazaki]

DIR is a TOY_MEMORY_FIT=1 build. Checks: the table and the three edit lists
are in the stage with the spec's values and reach the packaged module; the
VGA handoff applies the memory-fit profile after the VGA and TV ones with no
SHA, no spans and the stage's CRC; the stage main reads the catalog and
stores the matched profile; both Diagnostics-line texts are in the stage;
the stage's memory ends below 8CF00000.
--sg2: DIR is trial reader M's build (TOY_SG2=1, docs/cdda-sg2-plasma-study.md
7.1): the table holds design M's three rows after the three above, each with
its six edits, and the entry's extension word is KUIXRL02, version 1, bit 2
(0x4) at payload offset 0x0F0. Without it the build must not be TOY_SG2=1 and
the table holds the three above only.
--viva: DIR is trial reader V′'s build (TOY_VIVA_STACK=1,
docs/cdda-viva-stack-spec.md 2): the table holds Viva Rock Vegas (E)'s row
after the three above, with its one halfword, and the stage holds both of
its lines' texts. Without it the build must not be TOY_VIVA_STACK=1, and the
stage holds neither text.
--space-race: DIR is trial reader S's build (TOY_SPACE_RACE_FIT=1,
docs/cdda-looney-tunes-l1-spec.md 3.2): the table holds Looney Tunes Space
Race (E)'s row after the three above, with its two halfwords. It adds no
line text. Without it the build must not be TOY_SPACE_RACE_FIT=1.
--yamazaki: DIR is reader Y's build (TOY_YAMAZAKI_FIT=1,
docs/cdda-yamazaki-study.md 7.2): the table holds Yamazaki (J)'s row after
the three above, with its one halfword. It adds no line text. Without it the
build must not be TOY_YAMAZAKI_FIT=1.
A build with TOY_MEMORY_FIT_OWN_SIZE=1 in its record passes the row's own
size to the apply, any other the stage's exec_bytes
(tests/test_memory_fit_own_size.py runs the code itself).
(tests/test_stage_tv60.py and tests/test_stage_hook_putback.py --build are
run separately.)"""
import argparse
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from test_stage_hook_putback import symbols, functions, code, literal, require  # noqa: E402
from test_stage_tv60 import STAGE, PROFILE, cstring, loads, apply_calls, catalog_apply  # noqa: E402

SPEC = [
    ('T17702N', 'V1.004', 'U', 3564486, 0x5CC79176, '_kui_memory_fit_speed_devils_us',
     [(0x00E198, 0x6800, 0x6000), (0x00E19E, 0x0090, 0x008C)]),
    ('T17702D 50', 'V1.004', 'E', 3565030, 0x18EB83DA, '_kui_memory_fit_speed_devils_pal',
     [(0x00E33E, 0x0090, 0x008C)]),
    ('T17702M', 'V1.005', 'J', 3564678, 0x6D8D7037, '_kui_memory_fit_speed_devils_jp',
     [(0x00E178, 0x6800, 0x6000), (0x00E17E, 0x0090, 0x008C)]),
]
SG2 = [
    ('6107181', 'V1.000', 'J', 9513816, 0x780DCABA, '_kui_memory_fit_sg2_trial_jp',
     [(0x7F68DC, 0x7000, 0x5000), (0x7F68DE, 0x0017, 0x0016), (0x852DAC, 0x0900, 0x2B40),
      (0x852DAE, 0x0900, 0x8C92), (0x852DCC, 0x0594, 0x2DAC), (0x852DCE, 0x8C0A, 0x8C86)]),
    ('T1204M', 'V1.002', 'J', 9514072, 0x3235BBF6, '_kui_memory_fit_sg2_jp',
     [(0x7F68DC, 0x7000, 0x5000), (0x7F68DE, 0x0017, 0x0016), (0x852D8C, 0x0900, 0x2C40),
      (0x852D8E, 0x0900, 0x8C92), (0x852DAC, 0x05D4, 0x2D8C), (0x852DAE, 0x8C0A, 0x8C86)]),
    ('T1207N', 'V1.001', 'U', 9514104, 0x0B9BD71C, '_kui_memory_fit_plasma_us',
     [(0x7F68BC, 0x7000, 0x5000), (0x7F68BE, 0x0017, 0x0016), (0x852D6C, 0x0900, 0x2C60),
      (0x852D6E, 0x0900, 0x8C92), (0x852D8C, 0x06B4, 0x2D6C), (0x852D8E, 0x8C0A, 0x8C86)]),
]
VIVA = [
    ('T-45003D50', 'V1.002', 'E', 1581356, 0x148A42B9, '_kui_memory_fit_viva_pal',
     [(0x0A15FE, 0x0D00, 0x0CFF)]),
]
SPACE_RACE = [
    ('T15108D', 'V1.001', 'E', 2217196, 0xBDDED551, '_kui_memory_fit_space_race_eu',
     [(0x068954, 0x8800, 0x17C0), (0x068956, 0xFFFF, 0xFFFB)]),
]
YAMAZAKI = [
    ('HDR-0050', 'V1.005', 'J', 911140, 0xD6A1CBD6, '_kui_memory_fit_yamazaki_jp',
     [(0x002182, 0x0040, 0x003C)]),
]
VIVA_LINES = (b'VIVA STACK AT RAM TOP\0', b'VIVA STACK WITHOUT ITS RECORD\0')
LINES = (b'MEMORY FIT: \0', b'MEMORY FIT: NOT APPLIED - \0')
EXTENSION_AT = 64 + 0x0F0      # the module's 64-byte header, then the payload offset


def apply_size(funcs, handoff, fit, exec_bytes, own):
    """The size the memory-fit apply gets: the row's own (bytes, offset 12 of
    the profile in r4), or the stage's exec_bytes."""
    body = code(handoff)
    after = [i for i, (_, op, _, c) in enumerate(body) if c and literal(c)[0] == fit][0]
    call = [c[0] for c in apply_calls(funcs, handoff) if c[0] >= after][0]
    tail = body[after:call + 2]    # with the call's delay slot
    row = any(op == 'mov.l' and a.startswith('@(12,r4)') for _, op, a, _ in tail)
    stage = exec_bytes in [v for v, _ in loads(tail)]
    require((row, stage) == (own, not own), 'the memory-fit apply gets ' + ('exec_bytes' if own else "the row's size"))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--tools', default='sh-elf-')
    parser.add_argument('--sg2', action='store_true')
    parser.add_argument('--viva', action='store_true')
    parser.add_argument('--space-race', action='store_true')
    parser.add_argument('--yamazaki', action='store_true')
    args = parser.parse_args()
    require(args.sg2 + args.viva + args.space_race + args.yamazaki <= 1,
            '--sg2, --viva, --space-race and --yamazaki are four readers')
    build = args.build
    config = (build / 'toy-suite-config').read_text().split()
    require('TOY_MEMORY_FIT=1' in config, 'not a TOY_MEMORY_FIT=1 build')
    require(('TOY_SG2=1' in config) == args.sg2, 'TOY_SG2=1 build without --sg2, or --sg2 without it')
    require(('TOY_VIVA_STACK=1' in config) == args.viva, 'TOY_VIVA_STACK=1 build without --viva, or --viva without it')
    require(('TOY_SPACE_RACE_FIT=1' in config) == args.space_race,
            'TOY_SPACE_RACE_FIT=1 build without --space-race, or --space-race without it')
    require(('TOY_YAMAZAKI_FIT=1' in config) == args.yamazaki,
            'TOY_YAMAZAKI_FIT=1 build without --yamazaki, or --yamazaki without it')
    spec = (SPEC + (SG2 if args.sg2 else []) + (VIVA if args.viva else []) + (SPACE_RACE if args.space_race else [])
            + (YAMAZAKI if args.yamazaki else []))
    module = (build / 'retail-toy-test-105.kui').read_bytes()
    elf = build / 'stage.elf'
    table = symbols(args.tools + 'nm', elf)
    image = (build / 'stage.bin').read_bytes()
    require(module.find(image) >= 0, 'stage.bin is not in the packaged module')

    profiles, psize, _ = table['_kui_game_memory_fit_profiles']
    require(psize == PROFILE * len(spec), f'profile table is {psize} bytes')
    for i, (product, version, area, size, crc, edits_name, edits) in enumerate(spec):
        at = profiles + i * PROFILE - STAGE
        (p_product, p_version, p_area, p_bytes, p_crc, p_edits, p_count,
         p_sha, p_adler, p_spans, p_span_count) = struct.unpack_from('<IIBxxxIIIIIIII', image, at)
        require(cstring(image, p_product) == product and cstring(image, p_version) == version,
                f'entry {i} identity')
        require(chr(p_area) == area and p_bytes == size and p_crc == crc, f'entry {i} size/CRC')
        require(p_sha == 0 and p_adler == 0 and p_spans == 0 and p_span_count == 0, f'entry {i} proofs')
        eaddr, esize, _ = table[edits_name]
        require(p_edits == eaddr and p_count == len(edits) and esize == 8 * len(edits), f'entry {i} edits')
        got = [struct.unpack_from('<IHH', image, eaddr - STAGE + 8 * k) for k in range(len(edits))]
        require(got == edits, f'entry {i} edit values {got}')
    for text in LINES:
        require(text in image, f'line text {text!r} is not in the stage')
    for text in VIVA_LINES:
        require((text in image) == args.viva, f'line text {text!r} ' + ('missing' if args.viva else 'present'))

    dis = subprocess.run([args.tools + 'objdump', '-d', str(elf)], check=True,
                         capture_output=True, text=True).stdout
    funcs = functions(dis)
    fit = table['_native_memory_fit_profile'][0]
    tv = table['_native_tv60_profile'][0]
    vga = table['_native_vga_profile'][0]

    handoff = funcs['_kui_native_vga_handoff']
    seen = [v for v, _ in loads(handoff)]
    require(all(p in seen for p in (vga, tv, fit)) and
            seen.index(vga) < seen.index(tv) < seen.index(fit),
            'handoff does not test the VGA, TV and memory-fit profiles in that order')
    applies = apply_calls(funcs, handoff)
    # docs/freestyle-low-keep-spec.md: the low-area keep list adds a fourth;
    # docs/cdda-stream-ports-spec.md: the port-split list adds one.
    expected = 3 + ('_native_low_keep_profile' in table) + ('_native_port_split_profile' in table)
    require(len(applies) == expected, f'handoff has {len(applies)} apply calls')
    catalog_apply(funcs, handoff, fit, table['_boot_crc'][0], 'memory-fit')
    own = 'TOY_MEMORY_FIT_OWN_SIZE=1' in config
    apply_size(funcs, handoff, fit, table['_exec_bytes'][0], own)

    values = [v for v, _ in loads(funcs['_kui_retail_stage_main'])]
    for need, what in ((profiles, 'memory-fit catalog'), (fit, 'memory-fit profile')):
        require(need in values, f'stage main does not load the {what}')
    others = [n for n, body in funcs.items() if n not in ('_kui_native_vga_handoff', '_kui_retail_stage_main')
              and fit in [v for v, _ in loads(body)]]
    require(not others, f'memory-fit profile also used by {others}')

    end = table['__retail_stage_bss_end'][0]
    require(end < 0x8CF00000, f'stage memory ends at {end:08x}')
    word = module[EXTENSION_AT:EXTENSION_AT + 16]
    if args.sg2:
        require(word == b'KUIXRL02' + struct.pack('<II', 1, 4), f'extension word {word.hex()}')
    else:
        require(not word.startswith(b'KUIXRL02') or 'TOY_AIRFORCE=1' in config,
                'an extension word in a build that is neither kit J nor M')
    print(f'PASS memory-fit catalog linked: {len(spec)} entries, {sum(len(e[6]) for e in spec)} edits, '
          f'both line texts, handoff order, identify loads, stage end {end:08X}'
          + (', extension word KUIXRL02 version 1 bits 00000004' if args.sg2 else '')
          + (", Viva's two line texts" if args.viva else '')
          + (", Space Race's row" if args.space_race else '')
          + (", Yamazaki's row" if args.yamazaki else '')
          + (", each row applied with its own size" if own else ''))


if __name__ == '__main__':
    main()
