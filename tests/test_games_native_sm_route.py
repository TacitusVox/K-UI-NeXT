#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-sound-memory-games-study.md 8.6: K-UI's route for the games that load their sounds straight into sound memory.

usage: test_games_native_sm_route.py [--module FILE] [--module-rd FILE] [--module-sm2 FILE] [--module-sm3 FILE]
                                     [--module-r2r FILE] [--module-ht FILE] [--module-v8 FILE]

- the pressings that take trial_sm, or for the two of Roadsters its diagnostic trial_rd, or for the two Hydro Thunder
  discs with one program trial_ht, are exactly those of reader sm's rows (include/kui/game_memory_fit_catalog.inc,
  KUI_NATIVE_SOUND_ROWS): product, version, region, size and CRC-32, with the SHA-256 that tests/test_game_memory_fit.c
  holds the owner's programs to;
- the same for trial_sm2 and the rows under KUI_NATIVE_SOUND_ROWS2 (docs/cdda-few-tracks-failures.md), and for trial_sm3
  and the rows under KUI_NATIVE_NBA_SHOWTIME (docs/cdda-nba-showtime.md), and for trial_v8 and the rows under
  KUI_NATIVE_PAD_QUEUE (docs/lag-study-2027-01-02.md);
- none of them is in the trial table for another reader too;
- trial_r2r's six, Ready 2 Rumble Boxing (docs/stragglers-for-3.0-build.md): each has one row of K-UI's short start
  (src/core/native_short_start.c) with its whole size, and one under KUI_NATIVE_READY_2_RUMBLE with the shorter size that
  K-UI then starts; the CRC-32 and SHA-256 are the shorter program's in all of them;
- with --module (--module-rd, --module-sm2, --module-sm3, --module-r2r, --module-ht, --module-v8), trial_sm's (trial_rd's, trial_sm2's, trial_sm3's,
  trial_r2r's, trial_ht's, trial_v8's) build, payload size and CRC-32 are that file's, and the file's own header agrees."""
import argparse
import re
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIELDS = r'\{"([^"]+)",\s*"([^"]+)",\s*%s,\s*(\d+)u,\s*0x([0-9a-f]{8})u,'


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def short_started(entries, catalog, host):
    """Ready 2 Rumble: what K-UI picks (the whole file's size), what it starts and what the reader lists are one program."""
    guard = '#if defined(KUI_NATIVE_READY_2_RUMBLE) && KUI_NATIVE_READY_2_RUMBLE\n'
    profiles, spec = catalog[catalog.rindex(guard):], host[host.index(guard):]
    fits = re.findall(FIELDS % "'(.)'", profiles[:profiles.index('#endif')])
    shas = {(x[0].rstrip(), *x[1:5]): x[5]
            for x in re.findall(FIELDS % "'(.)'" + r'\s*"([0-9a-f]{64})"', spec[:spec.index('#endif')])}
    text = (ROOT / 'src/core/native_short_start.c').read_text()
    unused = int(re.search(r'#define R2R_UNUSED_BYTES (\d+)u', text)[1])
    starts = re.findall(r'\{"([^"]+)","([^"]+)","([A-Z]+)","1ST_READ\.BIN",UINT32_C\(0x[0-9a-f]{8}\),(\d+)u,(\d+)u-R2R_UNUSED_BYTES,'
                        r'\s*\{([^}]*)\}\}', text)
    ours = [e for e in entries if e[6] == 'trial_r2r']
    require(len(ours) == len(fits) == len(shas) == len(starts) == 6, f'{len(ours)} {len(fits)} {len(shas)} {len(starts)}')
    sha = lambda listed: ''.join(re.findall(r'0x([0-9a-f]{2})', listed))
    for product, version, region, size, crc, digest, _ in ours:
        start = [x for x in starts if x[:4] == (product, version, region, size)]
        require(len(start) == 1 and start[0][4] == size and sha(start[0][5]) == sha(digest), f'{product} {size}: short start')
        short = str(int(size) - unused)
        fit = [x for x in fits if x[:2] == (product, version) and x[2] in region and x[3:] == (short, crc)]
        require(len(fit) == 1 and shas[fit[0]] == sha(digest), f'{product} {size}: the reader\'s row')
    return len(ours)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module', type=Path)
    p.add_argument('--module-rd', type=Path)
    p.add_argument('--module-sm2', type=Path)
    p.add_argument('--module-sm3', type=Path)
    p.add_argument('--module-r2r', type=Path)
    p.add_argument('--module-ht', type=Path)
    p.add_argument('--module-v8', type=Path)
    a = p.parse_args()
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    catalog = (ROOT / 'include/kui/game_memory_fit_catalog.inc').read_text()
    host = (ROOT / 'tests/test_game_memory_fit.c').read_text()
    entries = re.findall(FIELDS % '"([A-Z]+)"' + r'\s*\{([^}]*)\},&(trial_\w+)\}', trials)
    names = [e[:3] for e in entries]
    for switch, readers, count in (('KUI_NATIVE_SOUND_ROWS', ('trial_sm', 'trial_rd', 'trial_ht'), 6), ('KUI_NATIVE_SOUND_ROWS2', ('trial_sm2',), 6),
                                   ('KUI_NATIVE_NBA_SHOWTIME', ('trial_sm3',), 2), ('KUI_NATIVE_PAD_QUEUE', ('trial_v8',), 3)):
        guard = f'#if defined({switch}) && {switch}\n'
        profiles = catalog[catalog.rindex(guard):]
        rows = sorted(re.findall(FIELDS % "'(.)'", profiles[:profiles.index('#endif')]))
        spec = host[host.index(guard):]
        sha = {(x[0].rstrip(), *x[1:5]): x[5]
               for x in re.findall(FIELDS % "'(.)'" + r'\s*"([0-9a-f]{64})"', spec[:spec.index('#endif')])}
        ours = [e for e in entries if e[6] in readers]
        require(len(rows) == count and sorted(e[:5] for e in ours) == rows == sorted(sha),
                f'{switch}: {len(ours)} pressings, {len(rows)} rows')
        for e in ours:
            require(''.join(re.findall(r'0x([0-9a-f]{2})', e[5])) == sha[e[:5]], f'{e[0]} {e[1]}: SHA-256')
        require(all(names.count(e[:3]) == 1 for e in ours), 'a pressing is in the table twice')
    require(sorted(e[0] for e in entries if e[6] == 'trial_rd') == ['T22901D 50', 'T22901N'], 'Roadsters, trial_rd')
    require(sorted(e[:2] for e in entries if e[6] == 'trial_ht') == [('T-9702D-50', 'V1.009'), ('T-9702N', 'V1.020')],
            'Hydro Thunder, trial_ht')
    count = short_started(entries, catalog, host)
    for name, file, module in (('trial_sm', 'sm', a.module), ('trial_rd', 'rd', a.module_rd), ('trial_sm2', 'sm2', a.module_sm2),
                               ('trial_sm3', 'sm3', a.module_sm3), ('trial_r2r', 'r2r', a.module_r2r), ('trial_ht', 'ht', a.module_ht),
                               ('trial_v8', 'v8', a.module_v8)):
        reader = re.search(name + r'=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
        require(reader and reader[1] == f'0:/KUI/apps/games/retail-native-cdda-{file}.kui', name)
        if module:
            data = module.read_bytes()
            crc = struct.unpack_from('<I', data, 32)[0]
            require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                    zlib.crc32(data[64:]) == crc, f'{name} is not this module')
        print(f'  {name} {reader[2]}' + ('; it is this module' if module else ''))
    print('PASS twice six pressings, two and three, the programs of the readers\' rows, each once in the table; '
          f'and {count} that K-UI starts shorter, one program in all three tables')


if __name__ == '__main__':
    main()
