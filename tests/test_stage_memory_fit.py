#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-speed-devils-5b-spec.md, check 3: the memory-fit catalog in a
linked build.

usage: test_stage_memory_fit.py --build DIR [--tools PREFIX] [OPTION ...]

DIR is a TOY_MEMORY_FIT=1 build. Checks: the table and its edit lists are in
the stage with the spec's values and reach the packaged module; the VGA
handoff applies the memory-fit profile after the VGA and TV ones with no SHA,
no spans and the stage's CRC; the stage main reads the catalog and stores the
matched profile; both Diagnostics-line texts are in the stage; the stage's
memory ends below 8CF00000.
Without an option the table holds Speed Devils' three rows only. An OPTION
names a disc's or a reader's own rows (OPTIONS below, for example --yamazaki);
a reader that holds several takes all of theirs at once. The table must then
be the three rows and the chosen ones, no more and no fewer. Each option goes
together with its switch in the build's record: a build with the switch and
without the option fails, and the other way round. An option's line texts and
extension bits are in the build exactly when it is chosen.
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
from typing import NamedTuple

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
LINES = (b'MEMORY FIT: \0', b'MEMORY FIT: NOT APPLIED - \0')
EXTENSION_AT = 64 + 0x0F0      # the module's 64-byte header, then the payload offset


class Option(NamedTuple):
    option: str             # of this test
    switch: str             # =1 in the build's record exactly when the option is given
    rows: list              # as in SPEC; a row of a program SPEC holds takes that row's place
    lines: tuple = ()       # further texts in the stage
    extension: int = 0      # bits in the entry's extension word (KUIXRL02, version 1)
    says: str = ''          # for the PASS line
    asks: tuple = ()        # stage functions that also read which row was found


# A new disc needs its entry here and nothing else in this file. The order need
# not be the catalog's. The lines that only name an option keep a place for
# work under way, so that branches merge without a conflict: put your entry
# directly under its name.
OPTIONS = [
    # Trial reader M, docs/cdda-sg2-plasma-study.md 7.1: design M's three rows.
    Option('--sg2', 'TOY_SG2', [
        ('6107181', 'V1.000', 'J', 9513816, 0x780DCABA, '_kui_memory_fit_sg2_trial_jp',
         [(0x7F68DC, 0x7000, 0x5000), (0x7F68DE, 0x0017, 0x0016), (0x852DAC, 0x0900, 0x2B40),
          (0x852DAE, 0x0900, 0x8C92), (0x852DCC, 0x0594, 0x2DAC), (0x852DCE, 0x8C0A, 0x8C86)]),
        ('T1204M', 'V1.002', 'J', 9514072, 0x3235BBF6, '_kui_memory_fit_sg2_jp',
         [(0x7F68DC, 0x7000, 0x5000), (0x7F68DE, 0x0017, 0x0016), (0x852D8C, 0x0900, 0x2C40),
          (0x852D8E, 0x0900, 0x8C92), (0x852DAC, 0x05D4, 0x2D8C), (0x852DAE, 0x8C0A, 0x8C86)]),
        ('T1207N', 'V1.001', 'U', 9514104, 0x0B9BD71C, '_kui_memory_fit_plasma_us',
         [(0x7F68BC, 0x7000, 0x5000), (0x7F68BE, 0x0017, 0x0016), (0x852D6C, 0x0900, 0x2C60),
          (0x852D6E, 0x0900, 0x8C92), (0x852D8C, 0x06B4, 0x2D6C), (0x852D8E, 0x8C0A, 0x8C86)]),
    ], extension=0x4),
    # Trial reader V′, docs/cdda-viva-stack-spec.md 2: Viva Rock Vegas (E).
    Option('--viva', 'TOY_VIVA_STACK', [
        ('T-45003D50', 'V1.002', 'E', 1581356, 0x148A42B9, '_kui_memory_fit_viva_pal',
         [(0x0A15FE, 0x0D00, 0x0CFF)]),
    ], lines=(b'VIVA STACK AT RAM TOP\0', b'VIVA STACK WITHOUT ITS RECORD\0'),
        says="Viva's two line texts"),
    # Trial reader S, docs/cdda-looney-tunes-l1-spec.md 3.2: Looney Tunes Space
    # Race (E).
    Option('--space-race', 'TOY_SPACE_RACE_FIT', [
        ('T15108D', 'V1.001', 'E', 2217196, 0xBDDED551, '_kui_memory_fit_space_race_eu',
         [(0x068954, 0x8800, 0x17C0), (0x068956, 0xFFFF, 0xFFFB)]),
    ], says="Space Race's row"),
    # Reader Y, docs/cdda-yamazaki-study.md 7.2: Yamazaki (J).
    Option('--yamazaki', 'TOY_YAMAZAKI_FIT', [
        ('HDR-0050', 'V1.005', 'J', 911140, 0xD6A1CBD6, '_kui_memory_fit_yamazaki_jp',
         [(0x002182, 0x0040, 0x003C)]),
    ], says="Yamazaki's row"),
    # --plasma-e
    # --sound-rows
    # --rogue-spear
    # Reader R, docs/cdda-rogue-spear-study.md 6.2 (R3, R4): Rogue Spear (E).
    Option('--rogue-spear', 'TOY_ROGUE_SPEAR', [
        ('T45002D-05', 'V1.001', 'E', 3215524, 0xCDA7D79C, '_kui_memory_fit_rogue_spear_eu', [
            (0x00069C, 0xFE72, 0x06A0), (0x00069E, 0x8C2C, 0x8C01), (0x0006A0, 0xD21F, 0x57E4),
            (0x0006A2, 0xE504, 0xD009), (0x0006A4, 0x6322, 0x3708), (0x0006A6, 0x73FC, 0xC709),
            (0x0006A8, 0x343C, 0x6603), (0x0006AA, 0x3453, 0x6466), (0x0006AC, 0x8900, 0x2448),
            (0x0006AE, 0x6453, 0x8909), (0x0006B0, 0xE55F, 0x6566), (0x0006B2, 0x3457, 0x6143),
            (0x0006B4, 0x8B00, 0x317C), (0x0006B6, 0x6453, 0x6046), (0x0006B8, 0x000B, 0x2102),
            (0x0006BA, 0x6043, 0x4510), (0x0006BC, 0xD019, 0x8FFB), (0x0006BE, 0x000B, 0x7104),
            (0x0006C0, 0x0009, 0xAFF3), (0x0006C2, 0xD419, 0x0009), (0x0006C4, 0x6340, 0x000B),
            (0x0006C6, 0x2338, 0xE0FF), (0x0006C8, 0x8901, 0x0000), (0x0006CA, 0x000B, 0x8C01),
            (0x0006CC, 0x6043, 0x4278), (0x0006CE, 0xE000, 0x8C2F), (0x0006D0, 0x000B, 0x0003),
            (0x0006D2, 0x0009, 0x0000), (0x0006D4, 0xD415, 0x2D6C), (0x0006D6, 0x6340, 0x8C2F),
            (0x0006D8, 0x2338, 0x0001), (0x0006DA, 0x8D08, 0x0000), (0x0006DC, 0xE500, 0x29EC),
            (0x0006DE, 0x6344, 0x8C2F), (0x0006E0, 0x2338, 0x0001), (0x0006E2, 0x8BFC, 0x0000),
            (0x0006E4, 0x7401, 0x6F50), (0x0006E6, 0x6340, 0x8C2F), (0x0006E8, 0x2338, 0x0003),
            (0x0006EA, 0x8FF8, 0x0000), (0x0006EC, 0x7501, 0xFE8C), (0x0006EE, 0x000B, 0x8C2C),
            (0x0006F0, 0x6053, 0x0004), (0x0006F2, 0xD50E, 0x0000), (0x0006F4, 0x6350, 0xA408),
            (0x0006F6, 0x2338, 0x8C24), (0x0006F8, 0x8D0B, 0x0003), (0x0006FA, 0xE600, 0x0000),
            (0x0006FC, 0x3640, 0x2BB0), (0x0006FE, 0x8B01, 0x8C21), (0x000700, 0x000B, 0x0001),
            (0x000702, 0x6053, 0x0000), (0x000704, 0x6354, 0x1F00), (0x000706, 0x2338, 0x8C13),
            (0x000708, 0x8BFC, 0x0001), (0x00070A, 0x6350, 0x0000), (0x00070C, 0x2338, 0x2390),
            (0x00070E, 0x8FF5, 0x8C13), (0x000710, 0x7601, 0x0001), (0x000712, 0xE000, 0x0000),
            (0x000714, 0x000B, 0x069C), (0x000716, 0x0009, 0x8C01), (0x000718, 0x0009, 0x0022),
            (0x00071A, 0x0009, 0x0000), (0x00071C, 0x0009, 0x0000), (0x00071E, 0x0009, 0x0000),
            (0x000720, 0xDF18, 0x04E0), (0x000722, 0x8C25, 0x8C42), (0x121F02, 0xE314, 0xE313),
            (0x122392, 0xE314, 0xE313), (0x202BB0, 0x3F54, 0x0720), (0x202BB2, 0x8C31, 0x8C01)]),
    ], says="Rogue Spear's row"),
    # --v-rally
    # Reader vr, docs/cdda-v-rally-study.md 7.2 (R1, R2): Test Drive V-Rally (US), V-Rally 2 Expert Edition (E).
    Option('--v-rally', 'TOY_VRALLY', [
        ('T15110N', 'V1.001', 'U', 2401060, 0x4F65A454, '_kui_memory_fit_vrally_us',
         [(0x0ADE54, 0xE47A, 0xE421), (0x0ADE74, 0xA100, 0x1100), (0x0ADE76, 0x0007, 0x0002),
          (0x23CD2C, 0xFA80, 0x6A80), (0x23CD2E, 0x8C35, 0x8C3A), (0x0A9CD0, 0xE040, 0xE03E)]),
        ('T15105D 50', 'V0.002', 'E', 2399460, 0x9AD00B70, '_kui_memory_fit_vrally2_eu',
         [(0x0AD880, 0xE47A, 0xE421), (0x0AD8A0, 0xA100, 0x1100), (0x0AD8A2, 0x0007, 0x0002),
          (0x23C6EC, 0xF360, 0x6360), (0x23C6EE, 0x8C35, 0x8C3A), (0x0A96FC, 0xE040, 0xE03E)]),
    ], lines=(b'HEAP START NOT MOVED\0',), says="the two V-Rally rows", asks=('_kui_retail_stage_relay',)),
    # --seventh-cross
    # --coaster2
    # --stunt-gp
    # --large-fit
    # --speed-devils
]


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


def chosen_rows(chosen):
    """SPEC with the chosen options' rows: added, or in the place of the row
    with the same identity."""
    rows = {r[:5]: r for r in SPEC}
    for option in chosen:
        for row in option.rows:
            require(row[:5] not in rows or rows[row[:5]] in SPEC,
                    f'{row[0]} {row[1]} is in two of the chosen options')
            rows[row[:5]] = row
    return rows


def main():
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--tools', default='sh-elf-')
    for o in OPTIONS:
        parser.add_argument(o.option, dest=o.option, action='store_true')
    args = parser.parse_args()
    chosen = [o for o in OPTIONS if getattr(args, o.option)]
    build = args.build
    config = (build / 'toy-suite-config').read_text().split()
    require('TOY_MEMORY_FIT=1' in config, 'not a TOY_MEMORY_FIT=1 build')
    for o in OPTIONS:
        require((o.switch + '=1' in config) == (o in chosen),
                f'{o.switch}=1 build without {o.option}, or {o.option} without it')
    spec = chosen_rows(chosen)
    module = (build / 'retail-toy-test-105.kui').read_bytes()
    elf = build / 'stage.elf'
    table = symbols(args.tools + 'nm', elf)
    image = (build / 'stage.bin').read_bytes()
    require(module.find(image) >= 0, 'stage.bin is not in the packaged module')

    profiles, psize, _ = table['_kui_game_memory_fit_profiles']
    require(psize == PROFILE * len(spec), f'profile table is {psize} bytes')
    left = dict(spec)
    for i in range(len(spec)):
        at = profiles + i * PROFILE - STAGE
        (p_product, p_version, p_area, p_bytes, p_crc, p_edits, p_count,
         p_sha, p_adler, p_spans, p_span_count) = struct.unpack_from('<IIBxxxIIIIIIII', image, at)
        identity = (cstring(image, p_product), cstring(image, p_version), chr(p_area), p_bytes, p_crc)
        require(identity in left, f'entry {i} identity {identity}: not a chosen row, or there twice')
        edits_name, edits = left.pop(identity)[5:]
        require(p_sha == 0 and p_adler == 0 and p_spans == 0 and p_span_count == 0, f'entry {i} proofs')
        eaddr, esize, _ = table[edits_name]
        require(p_edits == eaddr and p_count == len(edits) and esize == 8 * len(edits), f'entry {i} edits')
        got = [struct.unpack_from('<IHH', image, eaddr - STAGE + 8 * k) for k in range(len(edits))]
        require(got == edits, f'entry {i} edit values {got}')
    for text in LINES:
        require(text in image, f'line text {text!r} is not in the stage')
    for o in OPTIONS:
        for text in o.lines:
            require((text in image) == (o in chosen), f'line text {text!r} ' + ('missing' if o in chosen else 'present'))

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
    asks = {n for o in chosen for n in o.asks}
    require(set(others) == asks, f'memory-fit profile also used by {others}, wanted {sorted(asks)}')

    end = table['__retail_stage_bss_end'][0]
    require(end < 0x8CF00000, f'stage memory ends at {end:08x}')
    word = module[EXTENSION_AT:EXTENSION_AT + 16]
    bits = 0
    for o in chosen:
        bits |= o.extension
    if bits:
        require(word == b'KUIXRL02' + struct.pack('<II', 1, bits), f'extension word {word.hex()}')
    else:
        require(not word.startswith(b'KUIXRL02') or 'TOY_AIRFORCE=1' in config,
                'an extension word in a build whose options have none and that is not kit J')
    print(f'PASS memory-fit catalog linked: {len(spec)} entries, {sum(len(r[6]) for r in spec.values())} edits, '
          f'both line texts, handoff order, identify loads, stage end {end:08X}'
          + (f', extension word KUIXRL02 version 1 bits {bits:08X}' if bits else '')
          + ''.join(', ' + o.says for o in chosen if o.says)
          + (", each row applied with its own size" if own else ''))


if __name__ == '__main__':
    main()
