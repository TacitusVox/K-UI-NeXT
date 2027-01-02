#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/pal-60hz-tv-catalog.md, check 3: the TV catalog in a linked build.

usage: test_stage_tv60.py --build DIR [--tools PREFIX] [--speed-devils | --rally-europe | --rogue-spear]
       test_stage_tv60.py --stage DIR --module KUI [--tools PREFIX]

DIR is a TOY_TV60=1 build, or (docs/startup-fixes-every-reader.md) a folder
holding another reader's stage.elf and stage.bin with its packaged module. Checks: the table and both edit lists are in the
stage with the spec's values and reach the packaged module; the VGA handoff
applies the TV profile after the VGA one with no SHA, no spans and the
stage's CRC; the stage main reads PCTRA, PDTRA and the region address
and stores the matched profile; the stage's memory ends below 8CF00000.
--speed-devils: DIR is a TOY_SPEED_DEVILS_FIT=1 build
(docs/cdda-speed-devils-music-study.md 7.3): the table also holds Speed Devils
PAL's row, after the two above. --rally-europe: the same for a
TOY_RALLY_EUROPE=1 build and South Park Rally PAL (docs/cdda-south-park-lock.md).
(tests/test_stage_hook_putback.py --build is run separately.)"""
import argparse
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from test_stage_hook_putback import symbols, functions, code, literal, calls, require  # noqa: E402

STAGE = 0x8CE00000
SPEC = [
    ('T7008D  50', 'V1.000', 'E', 1551232, 0xF9217D1D, '_kui_tv60_giga_wing_pal',
     [(0x01D400, 0xE43A, 0xE438), (0x01D402, 0xE33A, 0xE338)]),
    ('T-45006D50', 'V1.002', 'E', 2092772, 0x1679BBC1, '_kui_tv60_monaco_online_pal',
     [(0x0BED7E, 0x8832, 0x88FF), (0x0FCE5A, 0x8B51, 0x0009), (0x0F61E6, 0x8B02, 0x0009)]),
]
SPEED_DEVILS = [
    ('T17702D 50', 'V1.004', 'E', 3565030, 0x18EB83DA, '_kui_tv60_speed_devils_pal',
     [(0x06DF7E, 0x6430, 0xE401)]),
]
RALLY = [
    ('T-8112D-50', 'V1.001', 'E', 1184772, 0x5577BBF5, '_kui_tv60_south_park_rally_pal',
     [(0x09EBE0, 0xE002, 0xE001)]),
]
ROGUE = [
    ('T45002D-05', 'V1.001', 'E', 3215524, 0xCDA7D79C, '_kui_tv60_rogue_spear_pal',
     [(0x202380, 0xE072, 0xE030), (0x2023BE, 0xE472, 0xE430)]),
]
PROFILE = 44  # sizeof(struct kui_game_vga_profile) on SH-4


def cstring(image, address):
    at = address - STAGE
    return image[at:image.index(b'\0', at)].decode()


def loads(body):
    """The literal each pc-relative load in body annotates (value, symbol)."""
    return [literal(c) for _, op, _, c in code(body) if op in ('mov.l', 'mov.w') and c]


def checked_wrapper(body):
    """An outlined catalog apply (docs/cdda-speed-devils-5b-spec.md: with two
    catalogs sharing it, GCC keeps one copy): it checks the profile's CRC,
    SHA and span count, passes no SHA and calls the VGA apply."""
    insns = code(body)
    return (all(any(op == 'mov.l' and a.startswith(f'@({o},r4)') for _, op, a, _ in insns)
                for o in (16, 28, 40)) and
            any(op == 'mov' and a == '#0,r7' for _, op, a, _ in insns) and
            any(c[2].startswith('_kui_game_vga_apply_profile') for c in calls(body)))


def apply_calls(funcs, body):
    """Each call in body to the VGA apply, directly or through a checked wrapper:
    (index, op, target, wrapped)."""
    out = []
    for index, op, target in calls(body):
        if target.startswith('_kui_game_vga_apply_profile'):
            out.append((index, op, target, False))
        elif target in funcs and checked_wrapper(funcs[target]):
            out.append((index, op, target, True))
    return out


def catalog_apply(funcs, raw, profile, boot_crc, what):
    """After the load of profile in the function raw: an apply that checks the
    profile's CRC, SHA and span count, passes no SHA and passes boot_crc."""
    body = code(raw)
    after = [i for i, (_, op, _, c) in enumerate(body) if c and literal(c)[0] == profile][0]
    applies = [c for c in apply_calls(funcs, raw) if c[0] >= after]
    require(applies, f'no {what} apply after its profile load')
    # Up to this apply's call and its delay slot, not into the next block.
    tail = body[after:applies[0][0] + 2]
    if not applies[0][3]:
        for offset, field in ((16, 'crc'), (28, 'sha256'), (40, 'span_count')):
            require(any(op == 'mov.l' and args_.startswith(f'@({offset},r4)') for _, op, args_, _ in tail),
                    f'{what} apply does not check the profile {field}')
        require(any(op == 'mov' and args_ == '#0,r7' for _, op, args_, _ in tail), f'{what} apply passes a SHA')
    require(boot_crc in [v for v, _ in loads(tail)], f'{what} apply does not pass boot_crc')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('--stage', type=Path)
    parser.add_argument('--module', type=Path)
    parser.add_argument('--tools', default='sh-elf-')
    parser.add_argument('--speed-devils', action='store_true')
    parser.add_argument('--rally-europe', action='store_true')
    parser.add_argument('--rogue-spear', action='store_true')
    args = parser.parse_args()
    spec = SPEC + (SPEED_DEVILS if args.speed_devils else []) + (RALLY if args.rally_europe else [])
    spec += ROGUE if args.rogue_spear else []
    if args.build and not args.stage and not args.module:
        build = args.build
        config = (build / 'toy-suite-config').read_text().split()
        require('TOY_TV60=1' in config, 'not a TOY_TV60=1 build')
        require(('TOY_SPEED_DEVILS_FIT=1' in config) == args.speed_devils,
                'TOY_SPEED_DEVILS_FIT=1 build without --speed-devils, or --speed-devils without it')
        require(('TOY_RALLY_EUROPE=1' in config) == args.rally_europe,
                'TOY_RALLY_EUROPE=1 build without --rally-europe, or --rally-europe without it')
        require(('TOY_ROGUE_SPEAR_TV60=1' in config) == args.rogue_spear,
                'TOY_ROGUE_SPEAR_TV60=1 build without --rogue-spear, or --rogue-spear without it')
        module = (build / 'retail-toy-test-105.kui').read_bytes()
    elif args.stage and args.module and not args.build:
        build = args.stage
        module = args.module.read_bytes()
    else:
        parser.error('give --build, or --stage with --module')
    elf = build / 'stage.elf'
    table = symbols(args.tools + 'nm', elf)
    image = (build / 'stage.bin').read_bytes()
    require(module.find(image) >= 0, 'stage.bin is not in the packaged module')

    profiles, psize, _ = table['_kui_game_tv60_profiles']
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

    dis = subprocess.run([args.tools + 'objdump', '-d', str(elf)], check=True,
                         capture_output=True, text=True).stdout
    funcs = functions(dis)
    tv = table['_native_tv60_profile'][0]
    vga = table['_native_vga_profile'][0]

    handoff = funcs['_kui_native_vga_handoff']
    seen = [v for v, _ in loads(handoff)]
    require(vga in seen and tv in seen and seen.index(vga) < seen.index(tv),
            'handoff does not test the VGA profile, then the TV profile')
    # docs/cdda-speed-devils-5b-spec.md: a TOY_MEMORY_FIT=1 build adds one;
    # docs/freestyle-low-keep-spec.md: the low-area keep list adds one;
    # docs/cdda-stream-ports-spec.md: the port-split list adds one.
    expected = (2 + ('_native_memory_fit_profile' in table) + ('_native_low_keep_profile' in table) +
                ('_native_port_split_profile' in table))
    applies = apply_calls(funcs, handoff)
    require(len(applies) == expected, f'handoff has {len(applies)} apply calls')
    catalog_apply(funcs, handoff, tv, table['_boot_crc'][0], 'TV')

    main_body = funcs['_kui_retail_stage_main']
    values = [v for v, _ in loads(main_body)]
    for need, what in ((0xA021A000, 'region address'), (0xFF80002C, 'PCTRA'), (tv, 'TV profile')):
        require(need in values, f'stage main does not load the {what}')
    # PDTRA (FF800030) is PCTRA's next word: a literal, or a post-increment
    # long read of PCTRA followed by a word read through the same register.
    body = code(main_body)
    pdtra = 0xFF800030 in values
    for i, (_, op, a, c) in enumerate(body):
        if c and literal(c)[0] == 0xFF80002C:
            reg = a.rsplit(',', 1)[-1]
            nxt = [(o, x) for _, o, x, _ in body[i + 1:i + 4]]
            pdtra = pdtra or (('mov.l', f'@{reg}+,' ) in [(o, x[:len(reg) + 3]) for o, x in nxt] and
                              any(o == 'mov.w' and x.startswith(f'@{reg},') for o, x in nxt))
    require(pdtra, 'stage main does not read PDTRA')

    end = table['__retail_stage_bss_end'][0]
    require(end < 0x8CF00000, f'stage memory ends at {end:08x}')
    print(f'PASS TV catalog linked: {len(spec)} entries, {sum(len(e[6]) for e in spec)} edits, handoff order, identify loads, stage end {end:08X}')


if __name__ == '__main__':
    main()
