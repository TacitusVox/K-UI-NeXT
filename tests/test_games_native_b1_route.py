#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-b1-build-spec.md 4 (commit 6): K-UI's route to the B1 reader.

usage: test_games_native_b1_route.py [--module retail-native-cdda-b1.kui] [PROGRAMS]
  PROGRAMS: lines of ID<TAB>PATH, the owner's files, read in place and never committed

- the six trial rows are exactly the programs of the B1 arena table outside a further switch (size and SHA-256, src/core/vmu_native_heap.c);
  the route's flag is cleared wherever the CART and Expendable flags are, and set once, for trial_b1 alone;
- with --module, trial_b1's build, payload size and CRC-32 are that file's;
- tests/test_games_native_b1_route.c with K-UI's switches: the selector, the repeat key and, with PROGRAMS, each
  program's launch check with the route (ready with its arena, replayed on the next launch) and without it
  (refused as before). With PROGRAMS each row's CRC-32 is checked too."""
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
FLAG = '-DKUI_NATIVE_B1_ARENA=1'


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(text):
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', text))


def tables(module, programs):
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    rows = {(int(m[1]), sha(m[3])): int(m[2], 16) for m in re.finditer(
        r'\{"[^"]+","[^"]+","[A-Z]+",(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_b1\}', trials)}
    heap = (ROOT / 'src/core/vmu_native_heap.c').read_text()
    table = heap[heap.index('b1_arena_plans[]'):]
    table = table[:table.index('\n};')]
    # Rows under a switch of their own are another reader's.
    table = re.sub(r'\n#if .*?\n#endif(?=\n)', '', table, flags=re.S)
    plans = {(int(m[1]), sha(m[2])) for m in re.finditer(r'\{(\d+)u,\s*\{((?:\s*0x[0-9a-f]{2},?)+)\s*\}', table)}
    require(len(rows) == 6 and set(rows) == plans, f'{len(rows)} trial rows, {len(plans)} arena rows')
    reader = re.search(r'trial_b1=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
    require(reader and reader[1] == '0:/KUI/apps/games/retail-native-cdda-b1.kui', 'trial_b1')
    if module:
        data = Path(module).read_bytes()
        crc = struct.unpack_from('<I', data, 32)[0]
        require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                zlib.crc32(data[64:]) == crc, 'trial_b1 is not this module')
    for path in programs:
        data = Path(path).read_bytes()
        require(rows.get((len(data), hashlib.sha256(data).digest())) == zlib.crc32(data), f'{path}: no row')
    retail = (ROOT / 'src/apps/games_retail.c').read_text()
    cleared = re.findall(r'native_cache_cart_route=native_cache_exp_route=false;\n#if defined\(KUI_NATIVE_B1_ARENA\) && '
                         r'KUI_NATIVE_B1_ARENA\n    native_cache_b1_route=false;\n#endif\n', retail)
    require(len(cleared) == 2 and retail.count('native_cache_exp_route=false') == 2 and
            retail.count('native_cache_b1_route=true') == 1 and
            'if(trial && trial->reader==&trial_b1) {\n                native_cache_b1_route=true;' in retail,
            'the route flag')
    print(f'PASS trial_b1 {reader[2]}: six rows, the arena table\'s programs'
          + ('; it is this module' if module else '') + (f'; {len(programs)} programs match' if programs else ''))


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
    require(all(FLAG in found[x] for x in ('vmu_native_heap', 'vmu_native_resolution_cache', 'games_retail')),
            'a K-UI object without the switch')
    return found


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module')
    p.add_argument('programs', nargs='?')
    a = p.parse_args()
    programs = [x.split('\t')[1] for x in Path(a.programs).read_text().splitlines() if x] if a.programs else []
    tables(a.module, programs)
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
        shutil.copy(ROOT / 'tests/test_games_native_b1_route.c', tmp)
        binary = f'{tmp}/route'
        subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', '-no-pie', '-Wl,--wrap=kui_sha256_update',
                        *found['games_retail'], '-Iinclude', '-Itests', f'{tmp}/test_games_native_b1_route.c', *objects, '-o',
                        binary], cwd=ROOT, check=True)
        run = subprocess.run([binary, 'FFA407FF', *programs])
        require(run.returncode == 0, 'tests/test_games_native_b1_route.c')
    print('PASS round B1\'s route in K-UI' + ('' if programs else ' (no programs given)'))


if __name__ == '__main__':
    main()
