#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-cleopatra-study.md 4.4 (commit 7): K-UI's route to the pd 2.02 reader.

usage: test_games_native_pd202_route.py [--module retail-native-cdda-pd202.kui] [PROGRAM [REFUSED ...]]
  PROGRAM: Cleopatra Fortune's 1ST_READ.BIN; REFUSED: other pd 2.02 programs. The owner's files, read in place and
  never committed

- the one trial row is the start-up row's program; the route's flag is cleared wherever the CART and Expendable flags
  are, and set once, for trial_pd202 alone;
- with --module, trial_pd202's build, payload size and CRC-32 are that file's, and the launch check uses its own word;
- tests/test_games_native_pd202_route.c with K-UI's switches: the selector, the admission of the two families, the
  repeat key and, with PROGRAM, its launch check with the route (ready with its record, replayed on the next launch)
  and without it (refused as before)."""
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
FLAG = '-DKUI_NATIVE_PD202=1'
MAGIC, OFFSET = b'KUIXRL01', 0x150


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(text):
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', text))


def tables(module, program):
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    rows = [(m[1], int(m[2]), int(m[3], 16), sha(m[4])) for m in re.finditer(
        r'\{("[^"]+","[^"]+","[A-Z]+"),(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_pd202\}', trials)]
    require(len(rows) == 1 and rows[0][0] == '"T16603M","V2.001","J"', f'{len(rows)} trial rows')
    heap = (ROOT / 'src/core/vmu_native_heap.c').read_text()
    gated = re.findall(r'#if defined\(KUI_NATIVE_PD202_DISCOVERY\) && KUI_NATIVE_PD202_DISCOVERY\n(.*?)#endif\n', heap, re.S)
    require(len(gated) == 1, 'the start-up row')
    row = re.findall(r'\{(\d+)u,\{((?:\s*0x[0-9a-f]{2},?)+)\},\s*((?:UINT32_C\(0x[0-9a-f]{8}\),?){4})START_ROW_WHOLE\(0u\)\}',
                     gated[0])
    require(len(row) == 1 and (int(row[0][0]), sha(row[0][1])) == (rows[0][1], rows[0][3]) and
            re.findall(r'0x([0-9a-f]{8})', row[0][2]) == ['8c03b4ce', '8c03b4da', '8c18c940', '00e736c0'], 'the start-up row')
    reader = re.search(r'trial_pd202=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
    require(reader and reader[1] == '0:/KUI/apps/games/retail-native-cdda-pd202.kui', 'trial_pd202')
    published = 'FFA407FF'
    if module:
        data = Path(module).read_bytes()
        crc = struct.unpack_from('<I', data, 32)[0]
        require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                zlib.crc32(data[64:]) == crc, 'trial_pd202 is not this module')
        # The word the launch check reads: magic, version, bits.
        at = data.index(MAGIC, 64)
        require(data.count(MAGIC) == 1 and at - 64 == OFFSET, 'the capability record')
        published = '%08X' % struct.unpack_from('<I', data, at + 12)[0]
    if program:
        data = Path(program).read_bytes()
        require(rows[0][1:] == (len(data), zlib.crc32(data), hashlib.sha256(data).digest()), f'{program}: not the row')
    retail = (ROOT / 'src/apps/games_retail.c').read_text()
    cleared = re.findall(r'native_cache_cart_route=native_cache_exp_route=false;\n#if defined\(KUI_NATIVE_B1_ARENA\) && '
                         r'KUI_NATIVE_B1_ARENA\n    native_cache_b1_route=false;\n#endif\n#if defined\(KUI_NATIVE_PD202\) && '
                         r'KUI_NATIVE_PD202\n    native_cache_pd202_route=false;\n#endif\n', retail)
    require(len(cleared) == 2 and retail.count('native_cache_exp_route=false') == 2 and
            retail.count('native_cache_pd202_route=true') == 1 and
            'if(trial && trial->reader==&trial_pd202) {\n                native_cache_pd202_route=true;' in retail,
            'the route flag')
    print(f'PASS trial_pd202 {reader[2]}: one row, one start-up row' + (f'; it is this module, bits {published}' if module else '') +
          ('; the program matches' if program else ''))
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
    require(all(FLAG in words for words in found.values()) and len(found) == len(objects), 'an object without the switch')
    return found


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module')
    p.add_argument('programs', nargs='*')
    a = p.parse_args()
    published = tables(a.module, a.programs[0] if a.programs else None)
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
        shutil.copy(ROOT / 'tests/test_games_native_pd202_route.c', tmp)
        binary = f'{tmp}/route'
        subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', '-no-pie', '-Wl,--wrap=kui_sha256_update',
                        *found['games_retail'], '-Iinclude', '-Itests', f'{tmp}/test_games_native_pd202_route.c', *objects, '-o',
                        binary], cwd=ROOT, check=True)
        run = subprocess.run([binary, published, *a.programs])
        require(run.returncode == 0, 'tests/test_games_native_pd202_route.c')
    print('PASS the pd 2.02 reader\'s route in K-UI' + ('' if a.programs else ' (no programs given)'))


if __name__ == '__main__':
    main()
