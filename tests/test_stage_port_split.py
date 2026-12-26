#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-stream-ports-spec.md, check 6.3: the port-split list in a
linked CD music reader. Linked checks, not console runs.

usage: test_stage_port_split.py --build DIR [--tools PREFIX]

DIR is a TOY_PORT_SPLIT=1 CD music build (toy-suite-config, stage.elf,
stage.bin and retail-toy-test-105.kui in DIR). Checks: the switch is in the
build's toy-suite-config; the linked list has 9 profiles and 33 edits with
TOY_R3_ROWS=1, 8 and 31 with TOY_DIRECT_TAIL=1 alone, and 7 and 30 with neither, one
more of each with TOY_STUNT_GP=1, one and two more with TOY_FIRE_PRO=1, with the spec's section 3 values and no proof fields; both line texts are in the
stage; the stage main runs the program's CRC, the leftover clear, then the
VGA, TV, memory-fit, low-keep and port-split identifies; the handoff tests
the five profiles in that order and has 5 apply calls, the port-split one
with the loaded program's address, its size and the boot CRC; only the main
and the handoff use the port-split profile; the packaged module carries the
linked stage once; the stage's memory ends below 8CF00000 (printed)."""
import argparse
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
sys.path.insert(0, str(ROOT / 'tools'))
from test_stage_hook_putback import symbols, functions, code, calls, literal, require  # noqa: E402
from test_stage_tv60 import STAGE, PROFILE, cstring, loads, apply_calls, catalog_apply  # noqa: E402
from runtime_package import verify  # noqa: E402
from test_startup_fixes_readers import crc_before  # noqa: E402

EXEC_ADDRESS = 0x8C010000  # KUI_RETAIL_EXEC_ADDRESS
# Section 3, written apart from the catalog: identity, the call's first edit
# and, in a Bangai-O row, its three more.
ROWS = [
    ('T41202M', 'V1.005', 'J', 1492928, 0x95B30DF7, '_kui_port_split_boku_no_tennis_jp', 0x003EA2, ()),
    ('T44903D 50', 'V1.002', 'E', 1135424, 0x08724EB5, '_kui_port_split_coaster_works_pal', 0x010BC6, ()),
    ('T15128N', 'V1.002', 'U', 1028672, 0xDD2A8B75, '_kui_port_split_coaster_works_us', 0x01066A, ()),
    ('T41201M', 'V1.003', 'J', 2162400, 0x9CAE595A, '_kui_port_split_jet_coaster_dream_2_jp', 0x016862, ()),
    ('T38702M', 'V1.003', 'J', 559616, 0x971D106C, '_kui_port_split_bangaioh_jp', 0x04055C,
     (0x040652, 0x0406D4, 0x04081C)),
    ('T7011D  50', 'V1.001', 'E', 564160, 0xC987EA8C, '_kui_port_split_bangai_o_pal', 0x0415F0,
     (0x0416E6, 0x041768, 0x0418B0)),
    ('T40217N', 'V1.001', 'U', 564160, 0x9AFC1E31, '_kui_port_split_bangai_o_us', 0x041430,
     (0x041526, 0x0415A8, 0x0416F0)),
    ('T2204M', 'V1.004', 'J', 1650382, 0x0C19FAEA, '_kui_port_split_marionette_handler_2_jp', 0x038684, ()),
    ('T40208N', 'V1.001', 'U', 535880, 0xFF1143D5, '_kui_port_split_magforce_us', 0x03875E, ()),
    ('T22904D 50', 'V1.001', 'E', 2290668, 0x350C57B6, '_kui_port_split_stunt_gp_eu', 0x050538, ()),
    ('T18805M', 'V1.002', 'J', 1653248, 0xBA71A856, '_kui_port_split_fire_pro_d_jp', 0x031BBC, ()),
]
CALL = [(0, 0xE540, 0xE53E), (2, 0xE600, 0xE602), (6, 0x6463, 0xE400)]
VOICES = [(0xE31D, 0xE31C), (0x721D, 0x721C), (0xE01D, 0xE01C)]
LINES = (b'CD MUSIC PORTS: \0', b'CD MUSIC PORTS: NOT APPLIED - \0')


def edits_of(first, voices):
    return ([(first + at, old, new) for at, old, new in CALL] +
            [(at, old, new) for at, (old, new) in zip(voices, VOICES)])


def first(body, value):
    hits = [i for i, (_, op, _, c) in enumerate(body) if op in ('mov.l', 'mov.w') and c and literal(c)[0] == value]
    return hits[0] if hits else None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--tools', default='sh-elf-')
    args = parser.parse_args()
    build = args.build
    config = (build / 'toy-suite-config').read_text().split()
    require('TOY_PORT_SPLIT=1' in config, 'not a TOY_PORT_SPLIT=1 build')
    # A+B R3 (docs/cdda-r3-merge-spec.md): Marionette Handler 2 J's row is in
    # direct-tail and R3-row builds; MagForce US's only in R3-row builds.
    r3 = 'TOY_R3_ROWS=1' in config
    # docs/cdda-stunt-gp-study.md 6.2: Stunt GP's row has a switch of its own.
    gp = 'TOY_STUNT_GP=1' in config
    # docs/cdda-fire-pro-wrestling-d.md: Fire Pro Wrestling D's row too.
    fp = 'TOY_FIRE_PRO=1' in config
    rows = [r for r in ROWS if (r[0] != 'T2204M' or r3 or 'TOY_DIRECT_TAIL=1' in config) and
            (r[0] != 'T40208N' or r3) and (r[0] != 'T22904D 50' or gp) and (r[0] != 'T18805M' or fp)]
    elf = build / 'stage.elf'
    table = symbols(args.tools + 'nm', elf)
    image = (build / 'stage.bin').read_bytes()
    blob = (build / 'retail-toy-test-105.kui').read_bytes()
    verify(blob)
    require(blob.count(image) == 1, 'the packaged module does not carry the linked stage once')

    profiles, psize, _ = table['_kui_game_port_split_profiles']
    require(psize == PROFILE * len(rows), f'profile table is {psize} bytes, not {PROFILE * len(rows)}')
    total = 0
    for i, (product, version, area, size, crc, edits_name, first_edit, voices) in enumerate(rows):
        at = profiles + i * PROFILE - STAGE
        (p_product, p_version, p_area, p_bytes, p_crc, p_edits, p_count,
         p_sha, p_adler, p_spans, p_span_count) = struct.unpack_from('<IIBxxxIIIIIIII', image, at)
        require(cstring(image, p_product) == product and cstring(image, p_version) == version,
                f'profile {i} identity')
        require(chr(p_area) == area and p_bytes == size and p_crc == crc, f'profile {i} size/CRC')
        require(p_sha == 0 and p_adler == 0 and p_spans == 0 and p_span_count == 0, f'profile {i} proofs')
        if product == 'T2204M':
            edits = [(first_edit, 0xE600, 0xE602)]
        elif product == 'T22904D 50':
            edits = [(first_edit, 0xE540, 0xE53E)]
        elif product == 'T18805M':
            edits = [(first_edit, 0xE600, 0xE602), (0x031BC2, 0xE428, 0xE426)]
        elif product == 'T40208N':
            edits = [(first_edit, 0xE320, 0xE31E), (0x038792, 0x8801, 0xC8FE)]
        else:
            edits = edits_of(first_edit, voices)
        eaddr, esize, _ = table[edits_name]
        require(p_edits == eaddr and p_count == len(edits) and esize == 8 * len(edits), f'profile {i} edits')
        got = [struct.unpack_from('<IHH', image, eaddr - STAGE + 8 * k) for k in range(len(edits))]
        require(got == edits, f'profile {i} edit values {got}')
        total += len(edits)
    want = {9: 33, 8: 31, 7: 30}[len(rows) - gp - fp] + gp + 2 * fp
    require(total == want, f'{total} edits, expected {want}')
    for text in LINES:
        require(text in image, f'line text {text!r} is not in the stage')

    dis = subprocess.run([args.tools + 'objdump', '-d', str(elf)], check=True,
                         capture_output=True, text=True).stdout
    funcs = functions(dis)
    port = table['_native_port_split_profile'][0]
    order = [table[n][0] for n in ('_native_vga_profile', '_native_tv60_profile',
                                   '_native_memory_fit_profile', '_native_low_keep_profile')] + [port]

    handoff = funcs['_kui_native_vga_handoff']
    seen = [v for v, _ in loads(handoff)]
    require(all(p in seen for p in order) and [seen.index(p) for p in order] == sorted(seen.index(p) for p in order),
            'handoff does not test VGA, TV, memory fit, low keep and port split in that order')
    applies = apply_calls(funcs, handoff)
    require(len(applies) == 5, f'handoff has {len(applies)} apply calls, not 5')
    boot_crc = table['_boot_crc'][0]
    catalog_apply(funcs, handoff, port, boot_crc, 'port-split')
    # The port-split apply: the program's size is passed, and the address it
    # writes is the loaded program's (the shared apply's propagated constant).
    body = code(handoff)
    after = first(body, port)
    call = [c for c in applies if c[0] >= after][0]
    require(table['_exec_bytes'][0] in [v for v, _ in loads(body[after:call[0] + 2])],
            'port-split apply does not pass the program size')
    target = call[2]
    if call[3]:
        inner = [t for _, _, t in calls(funcs[target]) if t.startswith('_kui_game_vga_apply_profile')]
        require(len(inner) == 1, f'{target} does not call the VGA apply once')
        target = inner[0]
    require(EXEC_ADDRESS in [v for v, _ in loads(funcs[target])],
            f'{target} does not write at the loaded program ({EXEC_ADDRESS:08X})')

    main_body = funcs['_kui_retail_stage_main']
    body = code(main_body)
    leaf = first(body, table['_kui_stage_leftover_clear'][0])
    crc_call = [i for i in [crc_before(main_body, boot_crc, leaf)] if i is not None]
    marks = [first(body, p) for p in order]
    list_load = first(body, profiles)
    require(crc_call and leaf is not None and None not in marks and list_load is not None,
            'the CRC call, the leaf, an identify or the list is not in the stage main')
    require(crc_call[-1] < leaf < marks[0] and marks == sorted(marks) and marks[-2] < list_load,
            f'stage main order is not CRC, clear, VGA, TV, memory fit, low keep, port split: '
            f'{crc_call, leaf, marks, list_load}')
    others = [n for n, f in funcs.items() if n not in ('_kui_native_vga_handoff', '_kui_retail_stage_main')
              and port in [v for v, _ in loads(f)]]
    require(not others, f'port-split profile also used by {others}')

    end = table['__retail_stage_bss_end'][0]
    require(end < 0x8CF00000, f'stage memory ends at {end:08x}')
    print(f'PASS port-split list linked: {len(rows)} profiles, {total} edits, both line texts, main order '
          f'{crc_call[-1]}<{leaf}<{"<".join(map(str, marks))} (list {list_load}), handoff {len(applies)} applies '
          f'(port split: boot CRC, size, address {EXEC_ADDRESS:08X} in {target}), stage end {end:08X}')


if __name__ == '__main__':
    main()
