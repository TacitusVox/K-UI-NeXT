#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Quake III Arena (US) through the actual Games launcher, with the owner's files in an authored disc image and the files
K-UI really has on the card: K-UI's own tables, switches, launch check and reader files; nothing is mocked but the card.
usage: whole_launch.py TREE FILES READERS OUT.json [Q3.kui]   (KOS's environ.sh sourced; TREE has .deps)
  FILES: IP.BIN, 1ST_READ.BIN, GINXFER.BIN, QUAKE3/Q3_USA.BIN, read in place. READERS: resources/distribution/apps/games.
Every combination of CD music, Background loading and Virtual VMU, each first launched and launched again on the same card.
OUT holds answers, addresses, log lines and digests, no byte of a file. Run on two trees, the results compare them."""
import hashlib
import json
import os
import shlex
import sys
import tempfile
from pathlib import Path
TREE, FILES, READERS, OUT = (Path(x).resolve() for x in sys.argv[1:5])
Q3 = Path(sys.argv[5]).resolve() if len(sys.argv) > 5 else None
sys.path[:0] = [str(TREE / 'tests'), str(TREE / 'tools')]
os.chdir(TREE)
import test_games_native_cdda_route as T  # noqa: E402
from games_fixture import record, raw_sector, RAW, DATA, SESSION  # noqa: E402
TRANSFER, FOLDER, GAME = 80, 90, 100        # sectors of track 3


def build(work):
    """The test's launcher with the switches of the delivered K-UI's own compile line."""
    log = T.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000', 'KUI_SMASH_LAUNCH_TIMING=1',
                 'build/dc/src/apps/games_retail.o', 'build/dc/src/core/vmu_native_heap.o']).stdout.replace('\\\n', ' ')
    [line] = [shlex.split(x) for x in log.splitlines() if ' -c src/apps/games_retail.c ' in x]
    switches = [d for d in line if d.startswith('-D') and not any(k in d for k in ('BUILD_ID', 'CDDA_MANIFEST', 'MINIZ', 'LZO'))]
    plan = T.run(['make', '-n', '-B', 'build/games-retail']).stdout
    [command] = [shlex.split(x) for x in plan.splitlines() if 'tests/games_retail.c' in x and ' -o ' in x]
    command[command.index('tests/games_retail.c')] = 'tests/test_games_native_cdda_route.c'
    command[command.index('-o') + 1] = str(work / 'launcher')
    manifest = TREE / 'resources/updater-bindings/native-cdda-manifest.h'
    command = [c for c in command if c != '-Werror'] + [
        '-Itests', '-Isrc/apps', '-fno-pie', '-no-pie', '-fno-sanitize-recover=all', '-w', '-DKUI_VMU_GAME_CARDS=1',
        '-DKUI_SMASH_PHASE_CLOCK_HOST_TEST=1', f'-DKUI_NATIVE_CDDA_MANIFEST="{manifest}"',
        '-DKUI_NATIVE_CACHE_BOOT_ALLOC=route_boot_alloc', '-Wl,--wrap=kui_vmu_native_resolution_cache_build_prefixed',
        '-Wl,--wrap=kui_native_direct_start_candidate', '-Wl,--wrap=kui_native_short_start_candidate', *switches]
    command += [s for s in (*T.EXTRA_SOURCES, 'src/core/native_scan_index.c') if s not in command]
    T.run(command)
    return work / 'launcher'


def disc(folder):
    ip, launcher, transfer, game = ((FILES / n).read_bytes() for n in ('IP.BIN', '1ST_READ.BIN', 'GINXFER.BIN',
                                                                      'QUAKE3/Q3_USA.BIN'))
    assert len(ip) == 16 * DATA
    T.make_disc(folder, executable=launcher, data_sectors=GAME + (len(game) + DATA - 1) // DATA + 3)
    track = folder / 'track03.bin'
    raw = bytearray(track.read_bytes())

    def put(sector, data, offset=0):
        for n in range(0, len(data), DATA):
            at = (sector + n // DATA) * RAW + 16 + offset
            raw[at:at + len(data[n:n + DATA])] = data[n:n + DATA]
    put(0, ip)
    put(TRANSFER, transfer)
    put(GAME, game)
    put(20, bytes(record(b'GINXFER.BIN;1', SESSION + TRANSFER, len(transfer)) + record(b'QUAKE3', SESSION + FOLDER, DATA, True)), 116)
    put(FOLDER, bytes(record(b'\0', SESSION + FOLDER, DATA, True) + record(b'\1', SESSION + 20, DATA, True) +
                      record(b'Q3_USA.BIN;1', SESSION + GAME, len(game))))
    track.write_bytes(bytes(raw))


def main():
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    results = {}
    with tempfile.TemporaryDirectory(prefix='kui-q3-') as temporary:
        work = Path(temporary)
        binary, formatter = build(work), private_formatter(work)
        volume, clean = work / 'fat32.volume', work / 'fat32.clean'
        T.run([formatter, 'fat32', volume])
        partition_image(volume, clean, 'fat32')
        cards = T.Cards(binary, work, 'card', clean)
        disc(work / 'disc')
        names = ('retail-native-dual', 'retail-native-standalone', 'retail-native-cdda', 'retail-physical',
                 'retail-maple-observe', 'retail-observe')
        installs = [(f'0:/KUI/apps/games/{n}.kui', READERS / f'{n}.kui') for n in names if (READERS / f'{n}.kui').exists()]
        print('on the card:', [Path(p).name for p, _ in installs], Q3.name if Q3 else '')
        q3 = [('0:/KUI/apps/games/retail-native-cdda-q3.kui', Q3)] if Q3 else []
        for vmu in ('off', 'on'):
            for name, flags in (('CD music On, New (X)', T.CDDA | T.NEW_X), ('CD music On, Legacy (Y)', T.CDDA | T.LEGACY_Y),
                                ('CD music On, Background Off', T.CDDA), ('CD music Off, New (X)', T.NEW_X),
                                ('CD music Off, Legacy (Y)', T.LEGACY_Y), ('CD music Off, Background Off', 0)):
                run = ('ready', 'whole', flags)
                made = cards.launches(work / 'disc', 'cdda-reader', vmu, installs + q3, [run, run], in_turn=True)
                for when, launch in zip(('first', 'second'), made):
                    # The phases' times are the host's own; everything else is compared.
                    report = launch.report and {k: v for k, v in launch.report.items() if k != 'sequence'}
                    results[f'{name}, Virtual VMU {vmu}, {when}'] = dict(
                        ready=launch.prepared, refusal=launch.refusal, staged=launch.staged, map=launch.map, report=report,
                        payload=launch.payload and hashlib.sha256(launch.payload).hexdigest(), log=launch.log)
    OUT.write_text(json.dumps(results, indent=1, sort_keys=True) + '\n')
    for name, r in results.items():
        print(name, '|', 'ready' if r['ready'] else r['refusal'], '|', r['staged'] and r['staged']['build'], '|',
              r['map'] and (r['report'] or {}).get('bootfile'), '|', (r['report'] or {}).get('reader'))


main()
