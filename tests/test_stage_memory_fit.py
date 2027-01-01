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
    switch: str             # =1 (or the value it names) in the build's record exactly when the option is given
    rows: list              # as in SPEC; a row of a program SPEC holds takes that row's place
    lines: tuple = ()       # further texts in the stage
    extension: int = 0      # bits in the entry's extension word (KUIXRL02, version 1)
    says: str = ''          # for the PASS line
    asks: tuple = ()        # stage functions that also read which row was found
    instead: tuple = ()     # options whose rows its own rows stand in for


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
    Option('--space-race-us', 'TOY_SPACE_RACE_US_FIT', [
        ('T15116N', 'V1.000', 'U', 2225388, 0xD530F1A4, '_kui_memory_fit_space_race_us',
         [(0x068DD4, 0x8800, 0x17C0), (0x068DD6, 0xFFFF, 0xFFFB)]),
    ], says="Space Race (US)'s row"),
    # Reader Y, docs/cdda-yamazaki-study.md 7.2: Yamazaki (J).
    Option('--yamazaki', 'TOY_YAMAZAKI_FIT', [
        ('HDR-0050', 'V1.005', 'J', 911140, 0xD6A1CBD6, '_kui_memory_fit_yamazaki_jp',
         [(0x002182, 0x0040, 0x003C)]),
    ], says="Yamazaki's row"),
    # --plasma-e
    # Reader M's fourth disc, docs/cdda-nine-mb-programs-study.md 7.2: Plasma
    # Sword (E). Its switch needs TOY_SG2=1, so it goes with --sg2.
    Option('--plasma-e', 'TOY_PLASMA_E', [
        ('T7005D  50', 'V1.001', 'E', 9518936, 0xF28415D1, '_kui_memory_fit_plasma_pal',
         [(0x7F6FA0, 0x7000, 0x5000), (0x7F6FA2, 0x0017, 0x0016), (0x85368C, 0x0900, 0x3F40),
          (0x85368E, 0x0900, 0x8C92), (0x8536AC, 0x06B4, 0x368C), (0x8536AE, 0x8C0A, 0x8C86)]),
    ], says="Plasma Sword (E)'s row"),
    # docs/cdda-sg2-logo-memory.md: the same four rows with a smaller drawing
    # list. Its switch needs the other two.
    Option('--sg2-room', 'TOY_SG2_ROOM', [
        ('6107181', 'V1.000', 'J', 9513816, 0x780DCABA, '_kui_memory_fit_sg2_trial_jp',
         [(0x7F68DC, 0x7000, 0x3000), (0x7F68DE, 0x0017, 0x0016), (0x852DAC, 0x0900, 0x2B40),
          (0x852DAE, 0x0900, 0x8C92), (0x852DCC, 0x0594, 0x2DAC), (0x852DCE, 0x8C0A, 0x8C86)]),
        ('T1204M', 'V1.002', 'J', 9514072, 0x3235BBF6, '_kui_memory_fit_sg2_jp',
         [(0x7F68DC, 0x7000, 0x3000), (0x7F68DE, 0x0017, 0x0016), (0x852D8C, 0x0900, 0x2C40),
          (0x852D8E, 0x0900, 0x8C92), (0x852DAC, 0x05D4, 0x2D8C), (0x852DAE, 0x8C0A, 0x8C86)]),
        ('T1207N', 'V1.001', 'U', 9514104, 0x0B9BD71C, '_kui_memory_fit_plasma_us',
         [(0x7F68BC, 0x7000, 0x3000), (0x7F68BE, 0x0017, 0x0016), (0x852D6C, 0x0900, 0x2C60),
          (0x852D6E, 0x0900, 0x8C92), (0x852D8C, 0x06B4, 0x2D6C), (0x852D8E, 0x8C0A, 0x8C86)]),
        ('T7005D  50', 'V1.001', 'E', 9518936, 0xF28415D1, '_kui_memory_fit_plasma_pal',
         [(0x7F6FA0, 0x7000, 0x3000), (0x7F6FA2, 0x0017, 0x0016), (0x85368C, 0x0900, 0x3F40),
          (0x85368E, 0x0900, 0x8C92), (0x8536AC, 0x06B4, 0x368C), (0x8536AE, 0x8C0A, 0x8C86)]),
    ], says="the drawing list two steps smaller", instead=('--sg2', '--plasma-e')),
    # Reader sm, docs/cdda-sound-memory-games-study.md 8.3: the read routine
    # of five programs (one of them on two discs).
    Option('--sound-rows', 'TOY_SOUND_ROWS', [
        ('T-9702D-50', 'V1.009', 'E', 1888290, 0x55E9B520, '_kui_memory_fit_hydro_thunder_v1009',
         [(0x089126, 0xD324, 0x6D63), (0x089128, 0x6163, 0x6853), (0x08912A, 0x430B, 0x7B1F),
          (0x08912C, 0x6053, 0xE0E0), (0x08912E, 0x6D03, 0x2B09), (0x089130, 0x2DD8, 0x3D82),
          (0x089132, 0x8D05, 0x8900), (0x089134, 0x6053, 0x68D3), (0x089136, 0x6463, 0x60C3),
          (0x089138, 0x345C, 0x66B3), (0x08913A, 0x34D8, 0xD321), (0x08913C, 0xA001, 0xE501),
          (0x08913E, 0x6143, 0x430B), (0x089140, 0x6163, 0x049E), (0x089142, 0xD31E, 0x2008),
          (0x089144, 0x430B, 0x8B52), (0x089146, 0x0009, 0x64A3), (0x089148, 0x2DD8, 0xD365),
          (0x08914A, 0x8F0C, 0x6043), (0x08914C, 0x6803, 0x4008), (0x08914E, 0xD31C, 0x4011),
          (0x089150, 0x60C3, 0x8900), (0x089152, 0x66A3, 0xD31A), (0x089154, 0x6583, 0x65B3),
          (0x089158, 0x049E, 0x6683), (0x08915A, 0x2008, 0x3A8C), (0x08915C, 0x8955, 0x3D88),
          (0x08915E, 0x9419, 0x2DD8), (0x089160, 0xD518, 0x8BE6), (0x089162, 0xA045, 0xA052),
          (0x0891BC, 0xA4F4, 0x1E34), (0x0891BE, 0x8C09, 0x8C0A)]),
        ('T-9702N', 'V1.020', 'U', 1888290, 0x55E9B520, '_kui_memory_fit_hydro_thunder_v1009',
         [(0x089126, 0xD324, 0x6D63), (0x089128, 0x6163, 0x6853), (0x08912A, 0x430B, 0x7B1F),
          (0x08912C, 0x6053, 0xE0E0), (0x08912E, 0x6D03, 0x2B09), (0x089130, 0x2DD8, 0x3D82),
          (0x089132, 0x8D05, 0x8900), (0x089134, 0x6053, 0x68D3), (0x089136, 0x6463, 0x60C3),
          (0x089138, 0x345C, 0x66B3), (0x08913A, 0x34D8, 0xD321), (0x08913C, 0xA001, 0xE501),
          (0x08913E, 0x6143, 0x430B), (0x089140, 0x6163, 0x049E), (0x089142, 0xD31E, 0x2008),
          (0x089144, 0x430B, 0x8B52), (0x089146, 0x0009, 0x64A3), (0x089148, 0x2DD8, 0xD365),
          (0x08914A, 0x8F0C, 0x6043), (0x08914C, 0x6803, 0x4008), (0x08914E, 0xD31C, 0x4011),
          (0x089150, 0x60C3, 0x8900), (0x089152, 0x66A3, 0xD31A), (0x089154, 0x6583, 0x65B3),
          (0x089158, 0x049E, 0x6683), (0x08915A, 0x2008, 0x3A8C), (0x08915C, 0x8955, 0x3D88),
          (0x08915E, 0x9419, 0x2DD8), (0x089160, 0xD518, 0x8BE6), (0x089162, 0xA045, 0xA052),
          (0x0891BC, 0xA4F4, 0x1E34), (0x0891BE, 0x8C09, 0x8C0A)]),
        ('T40602N', 'V1.004', 'U', 3332420, 0x711A898A, '_kui_memory_fit_centipede_us',
         [(0x09CDB0, 0x52F2, 0x6EF3), (0x09CDB2, 0x6423, 0x7E3B), (0x09CDB4, 0x55F4, 0xE0E0),
          (0x09CDB6, 0xD72B, 0x2E09), (0x09CDB8, 0x470B, 0x58F4), (0x09CDBA, 0x0009, 0x51F2),
          (0x09CDBC, 0x035A, 0x3182), (0x09CDBE, 0x51F4, 0x8900), (0x09CDC0, 0x0317, 0x6813),
          (0x09CDC2, 0x011A, 0xD122), (0x09CDC4, 0x3218, 0x60F2), (0x09CDC6, 0x1F26, 0x4008),
          (0x09CDC8, 0x51F6, 0x041E), (0x09CDCA, 0x2118, 0xD127), (0x09CDCC, 0x890E, 0xE501),
          (0x09CDCE, 0x51F2, 0x410B), (0x09CDD0, 0x52F6, 0x66E3), (0x09CDD2, 0x3128, 0x2008),
          (0x09CDD4, 0x52F4, 0x8B2A), (0x09CDD6, 0x312C, 0x54F1), (0x09CDD8, 0x1F15, 0xD174),
          (0x09CDDA, 0x54F5, 0x6043), (0x09CDDC, 0x55F4, 0x4008), (0x09CDDE, 0xD321, 0x4011),
          (0x09CDE0, 0x430B, 0x8900), (0x09CDE2, 0x0009, 0xD120), (0x09CDE4, 0x025A, 0x65E3),
          (0x09CDE6, 0x1F23, 0x410B), (0x09CDE8, 0xA007, 0x6683), (0x09CDEA, 0x0009, 0x51F1),
          (0x09CDEC, 0x54F2, 0x318C), (0x09CDEE, 0x55F4, 0x1F11), (0x09CDF0, 0xD31C, 0x51F2),
          (0x09CDF2, 0x430B, 0x3188), (0x09CDF4, 0x0009, 0x1F12), (0x09CDF6, 0x025A, 0x2118),
          (0x09CDF8, 0x1F23, 0x8BDF), (0x09CDFA, 0x51F6, 0xA0BE), (0x09CDFC, 0x2118, 0x0009),
          (0x09CE64, 0x8D38, 0x2328)]),
        ('T22901N', 'V1.007', 'U', 815104, 0xF918AAE8, '_kui_memory_fit_roadsters_us',
         [(0x0537CA, 0xD310, 0xA021), (0x0537CC, 0x6163, 0x6E63), (0x053810, 0x0009, 0x6953),
          (0x053812, 0x0009, 0x7D1F), (0x053814, 0x0009, 0xE0E0), (0x053816, 0x0009, 0x2D09),
          (0x053818, 0x0009, 0x3E92), (0x05381A, 0x0009, 0x8900), (0x05381C, 0x0009, 0x69E3),
          (0x05381E, 0x0009, 0x60B3), (0x053820, 0x6163, 0x66D3), (0x053822, 0xD328, 0xD329),
          (0x053824, 0x430B, 0xE501), (0x053826, 0x0009, 0x430B), (0x053828, 0xD827, 0x04AE),
          (0x05382A, 0x2EE8, 0x2008), (0x05382C, 0x8F09, 0x8B26), (0x05382E, 0x6903, 0x64C3),
          (0x053830, 0x60B3, 0xD327), (0x053832, 0x6593, 0x6043), (0x053834, 0x66C3, 0x4008),
          (0x053836, 0x480B, 0x4011), (0x053838, 0x04AE, 0x8900), (0x05383A, 0x2008, 0xD322),
          (0x05383C, 0x8929, 0x65D3), (0x05383E, 0xA01D, 0x430B), (0x053840, 0x0009, 0x6693),
          (0x053842, 0xD322, 0x3C9C), (0x053844, 0xE500, 0x3E98), (0x053846, 0x66E3, 0x2EE8),
          (0x053848, 0x430B, 0x8BE6), (0x05384A, 0x64F2, 0xA022), (0x05384C, 0x79FF, 0x0009),
          (0x0538C4, 0x83B8, 0xAF86)]),
        ('T22901D 50', 'V1.010', 'E', 840576, 0x702D56A6, '_kui_memory_fit_roadsters_pal',
         [(0x056FEA, 0xD310, 0xA021), (0x056FEC, 0x6163, 0x6E63), (0x057030, 0x0009, 0x6953),
          (0x057032, 0x0009, 0x7D1F), (0x057034, 0x0009, 0xE0E0), (0x057036, 0x0009, 0x2D09),
          (0x057038, 0x0009, 0x3E92), (0x05703A, 0x0009, 0x8900), (0x05703C, 0x0009, 0x69E3),
          (0x05703E, 0x0009, 0x60B3), (0x057040, 0x6163, 0x66D3), (0x057042, 0xD328, 0xD329),
          (0x057044, 0x430B, 0xE501), (0x057046, 0x0009, 0x430B), (0x057048, 0xD827, 0x04AE),
          (0x05704A, 0x2EE8, 0x2008), (0x05704C, 0x8F09, 0x8B26), (0x05704E, 0x6903, 0x64C3),
          (0x057050, 0x60B3, 0xD327), (0x057052, 0x6593, 0x6043), (0x057054, 0x66C3, 0x4008),
          (0x057056, 0x480B, 0x4011), (0x057058, 0x04AE, 0x8900), (0x05705A, 0x2008, 0xD322),
          (0x05705C, 0x8929, 0x65D3), (0x05705E, 0xA01D, 0x430B), (0x057060, 0x0009, 0x6693),
          (0x057062, 0xD322, 0x3C9C), (0x057064, 0xE500, 0x3E98), (0x057066, 0x66E3, 0x2EE8),
          (0x057068, 0x430B, 0x8BE6), (0x05706A, 0x64F2, 0xA022), (0x05706C, 0x79FF, 0x0009),
          (0x0570E4, 0xC8F8, 0xF516)]),
        ('T-9702N', 'V1.002', 'U', 1922582, 0x0BD36DCB, '_kui_memory_fit_hydro_thunder_v1002',
         [(0x0AA358, 0xD214, 0x6D63), (0x0AA35A, 0x6163, 0x6943), (0x0AA35C, 0x420B, 0x7B1F),
          (0x0AA35E, 0x6043, 0xE0E0), (0x0AA360, 0x6D03, 0x2B09), (0x0AA362, 0x2DD8, 0x3D92),
          (0x0AA364, 0x8D05, 0x8900), (0x0AA366, 0x6043, 0x69D3), (0x0AA368, 0x6563, 0x66B3),
          (0x0AA36A, 0x354C, 0xD312), (0x0AA36C, 0x35D8, 0xE501), (0x0AA36E, 0xA001, 0x430B),
          (0x0AA370, 0x6153, 0x64A3), (0x0AA372, 0x6163, 0x2008), (0x0AA374, 0xD30E, 0x8B43),
          (0x0AA376, 0x430B, 0xD335), (0x0AA378, 0x0009, 0x64C3), (0x0AA37A, 0xD80E, 0x65B3),
          (0x0AA37C, 0x2DD8, 0x430B), (0x0AA37E, 0x8F1F, 0x6693), (0x0AA380, 0x6903, 0x3C9C),
          (0x0AA382, 0x6593, 0x3D98), (0x0AA384, 0x66C3, 0x2DD8), (0x0AA386, 0x480B, 0x8BEC),
          (0x0AA388, 0x64A3, 0xA048), (0x0AA38A, 0x2008, 0x0009)]),
    ], says="the sound-memory games' rows"),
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
    # --quake3
    # Reader q3, docs/pack-quake3-cdda-spec.md 7.2 (R1, R2): Quake III Arena (US), QUAKE3/Q3_USA.BIN.
    Option('--quake3', 'TOY_QUAKE3', [
        ('MK-51061', 'V0.800', 'U', 1316164, 0x21B6B077, '_kui_memory_fit_quake3_us',
         [(0x13DA94, 0xB460, 0x2460), (0x13DA96, 0x8C54, 0x8C59), (0x040816, 0xE010, 0xE00E),
          (0x109CB6, 0x9394, 0xA0CF)]),
    ], lines=(b'HEAP START NOT MOVED\0',), says="Quake III's row", asks=('_kui_retail_stage_relay',)),
    # --mk-gold
    # docs/cdda-mk-gold-study.md: Mortal Kombat Gold (US, both versions).
    Option('--mk-gold', 'TOY_MK_GOLD', [
        ('T-9701N', 'V1.006', 'U', 6326337, 0x8FFA4F89, '_kui_memory_fit_mortal_kombat_gold_v1006',
         [(0x051064, 0xD341, 0x6A63), (0x051066, 0x6463, 0xDD3B), (0x051068, 0x430B, 0x4908),
          (0x05106A, 0x6573, 0x6873), (0x05106C, 0x025A, 0x7B1F), (0x05106E, 0x0277, 0xE0E0),
          (0x051070, 0x6A63, 0x2B09), (0x051072, 0x011A, 0x3A82), (0x051074, 0x3A18, 0x8900),
          (0x051076, 0x2AA8, 0x68A3), (0x051078, 0x8D04, 0x6093), (0x05107A, 0x6573, 0x66B3),
          (0x05107C, 0x36A8, 0xD33C), (0x05107E, 0x6463, 0xE501), (0x051080, 0xA001, 0x430B),
          (0x051082, 0x347C, 0x04DE), (0x051084, 0x6463, 0x2008), (0x051086, 0x430B, 0x8B3B),
          (0x051088, 0x2AA8, 0x64C3), (0x05108A, 0x8F19, 0xD33C), (0x05108C, 0x085A, 0x6043),
          (0x05108E, 0xD138, 0x4008), (0x051090, 0xD030, 0x4011), (0x051092, 0x4908, 0x8900),
          (0x051094, 0x6583, 0xD335), (0x051096, 0x66C3, 0x65B3), (0x051098, 0x410B, 0x430B),
          (0x05109A, 0x049E, 0x6683), (0x05109C, 0x6103, 0x3C8C), (0x05109E, 0x2118, 0x3A88),
          (0x0510A0, 0x8D46, 0x2AA8), (0x0510A2, 0xE001, 0x8BE6), (0x0510A4, 0xA02C, 0xA043),
          (0x05116C, 0x8D08, 0x46DA)]),
        ('T-9701N', 'V1.001', 'U', 6290273, 0x556A02EF, '_kui_memory_fit_mortal_kombat_gold_v1001',
         [(0x050104, 0xD341, 0x6A63), (0x050106, 0x6463, 0xDD3B), (0x050108, 0x430B, 0x4908),
          (0x05010A, 0x6573, 0x6873), (0x05010C, 0x025A, 0x7B1F), (0x05010E, 0x0277, 0xE0E0),
          (0x050110, 0x6A63, 0x2B09), (0x050112, 0x011A, 0x3A82), (0x050114, 0x3A18, 0x8900),
          (0x050116, 0x2AA8, 0x68A3), (0x050118, 0x8D04, 0x6093), (0x05011A, 0x6573, 0x66B3),
          (0x05011C, 0x36A8, 0xD33C), (0x05011E, 0x6463, 0xE501), (0x050120, 0xA001, 0x430B),
          (0x050122, 0x347C, 0x04DE), (0x050124, 0x6463, 0x2008), (0x050126, 0x430B, 0x8B3B),
          (0x050128, 0x2AA8, 0xD33C), (0x05012A, 0x8F19, 0x64C3), (0x05012C, 0x085A, 0x65B3),
          (0x05012E, 0xD138, 0x430B), (0x050130, 0xD030, 0x6683), (0x050132, 0x4908, 0x3C8C),
          (0x050134, 0x6583, 0x3A88), (0x050136, 0x66C3, 0x2AA8), (0x050138, 0x410B, 0x8BEB),
          (0x05013A, 0x049E, 0xA048), (0x05013C, 0x6103, 0x0009)]),
    ], says="Mortal Kombat Gold's rows"),
    # --ggx
    # docs/cdda-unknown-sound-driver-study.md 5.2: Guilty Gear X (J).
    Option('--ggx', 'TOY_GGX', [
        ('T-2402M', 'V2.000', 'J', 1480640, 0x8E04D305, '_kui_memory_fit_guilty_gear_x_jp',
         [(0x000318, 0xC000, 0x9000), (0x00031A, 0x0CF9, 0x0CFB), (0x063C48, 0x2FE6, 0x2FE6),
          (0x063C4A, 0x2FD6, 0x4F22), (0x063C4C, 0x4F22, 0xD030), (0x063C4E, 0x9054, 0x4408),
          (0x063C50, 0x3F0C, 0x044E), (0x063C52, 0x9053, 0x2448), (0x063C54, 0x65F3, 0x8917),
          (0x063C56, 0xD32F, 0x9E1A), (0x063C58, 0xD22D, 0x4E28), (0x063C5A, 0x430B, 0x50E2),
          (0x063C5C, 0x61F3, 0x2008), (0x063C5E, 0x6E43, 0x8B12), (0x063C60, 0x4E08, 0xD32E),
          (0x063C62, 0x3E5C, 0x65E3), (0x063C64, 0x63E2, 0x430B), (0x063C66, 0x2338, 0x7520),
          (0x063C68, 0x890E, 0x2008), (0x063C6A, 0xDD2B, 0x8B04), (0x063C6C, 0xD32B, 0xD32C),
          (0x063C6E, 0x65D3, 0x64E3), (0x063C70, 0x430B, 0x7420), (0x063C72, 0x64E2, 0x430B),
          (0x063C74, 0x6403, 0xE507), (0x063C76, 0x2448, 0x2F06), (0x063C78, 0x8B04, 0xD305),
          (0x063C7A, 0xD329, 0x64E3), (0x063C7C, 0xE507, 0xE517), (0x063C7E, 0x430B, 0x430B),
          (0x063C80, 0x64D3, 0x4528), (0x063C82, 0x6403, 0xA001), (0x063C84, 0x6043, 0x60F6),
          (0x063C86, 0x0009, 0xE000), (0x063C88, 0x9138, 0x4F26), (0x063C8A, 0x3F1C, 0x000B),
          (0x063C8C, 0x4F26, 0x6EF6), (0x063C8E, 0x6DF6, 0x0C19), (0x063C90, 0x000B, 0x5F10),
          (0x063C92, 0x6EF6, 0x8C02), (0x06423E, 0x2008, 0xD302), (0x064240, 0x8D05, 0xD402),
          (0x064242, 0x6403, 0xD503), (0x064244, 0x6543, 0x432B), (0x064246, 0xD233, 0x4F26),
          (0x064248, 0xD431, 0x02D0), (0x06424A, 0x422B, 0x8C09), (0x06424C, 0x4F26, 0x3E02),
          (0x06424E, 0x4F26, 0x4B00), (0x064250, 0x000B, 0xB300), (0x064252, 0x0009, 0xA080),
          (0x07ADAA, 0x2520, 0x0009), (0x07ADBE, 0x2262, 0x0009)]),
    ], says="Guilty Gear X's row"),
    # --ggs
    # Section 6 of the same file: its sample disc. The switch is the same one, at 2.
    Option('--ggs', 'TOY_GGX=2', [
        ('6107937', 'V1.001', 'J', 1419392, 0x3D6E0E02, '_kui_memory_fit_guilty_gear_x_sample_jp',
         [(0x000310, 0xC000, 0xF000), (0x000312, 0x0CF9, 0x0CFB), (0x05CE0A, 0x60D3, 0xDE32),
          (0x05CE0C, 0x0009, 0x60D3), (0x05CE0E, 0x8817, 0x8817), (0x05CE10, 0x8B02, 0x8907),
          (0x05CE12, 0xDE30, 0xDE31), (0x05CE14, 0xA00A, 0x881B), (0x05CE16, 0x0009, 0x8B04),
          (0x05CE18, 0xD42F, 0xDE32), (0x05CE1A, 0x60D3, 0x50E2), (0x05CE1C, 0x0009, 0x2008),
          (0x05CE1E, 0x8818, 0x8B19), (0x05CE20, 0x8B01, 0x7E20), (0x05CE22, 0xA003, 0x64D3),
          (0x05CE24, 0x6E43, 0x4408), (0x05CE26, 0x881B, 0x34FC), (0x05CE28, 0x8B00, 0x65E3),
          (0x05CE2A, 0x6E43, 0xD22C), (0x05CE2C, 0x64D3, 0x420B), (0x05CE2E, 0x63F3, 0x6442),
          (0x05CE30, 0xD22A, 0xD32B), (0x05CE32, 0x4408, 0xE507), (0x05CE34, 0x65E3, 0x430B),
          (0x05CE36, 0x343C, 0x64E3), (0x05CE38, 0x420B, 0x60D3), (0x05CE3A, 0x6442, 0x881B),
          (0x05CE3C, 0xD328, 0x8B0A), (0x05CE3E, 0xE507, 0xD429), (0x05CE40, 0x430B, 0xE517),
          (0x05CE42, 0x64E3, 0xD302), (0x05CE44, 0x2008, 0x430B), (0x05CE46, 0x8D05, 0x4528),
          (0x05CE48, 0x6403, 0xA004), (0x05CE4A, 0x6543, 0x0009), (0x05CE4C, 0xD326, 0x4BCC),
          (0x05CE4E, 0xD425, 0x8C02), (0x05CE50, 0x430B, 0x0009), (0x05CE52, 0x0009, 0x0009),
          (0x05CEE4, 0x2A58, 0x0000), (0x05CEE6, 0x8C09, 0x0C19), (0x05D402, 0x2008, 0xD302),
          (0x05D404, 0x8D05, 0xD402), (0x05D406, 0x6403, 0xD503), (0x05D408, 0x6543, 0x432B),
          (0x05D40A, 0xD225, 0x4F26), (0x05D40C, 0xD423, 0xFF30), (0x05D40E, 0x422B, 0x8C07),
          (0x05D410, 0x4F26, 0x3E02), (0x05D412, 0x4F26, 0x4B00), (0x05D414, 0x000B, 0xB300),
          (0x05D416, 0x0009, 0xA080), (0x06AA0A, 0x2520, 0x0009), (0x06AA1E, 0x2262, 0x0009)]),
    ], says="the row of Guilty Gear X's sample disc"),
    # Reader W, docs/cdda-hidden-start-study.md 7.3: Seventh Cross Evolution (U).
    Option('--seventh-cross', 'TOY_SEVENTH_CROSS_FIT', [
        ('T41301N', 'V1.000', 'U', 1709892, 0x84379C0C, '_kui_memory_fit_seventh_cross_us',
         [(0x114886, 0xA000, 0x0000)]),
    ], says="Seventh Cross Evolution's row"),
    # --coaster2
    # docs/cdda-jet-coaster-dream-2-study.md 8.2: Jet Coaster Dream 2 (J).
    Option('--coaster2', 'TOY_COASTER2_FIT', [
        ('T41201M', 'V1.003', 'J', 2162400, 0x9CAE595A, '_kui_memory_fit_jet_coaster_dream_2_jp',
         [(0x00022E, 0x003A, 0x0035)]),
    ], says="Jet Coaster Dream 2's row"),
    # --speed-devils-online
    # docs/cdda-speed-devils-online-study.md 9.5: Speed Devils Online (E).
    Option('--speed-devils-online', 'TOY_SDO_FIT', [
        ('T17713D 50', 'V1.003', 'E', 1524332, 0x50B0DEFC, '_kui_memory_fit_speed_devils_online_eu',
         [(0x053F1E, 0x0080, 0x007E)]),
    ], says="Speed Devils Online (E)'s row"),
    # --speed-devils-online-us
    Option('--speed-devils-online-us', 'TOY_SDO_US_FIT', [
        ('T17718N', 'V1.002', 'U', 1523980, 0x2520A748, '_kui_memory_fit_speed_devils_online_us',
         [(0x053EE2, 0x0080, 0x007E)]),
    ], says="Speed Devils Online (U)'s row"),
    # --stunt-gp
    # docs/cdda-stunt-gp-study.md 6.2: Stunt GP (E); its record needs bit 2.
    Option('--stunt-gp', 'TOY_STUNT_GP', [
        ('T22904D 50', 'V1.001', 'E', 2290668, 0x350C57B6, '_kui_memory_fit_stunt_gp_eu',
         [(0x02C7E8, 0x500C, 0xF0BC), (0x02C7EA, 0x8C0D, 0x8C23), (0x22F0BC, 0xF3E4, 0x5420),
          (0x22F0BE, 0x8C23, 0x8C24), (0x02EB04, 0xE64C, 0xF400), (0x02EB06, 0x8C19, 0x8C23)]),
    ], extension=0x4, says="Stunt GP's row"),
    # --large-fit
    # docs/cdda-large-programs-study.md 6.2: Expendable (J).
    Option('--large-fit', 'TOY_LARGE_FIT', [
        ('T15003M', 'V1.001', 'J', 4932582, 0xD1F8F4F2, '_kui_memory_fit_expendable_jp',
         [(0x004266, 0x0089, 0x0084), (0x034006, 0x0089, 0x0084)]),
    ], says="Expendable (J)'s row"),
    # --speed-devils
    # docs/cdda-speed-devils-music-study.md 7.2: Speed Devils' three rows, each
    # in the place of the row of SPEC with its identity.
    Option('--speed-devils', 'TOY_SPEED_DEVILS_FIT', [
        ('T17702N', 'V1.004', 'U', 3564486, 0x5CC79176, '_kui_memory_fit_speed_devils_us',
         [(0x00E19E, 0x0090, 0x008B), (0x050FEE, 0x4C0B, 0xD0A8), (0x05117E, 0x4C0B, 0xD044),
          (0x051290, 0x0009, 0x0000), (0x051292, 0x0009, 0x8C27), (0x053800, 0x4C0B, 0xD02E),
          (0x0538BC, 0x0009, 0x0000), (0x0538BE, 0x0009, 0x8C29), (0x00E19A, 0x0006, 0x0008),
          (0x0057E8, 0xE4FA, 0x0000), (0x0057EA, 0x8C01, 0x8CFE), (0x00575C, 0x430B, 0x6033),
          (0x0057C4, 0x430B, 0x0009), (0x005B40, 0x420B, 0x0009), (0x005C38, 0xE4FA, 0x0000),
          (0x005C3A, 0x8C01, 0x8CFE), (0x005BD0, 0x430B, 0x6033), (0x005EB0, 0x430B, 0x0009),
          (0x0A4300, 0x8D80, 0xA000), (0x0A4302, 0x005B, 0x0058)]),
        ('T17702D 50', 'V1.004', 'E', 3565030, 0x18EB83DA, '_kui_memory_fit_speed_devils_pal',
         [(0x00E33E, 0x0090, 0x008B), (0x05114E, 0x4C0B, 0xD0A8), (0x0512DE, 0x4C0B, 0xD044),
          (0x0513F0, 0x0009, 0x0000), (0x0513F2, 0x0009, 0x8C27), (0x053960, 0x4C0B, 0xD02E),
          (0x053A1C, 0x0009, 0x0000), (0x053A1E, 0x0009, 0x8C29), (0x00E33A, 0x0006, 0x0008),
          (0x0057E8, 0xE69A, 0x0000), (0x0057EA, 0x8C01, 0x8CFE), (0x00575C, 0x430B, 0x6033),
          (0x0057C4, 0x430B, 0x0009), (0x005B40, 0x420B, 0x0009), (0x005C38, 0xE69A, 0x0000),
          (0x005C3A, 0x8C01, 0x8CFE), (0x005BD0, 0x430B, 0x6033), (0x005EB0, 0x430B, 0x0009),
          (0x0A6260, 0x8D80, 0xA000), (0x0A6262, 0x005B, 0x0058)]),
        ('T17702M', 'V1.005', 'J', 3564678, 0x6D8D7037, '_kui_memory_fit_speed_devils_jp',
         [(0x00E17E, 0x0090, 0x008B), (0x05098E, 0x4C0B, 0xD0A8), (0x050B1E, 0x4C0B, 0xD044),
          (0x050C30, 0x0009, 0x0000), (0x050C32, 0x0009, 0x8C27), (0x0531A0, 0x4C0B, 0xD02E),
          (0x05325C, 0x0009, 0x0000), (0x05325E, 0x0009, 0x8C29), (0x00E17A, 0x0006, 0x0008),
          (0x0057E8, 0xE4DA, 0x0000), (0x0057EA, 0x8C01, 0x8CFE), (0x00575C, 0x430B, 0x6033),
          (0x0057C4, 0x430B, 0x0009), (0x005B40, 0x420B, 0x0009), (0x005C38, 0xE4DA, 0x0000),
          (0x005C3A, 0x8C01, 0x8CFE), (0x005BD0, 0x430B, 0x6033), (0x005EB0, 0x430B, 0x0009),
          (0x0A4220, 0x8D80, 0xA000), (0x0A4222, 0x005B, 0x0058)]),
    ], says="Speed Devils' new rows"),
]


def with_more(option, product, edits):
    """A row of another option with further halfwords behind its own."""
    row, = [r for o in OPTIONS if o.option == option for r in o.rows if r[0] == product]
    return row[:6] + (row[6] + edits,)


# docs/cdda-roadsters-reboot.md: Roadsters' two rows also start the game's
# drawing buffer above the reader's lease. Its switch needs TOY_SOUND_ROWS=1.
OPTIONS.append(Option('--roadsters-room', 'TOY_ROADSTERS_ROOM', [
    with_more('--sound-rows', 'T22901N', [(0x005C0C, 0x0000, 0xC000), (0x005C0E, 0x000E, 0x000D),
                                          (0x07FA12, 0x0CC0, 0x0CC1)]),
    with_more('--sound-rows', 'T22901D 50', [(0x005DCC, 0x0000, 0xA000), (0x005DCE, 0x000E, 0x000D),
                                             (0x084D68, 0x0000, 0x8000), (0x084D6A, 0x0CC0, 0x0CC1)]),
], says="Roadsters' drawing buffer above the lease", instead=('--sound-rows',)))


def by_version(option, version, edits):
    """The same for two rows of one product."""
    row, = [r for o in OPTIONS if o.option == option for r in o.rows if r[1] == version]
    return row[:6] + (row[6] + edits,)


# docs/cdda-mk-gold-study.md: Mortal Kombat Gold's sounds stay off channels 62
# and 63. Its switch needs TOY_MK_GOLD=1.
OPTIONS.append(Option('--mk-channels', 'TOY_MK_CHANNELS', [
    by_version('--mk-gold', 'V1.006', [(0x0506D4, 0x8840, 0x883E), (0x050858, 0x8840, 0x883E)]),
    by_version('--mk-gold', 'V1.001', [(0x162F9E, 0x60D3, 0xE03E)]),
], says="its sounds off the music's channels", instead=('--mk-gold',)))


def european():
    """US V1.006's row for the European program: the sound library's writer lies elsewhere."""
    row, = [r for r in OPTIONS[-1].rows if r[1] == 'V1.006']
    edits = [(o, 0x91C8, 0x4B9A) if o == 0x05116C else (o, a, b) for o, a, b in row[6]]
    return 'T9701D', 'V1.006', 'E', 6327873, 0x5E5E3C93, '_kui_memory_fit_mortal_kombat_gold_eu', edits


# docs/cdda-mk-gold-study.md: the European disc, in reader mke. Needs both switches above.
OPTIONS.append(Option('--mk-europe', 'TOY_MK_EUROPE', [european()], says='its European row'))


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
        theirs = [r for o in OPTIONS if o.option in option.instead and o in chosen for r in o.rows]
        for row in option.rows:
            require(row[:5] not in rows or rows[row[:5]] in SPEC or rows[row[:5]] in theirs,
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
        switch = o.switch if '=' in o.switch else o.switch + '=1'
        require((switch in config) == (o in chosen),
                f'{switch} build without {o.option}, or {o.option} without it')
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
    for text in sorted({t for o in OPTIONS for t in o.lines}):    # two options may share one
        there = any(text in o.lines for o in chosen)
        require((text in image) == there, f'line text {text!r} ' + ('missing' if there else 'present'))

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
