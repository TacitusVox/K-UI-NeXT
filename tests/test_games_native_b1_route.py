#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-b1-build-spec.md 4 (commit 6): K-UI's route to the B1 reader.

usage: test_games_native_b1_route.py [--module retail-native-cdda-b1.kui] [--module-fp retail-native-cdda-fp.kui]
                                      [--module-r retail-native-cdda-r.kui]
                                      [--module-q3 retail-native-cdda-q3.kui]
                                      [--module-vr retail-native-cdda-vr.kui] [--module-b2 retail-native-cdda-b2.kui]
                                      [--module-mk retail-native-cdda-mk.kui] [--module-mke retail-native-cdda-mke.kui]
                                      [--module-hs retail-native-cdda-hs.kui]
                                      [--module-spe retail-native-cdda-spe.kui] [--module-df retail-native-cdda-df.kui]
                                      [--module-few retail-native-cdda-few.kui]
                                      [--module-ggx retail-native-cdda-ggx.kui]
                                      [--module-ggs retail-native-cdda-ggs.kui] [PROGRAMS]
  PROGRAMS: lines of ID<TAB>PATH, the owner's files, read in place and never committed

- the six trial rows are exactly the programs of the B1 arena table outside a further switch (size and SHA-256, src/core/vmu_native_heap.c);
  the route's flag is cleared wherever the CART and Expendable flags are, and set for trial_b1, trial_fp, trial_r, trial_q3, trial_vr,
  trial_b2, trial_mk, trial_mke, trial_hs, trial_spe, trial_df, trial_few, trial_ggx and trial_ggs alone;
- Fire Pro Wrestling D is trial_fp's one row, the five others trial_b1's;
- Rogue Spear (docs/cdda-rogue-spear-study.md 6.3): its place is the table's one row under KUI_NATIVE_ROGUE_SPEAR;
  its trial row has that program's checksums and its launcher's size, as K-UI's direct start row has both;
- Quake III Arena (docs/pack-quake3-cdda-spec.md 7.3): the same under KUI_NATIVE_QUAKE3, on trial_q3, with its program in
  the folder QUAKE3;
- the two V-Rally discs (docs/cdda-v-rally-study.md 7.3): their trial rows are exactly the table's rows under
  KUI_NATIVE_VRALLY;
- round B2's four discs (docs/cdda-b2-build.md) and Mortal Kombat Gold's two (docs/cdda-mk-gold-study.md): the same under
  KUI_NATIVE_B2_ARENA and KUI_NATIVE_MK_GOLD, with South Park Rally's row on trial_mk (docs/cdda-south-park-lock.md);
- Mortal Kombat Gold's European disc: the same under KUI_NATIVE_MK_EUROPE, on trial_mke; NBA Hoopz's two and Sega Worldwide
  Soccer 2000's three (docs/stragglers-for-3.0-build.md): under KUI_NATIVE_HOOPZ and KUI_NATIVE_SOCCER, on trial_hs; South Park Rally's: under
  KUI_NATIVE_RALLY_EUROPE, on trial_spe; Deep Fighter's four (docs/cdda-deep-fighter-build.md): under
  KUI_NATIVE_DEEP_FIGHTER, on trial_df; Fisheyes Wild (docs/cdda-fisheyes-wild-build.md): under KUI_NATIVE_FISHEYES, on
  trial_few;
- Guilty Gear X (docs/cdda-unknown-sound-driver-study.md 5.2) and its sample disc (6): the same under KUI_NATIVE_GGX_ARENA
  and KUI_NATIVE_GGS_ARENA;
- with --module, trial_b1's build, payload size and CRC-32 are that file's; --module-fp, --module-r, --module-q3, --module-vr, --module-b2,
  --module-mk, --module-mke, --module-hs, --module-spe, --module-df, --module-few, --module-ggx and --module-ggs do the same for trial_fp, trial_r, trial_q3, trial_vr, trial_b2, trial_mk, trial_mke, trial_hs, trial_spe, trial_df, trial_few, trial_ggx
  and trial_ggs;
- tests/test_games_native_b1_route.c with K-UI's switches: the selector, the repeat key and, with PROGRAMS, each
  program's launch check with the route (ready with its arena; replayed on the next launch, unless its record is one that is
  never stored) and without it (refused as before). With PROGRAMS each row's CRC-32 is checked too."""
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
SPEAR = '-DKUI_NATIVE_ROGUE_SPEAR=1'
QUAKE = '-DKUI_NATIVE_QUAKE3=1'
VRALLY = '-DKUI_NATIVE_VRALLY=1'
B2 = '-DKUI_NATIVE_B2_ARENA=1'
MK = '-DKUI_NATIVE_MK_GOLD=1'
MKE = '-DKUI_NATIVE_MK_EUROPE=1'
GGX = ('-DKUI_NATIVE_GGX6=3', '-DKUI_NATIVE_GGX_ARENA=1', '-DKUI_NATIVE_GGS_ARENA=1')
LOCK = '-DKUI_NATIVE_RALLY_LOCK=1'
SPE = '-DKUI_NATIVE_RALLY_EUROPE=1'
DEEP = '-DKUI_NATIVE_DEEP_FIGHTER=1'
FISH = '-DKUI_NATIVE_FISHEYES=1'
HS = ('-DKUI_NATIVE_HOOPZ=1', '-DKUI_NATIVE_SOCCER=1')


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(text):
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', text))


def tables(module, module_fp, module_r, module_q3, module_vr, module_b2, module_mk, module_mke, module_hs, module_spe, module_df, module_few, module_ggx, module_ggs, programs):
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    rows, rally, second, third, europe, hoopz, south, deep, fish, fourth, fifth = ({(int(m[1]), sha(m[3])): int(m[2], 16) for m in re.finditer(
        r'\{"[^"]+","[^"]+","[A-Z]+",(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&' + x + r'\}', trials)}
        for x in ('trial_(?:b1|fp)', 'trial_vr', 'trial_b2', 'trial_mk', 'trial_mke', 'trial_hs', 'trial_spe', 'trial_df', 'trial_few', 'trial_ggx', 'trial_ggs'))
    heap = (ROOT / 'src/core/vmu_native_heap.c').read_text()
    table = heap[heap.index('b1_arena_plans[]'):]
    table = table[:table.index('\n};')]
    whole = table
    # Rows under a switch of their own are another reader's.
    of = lambda text: {(int(m[1]), sha(m[2])) for m in re.finditer(
        r'\{(\d+)u,\s*\{((?:\s*0x[0-9a-f]{2},?)+)\s*\}', text)}
    spear = re.findall(r'\n#if defined\(KUI_NATIVE_ROGUE_SPEAR\) && KUI_NATIVE_ROGUE_SPEAR\n(.*?)\n#endif(?=\n)', table,
                       flags=re.S)
    require(len(spear) == 1 and [x[0] for x in of(spear[0])] == [3215524], 'Rogue Spear\'s place')
    places = re.findall(r'\n#if defined\(KUI_NATIVE_VRALLY\) && KUI_NATIVE_VRALLY\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(rally) == trials.count('&trial_vr}') == 2 and set(rally) == of(places[0]),
            'the V-Rally rows')
    places = re.findall(r'\n#if defined\(KUI_NATIVE_B2_ARENA\) && KUI_NATIVE_B2_ARENA\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(second) == trials.count('&trial_b2}') == 3 and len(third) == trials.count('&trial_mk}') == 3 and
            set(second) | {k for k in third if k[0] == 1182628} == of(places[0]), "round B2's rows")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_MK_GOLD\) && KUI_NATIVE_MK_GOLD\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and {k for k in third if k[0] != 1182628} == of(places[0]) and len(of(places[0])) == 2,
            "Mortal Kombat Gold's rows")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_MK_EUROPE\) && KUI_NATIVE_MK_EUROPE\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(europe) == trials.count('&trial_mke}') == 1 and set(europe) == of(places[0]),
            "Mortal Kombat Gold's European row")
    places = [x for name in ('HOOPZ', 'SOCCER') for x in
              re.findall(rf'\n#if defined\(KUI_NATIVE_{name}\) && KUI_NATIVE_{name}\n(.*?)\n#endif(?=\n)', table, flags=re.S)]
    require(len(places) == 2 and len(hoopz) == trials.count('&trial_hs}') == 5 and set(hoopz) == of(places[0]) | of(places[1]) and
            [len(of(x)) for x in places] == [2, 3], "NBA Hoopz's and the soccer games' rows")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_RALLY_EUROPE\) && KUI_NATIVE_RALLY_EUROPE\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(south) == trials.count('&trial_spe}') == 1 and set(south) == of(places[0]),
            "South Park Rally's European row")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_DEEP_FIGHTER\) && KUI_NATIVE_DEEP_FIGHTER\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(deep) == trials.count('&trial_df}') == 4 and set(deep) == of(places[0]),
            "Deep Fighter's rows")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_FISHEYES\) && KUI_NATIVE_FISHEYES\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(fish) == trials.count('&trial_few}') == 1 and set(fish) == of(places[0]),
            "Fisheyes Wild's row")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_GGX_ARENA\) && KUI_NATIVE_GGX_ARENA\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(fourth) == trials.count('&trial_ggx}') == 1 and set(fourth) == of(places[0]),
            "Guilty Gear X's row")
    places = re.findall(r'\n#if defined\(KUI_NATIVE_GGS_ARENA\) && KUI_NATIVE_GGS_ARENA\n(.*?)\n#endif(?=\n)', table, flags=re.S)
    require(len(places) == 1 and len(fifth) == trials.count('&trial_ggs}') == 1 and set(fifth) == of(places[0]),
            "the row of Guilty Gear X's sample disc")
    table = re.sub(r'\n#if .*?\n#endif(?=\n)', '', table, flags=re.S)
    plans = of(table)
    row = re.search(r'\{"T45002D-05","V1.001","E",(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_r\}', trials)
    direct = (ROOT / 'src/core/native_direct_start.c').read_text()
    start = re.search(r'\{"T45002D-05","V1.001","E",UINT32_C\(0x61798ecf\),RS_EU_LAUNCHER_BYTES,\s*\{([^}]*)\},\s*'
                      r'RS_EU_TARGET,RS_EU_TARGET_BYTES,\s*\{([^}]*)\},NULL\}', direct)
    require(row and start and trials.count('&trial_r}') == 1 and int(row[1]) == 169120 and
            f'RS_EU_LAUNCHER_BYTES {row[1]}u' in direct and 'RS_EU_TARGET_BYTES 3215524u' in direct and
            'RS_EU_TARGET "RELEASE.BIN"' in direct and {(3215524, sha(row[3]))} == of(spear[0]) and
            sha(start[2]) == sha(row[3]), 'Rogue Spear\'s two rows')
    place = re.findall(r'\n#if defined\(KUI_NATIVE_QUAKE3\) && KUI_NATIVE_QUAKE3\n(.*?)\n#endif(?=\n)', whole, flags=re.S)
    quake = re.search(r'\{"MK-51061","V0.800","U",(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_q3\}', trials)
    start = re.search(r'\{"MK-51061","V0.800","U",UINT32_C\(0x6fda226e\),Q3_US_LAUNCHER_BYTES,\s*\{([^}]*)\},\s*'
                      r'Q3_US_TARGET,Q3_US_TARGET_BYTES,\s*\{([^}]*)\},Q3_US_FOLDER\}', direct)
    require(len(place) == 1 and quake and start and trials.count('&trial_q3}') == 1 and int(quake[1]) == 98692 and
            f'Q3_US_LAUNCHER_BYTES {quake[1]}u' in direct and 'Q3_US_TARGET_BYTES 1316164u' in direct and
            'Q3_US_TARGET "Q3_USA.BIN"' in direct and 'Q3_US_FOLDER "QUAKE3"' in direct and
            {(1316164, sha(quake[3]))} == of(place[0]) and sha(start[2]) == sha(quake[3]), "Quake III's two rows")
    require(len(rows) == 6 and trials.count('&trial_fp}') == 1 and (1653248, 0xba71a856) in
            {(k[0], v) for k, v in rows.items()} and set(rows) == plans, f'{len(rows)} trial rows, {len(plans)} arena rows')
    for name, file, given in (('trial_b1', 'b1', module), ('trial_fp', 'fp', module_fp), ('trial_r', 'r', module_r),
                             ('trial_q3', 'q3', module_q3), ('trial_vr', 'vr', module_vr), ('trial_b2', 'b2', module_b2),
                             ('trial_mk', 'mk', module_mk), ('trial_mke', 'mke', module_mke), ('trial_hs', 'hs', module_hs), ('trial_spe', 'spe', module_spe), ('trial_df', 'df', module_df), ('trial_few', 'few', module_few), ('trial_ggx', 'ggx', module_ggx),
                             ('trial_ggs', 'ggs', module_ggs)):
        reader = re.search(name + r'=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
        require(reader and reader[1] == f'0:/KUI/apps/games/retail-native-cdda-{file}.kui', name)
        if given:
            data = Path(given).read_bytes()
            crc = struct.unpack_from('<I', data, 32)[0]
            require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                    zlib.crc32(data[64:]) == crc, f'{name} is not this module')
        print(f'PASS {name} {reader[2]}' + ('; it is this module' if given else ''))
    for path in programs:
        data = Path(path).read_bytes()
        key = len(data), hashlib.sha256(data).digest()
        own = {**rows, **rally, **second, **third, **europe, **hoopz, **south, **deep, **fish, **fourth, **fifth, (3215524, sha(row[3])): int(row[2], 16),
               (1316164, sha(quake[3])): int(quake[2], 16)}
        require(own.get(key) == zlib.crc32(data), f'{path}: no row')
    retail = (ROOT / 'src/apps/games_retail.c').read_text()
    cleared = re.findall(r'native_cache_cart_route=native_cache_exp_route=false;\n#if defined\(KUI_NATIVE_B1_ARENA\) && '
                         r'KUI_NATIVE_B1_ARENA\n    native_cache_b1_route=false;\n#endif\n', retail)
    require(len(cleared) == 2 and retail.count('native_cache_exp_route=false') == 2 and
            retail.count('native_cache_b1_route=true') == 13 and
            'if(trial && (trial->reader==&trial_b1 || trial->reader==&trial_fp)) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_r) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_q3) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_vr) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_b2) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_mk) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_mke) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_hs) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_spe) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_df) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_few) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_ggx) {\n                native_cache_b1_route=true;' in retail and
            'if(trial && trial->reader==&trial_ggs) {\n                native_cache_b1_route=true;' in retail,
            'the route flag')
    print('PASS six rows, the arena table\'s programs' + (f'; {len(programs)} programs match' if programs else ''))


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
    require(all(SPEAR in found[x] for x in ('vmu_native_heap', 'games_retail')), 'a K-UI object without Rogue Spear\'s switch')
    require(all(QUAKE in found[x] for x in ('vmu_native_heap', 'games_retail')), "a K-UI object without Quake III's switch")
    require(all(VRALLY in found[x] for x in ('vmu_native_heap', 'games_retail')), 'a K-UI object without the V-Rally switch')
    require(all(B2 in found[x] for x in ('vmu_native_heap', 'vmu_native_layout', 'vmu_native_exit', 'vmu_native_patch',
                                         'vmu_native_resolution_cache', 'games_retail')), "a K-UI object without round B2's switch")
    require(all(MK in found[x] and MKE in found[x] for x in ('vmu_native_heap', 'vmu_native_layout', 'vmu_native_exit',
                                         'vmu_native_resolution_cache', 'games_retail')) and
            all(LOCK in found[x] and SPE in found[x] for x in ('vmu_native_discovery', 'vmu_native_layout',
                                                               'vmu_native_resolution_cache', 'games_retail')) and
            all(SPE in found[x] for x in ('vmu_native_heap', 'vmu_native_exit')), "a K-UI object without the Mortal Kombat Gold round's switches")
    require(all(DEEP in found[x] for x in ('vmu_native_heap', 'games_retail')), "a K-UI object without Deep Fighter's switch")
    require(all(FISH in found[x] for x in ('vmu_native_heap', 'vmu_native_layout', 'games_retail')), "a K-UI object without Fisheyes Wild's switch")
    require(all(x in found[y] for x in GGX for y in ('vmu_native_heap', 'vmu_native_layout', 'vmu_native_resolution_cache',
                                                     'games_retail')), "a K-UI object without Guilty Gear X's switches")
    require(all(x in found[y] for x in HS for y in ('vmu_native_heap', 'vmu_native_layout', 'games_retail')),
            "a K-UI object without NBA Hoopz's and the soccer games' switches")
    return found


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module')
    p.add_argument('--module-fp')
    p.add_argument('--module-r')
    p.add_argument('--module-q3')
    p.add_argument('--module-vr')
    p.add_argument('--module-b2')
    p.add_argument('--module-mk')
    p.add_argument('--module-mke')
    p.add_argument('--module-hs')
    p.add_argument('--module-spe')
    p.add_argument('--module-df')
    p.add_argument('--module-few')
    p.add_argument('--module-ggx')
    p.add_argument('--module-ggs')
    p.add_argument('programs', nargs='?')
    a = p.parse_args()
    programs = [x.split('\t')[1] for x in Path(a.programs).read_text().splitlines() if x] if a.programs else []
    tables(a.module, a.module_fp, a.module_r, a.module_q3, a.module_vr, a.module_b2, a.module_mk, a.module_mke, a.module_hs, a.module_spe, a.module_df, a.module_few, a.module_ggx, a.module_ggs, programs)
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
