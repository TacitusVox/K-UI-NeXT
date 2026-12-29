#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-shutokou-trial-study.md 7.5 (commit 4): K-UI's route to reader T.

usage: test_games_native_twin_route.py [--module retail-native-cdda-t.kui] [TRIAL [OTHER ...]]
  the owner's 1ST_READ.BIN files, read in place and never committed

- the one trial row is the program of the twin start-up row (size and SHA-256, src/core/vmu_native_heap.c), and of
  the reader's fifth second-call row (include/kui/native_heap_restart.h);
- with --module, trial_t's build, payload size and CRC-32 are that file's, and the launch check uses its own word;
- tests/test_games_native_twin_route.c with K-UI's switches: the selector and, with the program, its launch check with
  the reader's word (ready with the study's record, replayed on the next launch) and with words that lack a bit
  (refused, and the log says why). No OTHER program meets the row."""
import argparse
import hashlib
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ('vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout '
        'vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 '
        'vmu_native_discovery_pd107 vmu_native_discovery_pd202 vmu_native_stage_placement native_scan_index hash data').split()
FLAG = '-DKUI_NATIVE_TWIN_START=1'
MAGIC, OFFSET = b'KUIXRL01', 0x150


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(text):
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', text))


def tables(module, programs):
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    rows = [(m[1], int(m[2]), int(m[3], 16), sha(m[4])) for m in re.finditer(
        r'\{("[^"]+","[^"]+","[A-Z]+"),(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_t\}', trials)]
    require([r[0] for r in rows] == ['"6107134","V1.002","J"'], f'{len(rows)} trial rows')
    heap = (ROOT / 'src/core/vmu_native_heap.c').read_text()
    table = heap[heap.index('twin_start_rows[]'):]
    pins = [(int(m[1]), sha(m[2])) for m in re.finditer(
        r'\{(\d+)u,\s*\{((?:\s*0x[0-9a-f]{2},?)+)\}', table[:table.index('\n};')])]
    require(pins == [(rows[0][1], rows[0][3])], 'the twin start-up row\'s program')
    calls = (ROOT / 'include/kui/native_heap_restart.h').read_text()
    calls = calls[calls.index('kui_native_heap_call_rows[KUI_NATIVE_HEAP_CALL_ROWS]'):]
    calls = calls[calls.index('#if KUI_NATIVE_HEAP_RESTART_DIRECT && KUI_NATIVE_HEAP_RESTART_TWIN'):]
    require(rows[0][3] == sha(calls[:calls.index('#endif')])[:32] and f'{rows[0][1]}u' in calls[:calls.index('#endif')],
            'the reader\'s row')
    reader = re.search(r'trial_t=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
    require(reader and reader[1] == '0:/KUI/apps/games/retail-native-cdda-t.kui', 'trial_t')
    published = 'FFE407FF'
    if module:
        data = Path(module).read_bytes()
        crc = struct.unpack_from('<I', data, 32)[0]
        require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                zlib.crc32(data[64:]) == crc, 'trial_t is not this module')
        # The word the launch check reads: magic, version, bits.
        at = data.index(MAGIC, 64)
        require(data.count(MAGIC) == 1 and at - 64 == OFFSET, 'the capability record')
        published = '%08X' % struct.unpack_from('<I', data, at + 12)[0]
    for program in programs[:1]:
        data = Path(program).read_bytes()
        require(rows[0][1:] == (len(data), zlib.crc32(data), hashlib.sha256(data).digest()), f'{program}: not the row')
    print(f'PASS trial_t {reader[2]}: one row, the program of the twin start-up row and of the reader\'s' +
          (f'; it is this module, bits {published}' if module else '') + ('; the program matches' if programs else ''))
    return published


def plan():
    objects = [f'build/dc/src/core/{c}.o' for c in CORE] + ['build/dc/src/apps/games_retail.o']
    run = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000', *objects], cwd=ROOT,
                         capture_output=True, text=True)
    require(run.returncode == 0, run.stderr[-1000:])
    found = {}
    for line in run.stdout.replace('\\\n', ' ').split('\n'):
        m = re.search(r' (src/\S+)\.c -o build/dc/', line) or re.search(r' -c (src/\S+)\.c\b', line)
        if m:
            found[Path(m[1]).name] = [w for w in shlex.split(line) if w.startswith('-DKUI_') and not re.match(
                r'-DKUI_(BUILD_ID|NATIVE_CDDA_MANIFEST|SMASH_LAUNCH_TIMING)=', w)]
    require(all(FLAG in found[name] for name in (
            'vmu_native_heap', 'vmu_native_layout', 'vmu_native_resolution_cache', 'games_retail')) and
            len(found) == len(objects), 'an object without the switch')
    return found


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module')
    p.add_argument('programs', nargs='*')
    a = p.parse_args()
    published = tables(a.module, a.programs)
    found = plan()
    with tempfile.TemporaryDirectory() as tmp:
        objects = []
        for c in CORE:
            objects.append(f'{tmp}/{c}.o')
            subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', *found[c], '-Iinclude', '-c', f'src/core/{c}.c', '-o',
                            objects[-1]], cwd=ROOT, check=True)
        # The launch check's fixture with the production builder for a real program, as the earlier rounds change it.
        subprocess.run([sys.executable, '-I', 'docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py',
                        'tests/test_games_native_cache.c', f'{tmp}/test_games_native_cache.c'], cwd=ROOT, check=True)
        shutil.copy(ROOT / 'tests/test_games_native_twin_route.c', tmp)
        binary = f'{tmp}/route'
        subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', '-no-pie', '-Wl,--wrap=kui_sha256_update',
                        *found['games_retail'], '-Iinclude', '-Itests', f'{tmp}/test_games_native_twin_route.c', *objects, '-o',
                        binary], cwd=ROOT, check=True)
        run = subprocess.run([binary, published, *a.programs])
        require(run.returncode == 0, 'tests/test_games_native_twin_route.c')
    print('PASS reader T\'s route in K-UI' + ('' if a.programs else ' (no programs given)'))


if __name__ == '__main__':
    main()
