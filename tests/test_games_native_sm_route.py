#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-sound-memory-games-study.md 8.6: K-UI's route for the games that load their sounds straight into sound memory.

usage: test_games_native_sm_route.py [--module FILE]

- the pressings that take trial_sm are exactly those of reader sm's rows (include/kui/game_memory_fit_catalog.inc,
  KUI_NATIVE_SOUND_ROWS): product, version, region, size and CRC-32, with the SHA-256 that tests/test_game_memory_fit.c
  holds the owner's programs to;
- none of them is in the trial table for another reader too;
- with --module, trial_sm's build, payload size and CRC-32 are that file's, and the file's own header agrees."""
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


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module', type=Path)
    a = p.parse_args()
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    catalog = (ROOT / 'include/kui/game_memory_fit_catalog.inc').read_text()
    host = (ROOT / 'tests/test_game_memory_fit.c').read_text()
    guard = '#if defined(KUI_NATIVE_SOUND_ROWS) && KUI_NATIVE_SOUND_ROWS\n'
    profiles = catalog[catalog.rindex(guard):]
    rows = sorted(re.findall(FIELDS % "'(.)'", profiles[:profiles.index('#endif')]))
    spec = host[host.index(guard):]
    sha = {(x[0].rstrip(), *x[1:5]): x[5]
           for x in re.findall(FIELDS % "'(.)'" + r'\s*"([0-9a-f]{64})"', spec[:spec.index('#endif')])}
    entries = re.findall(FIELDS % '"([A-Z]+)"' + r'\s*\{([^}]*)\},&(trial_\w+)\}', trials)
    ours = [e for e in entries if e[6] == 'trial_sm']
    require(len(rows) == 6 and sorted(e[:5] for e in ours) == rows == sorted(sha), f'{len(ours)} pressings, {len(rows)} rows')
    for e in ours:
        require(''.join(re.findall(r'0x([0-9a-f]{2})', e[5])) == sha[e[:5]], f'{e[0]} {e[1]}: SHA-256')
    names = [e[:3] for e in entries]
    require(all(names.count(e[:3]) == 1 for e in ours), 'a pressing is in the table twice')
    reader = re.search(r'trial_sm=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
    require(reader and reader[1] == '0:/KUI/apps/games/retail-native-cdda-sm.kui', 'trial_sm')
    if a.module:
        data = a.module.read_bytes()
        crc = struct.unpack_from('<I', data, 32)[0]
        require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                zlib.crc32(data[64:]) == crc, 'trial_sm is not this module')
    print(f'PASS trial_sm {reader[2]}: six pressings, the programs of the reader\'s rows, each once in the table'
          + ('; it is this module' if a.module else ''))


if __name__ == '__main__':
    main()
