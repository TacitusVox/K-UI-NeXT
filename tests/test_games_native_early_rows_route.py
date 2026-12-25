#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-hidden-start-study.md 7.5 (commit 6): K-UI's route to reader W.

usage: test_games_native_early_rows_route.py [--module retail-native-cdda-w.kui] [MARIONETTE SEVENTH-CROSS [OTHER ...]]
  the owner's 1ST_READ.BIN files, read in place and never committed

- the two trial rows are the programs of layout rules D17 and D18; the route's flag is cleared wherever the CART and
  Expendable flags are, and set once, for trial_w alone;
- with --module, trial_w's build, payload size and CRC-32 are that file's, and the launch check uses its own word;
- tests/test_games_native_early_rows_route.c with K-UI's switches: the selector and, with the programs, their launch
  check without the route (reader too old) and with it (ready with the study's record, never stored); every OTHER
  program gets the same answer, record and text with the route and without it."""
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
FLAG = '-DKUI_NATIVE_EARLY_ROWS=1'
MAGIC, OFFSET = b'KUIXRL01', 0x150


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(text):
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', text))


def tables(module, programs):
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    rows = [(m[1], int(m[2]), int(m[3], 16), sha(m[4])) for m in re.finditer(
        r'\{("[^"]+","[^"]+","[A-Z]+"),(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_w\}', trials)]
    require([r[0] for r in rows] == ['"T2201M","V1.002","J"', '"T41301N","V1.000","U"'], f'{len(rows)} trial rows')
    layout = (ROOT / 'src/core/vmu_native_layout.c').read_text()
    pins = [(m[1], int(m[2]), sha(m[3])) for m in re.finditer(
        r'\{KUI_VMU_NATIVE_LAYOUT_RULE_(D1[78]),(\d+)u,\{([^}]*)\}\}', layout)]
    require(pins == [('D17', rows[0][1], rows[0][3]), ('D18', rows[1][1], rows[1][3])], 'the layout rules\' programs')
    reader = re.search(r'trial_w=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
    require(reader and reader[1] == '0:/KUI/apps/games/retail-native-cdda-w.kui', 'trial_w')
    published = 'FFA407FF'
    if module:
        data = Path(module).read_bytes()
        crc = struct.unpack_from('<I', data, 32)[0]
        require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                zlib.crc32(data[64:]) == crc, 'trial_w is not this module')
        # The word the launch check reads: magic, version, bits.
        at = data.index(MAGIC, 64)
        require(data.count(MAGIC) == 1 and at - 64 == OFFSET, 'the capability record')
        published = '%08X' % struct.unpack_from('<I', data, at + 12)[0]
    require(len(programs) != 1, 'both programs, or none')
    for row, program in zip(rows, programs):
        data = Path(program).read_bytes()
        require(row[1:] == (len(data), zlib.crc32(data), hashlib.sha256(data).digest()), f'{program}: not the row')
    retail = (ROOT / 'src/apps/games_retail.c').read_text()
    # One clear after each clear of the CART and Expendable flags, before the function goes on.
    parts = retail.split('native_cache_cart_route=native_cache_exp_route=false;\n')
    clear = ('#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS\n    native_cache_early_rows_route=false;\n'
             '#endif\n')
    gates = re.compile(r'(?:#if [^\n]*\n    native_cache_\w+_route=false;\n#endif\n)+')
    require(len(parts) == 3 and all((m := gates.match(p)) and clear in m[0] for p in parts[1:]) and
            retail.count('native_cache_exp_route=false') == 2 and retail.count('native_cache_early_rows_route=false') == 2 and
            retail.count('native_cache_early_rows_route=true') == 1 and
            'if(trial && trial->reader==&trial_w) {\n                native_cache_early_rows_route=true;' in retail,
            'the route flag')
    print(f'PASS trial_w {reader[2]}: two rows, the programs of D17 and D18' +
          (f'; it is this module, bits {published}' if module else '') +
          ('; the programs match' if programs else ''))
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
    require(all(FLAG in found[name] for name in ('vmu_native_layout', 'vmu_native_resolution_cache', 'games_retail')) and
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
        shutil.copy(ROOT / 'tests/test_games_native_early_rows_route.c', tmp)
        binary = f'{tmp}/route'
        subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', '-no-pie', '-Wl,--wrap=kui_sha256_update',
                        *found['games_retail'], '-Iinclude', '-Itests', f'{tmp}/test_games_native_early_rows_route.c', *objects, '-o',
                        binary], cwd=ROOT, check=True)
        run = subprocess.run([binary, published, *a.programs])
        require(run.returncode == 0, 'tests/test_games_native_early_rows_route.c')
    print('PASS the early rows reader\'s route in K-UI' + ('' if a.programs else ' (no programs given)'))


if __name__ == '__main__':
    main()
