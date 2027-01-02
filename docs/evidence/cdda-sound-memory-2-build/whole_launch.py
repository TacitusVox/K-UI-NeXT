#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The six programs of reader sm2 through the actual Games launcher: the owner's program and disc header in an authored disc
image, K-UI's own tables, switches and launch check, and the reader files it really has on the card. Only the card is a file.
usage: GAMES=DIR[:DIR..] whole_launch.py TREE READERS OUT.json [SM2.kui]   (KOS's environ.sh sourced; TREE has .deps)
  GAMES holds the unpacked programs as ID-NAME/ (1ST_READ.BIN, IP.BIN), read in place. READERS: resources/distribution/apps/games.
Every setting twice on one card: the first launch and the one that takes its record. OUT holds answers, log lines and digests,
no byte of a file.   usage: whole_launch.py --compare NEW.json OLD.json"""
import glob
import hashlib
import json
import os
import shlex
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

IDS = os.environ.get('IDS', '030 031 029 032 039 984').split()


def compare(new, old):
    new, old = (json.loads(Path(x).read_text()) for x in (new, old))
    assert set(new) == set(old)
    for name, n in new.items():
        o = old[name]
        what = lambda r: (f"ready, reader {r['staged']['build']}, {r['report']['reader']}" if r['ready'] else f"not started: {r['refusal']}")
        on = 'CD music On' in name
        assert on or n == o, name
        print(f'{name}: {what(n)} |', 'the same in every answer, report, log line and staged byte' if n == o else f'before: {what(o)}')
    print('PASS with CD music Off nothing differs')


def build(T, tree, work):
    """The route test's launcher with the switches of the delivered K-UI's own compile line (pack-quake3-cdda-build's). The
    test's programs are authored and it asserts that they have no SDK SCI family; these are the games' own, and some have."""
    for name in ('test_games_native_cdda_route.c', 'games_retail.c'):
        text = (tree / 'tests' / name).read_text()
        if name == 'games_retail.c':
            old = 'assert(!result && test.active);++test.family_calls;'
            assert text.count(old) == 1
            text = text.replace(old, 'assert(test.active);++test.family_calls;')
        (work / name).write_text(text)
    log = T.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000', 'KUI_SMASH_LAUNCH_TIMING=1',
                 'build/dc/src/apps/games_retail.o', 'build/dc/src/core/vmu_native_heap.o']).stdout.replace('\\\n', ' ')
    [line] = [shlex.split(x) for x in log.splitlines() if ' -c src/apps/games_retail.c ' in x]
    switches = [d for d in line if d.startswith('-D') and not any(k in d for k in ('BUILD_ID', 'CDDA_MANIFEST', 'MINIZ', 'LZO'))]
    plan = T.run(['make', '-n', '-B', 'build/games-retail']).stdout
    [command] = [shlex.split(x) for x in plan.splitlines() if 'tests/games_retail.c' in x and ' -o ' in x]
    command[command.index('tests/games_retail.c')] = str(work / 'test_games_native_cdda_route.c')
    command[command.index('-o') + 1] = str(work / 'launcher')
    manifest = tree / 'resources/updater-bindings/native-cdda-manifest.h'
    command = [c for c in command if c != '-Werror'] + [
        '-Itests', '-Isrc/apps', '-fno-pie', '-no-pie', '-fno-sanitize-recover=all', '-w', '-DKUI_VMU_GAME_CARDS=1',
        '-DKUI_SMASH_PHASE_CLOCK_HOST_TEST=1', f'-DKUI_NATIVE_CDDA_MANIFEST="{manifest}"',
        '-DKUI_NATIVE_CACHE_BOOT_ALLOC=route_boot_alloc', '-Wl,--wrap=kui_vmu_native_resolution_cache_build_prefixed',
        '-Wl,--wrap=kui_native_direct_start_candidate', '-Wl,--wrap=kui_native_short_start_candidate', *switches]
    command += [s for s in (*T.EXTRA_SOURCES, 'src/core/native_scan_index.c') if s not in command]
    T.run(command)
    return work / 'launcher'


def disc(T, folder, game):
    """The route test's disc with the owner's header and program, the program under the name that the header gives."""
    from games_fixture import record, RAW, DATA, SESSION
    ip, program = (Path(game) / 'IP.BIN').read_bytes(), (Path(game) / '1ST_READ.BIN').read_bytes()
    assert len(ip) == 16 * DATA
    T.make_disc(folder, executable=program)
    track = folder / 'track03.bin'
    raw = bytearray(track.read_bytes())

    def put(sector, data, offset=0):
        for n in range(0, len(data), DATA):
            at = (sector + n // DATA) * RAW + 16 + offset
            raw[at:at + len(data[n:n + DATA])] = data[n:n + DATA]
    put(0, ip)
    put(20, bytes(record(ip[96:112].rstrip() + b';1', SESSION + 21, len(program))).ljust(DATA - 68, b'\0'), 68)
    track.write_bytes(bytes(raw))


def main():
    tree, readers, out = (Path(x).resolve() for x in sys.argv[1:4])
    sm2 = Path(sys.argv[4]).resolve() if len(sys.argv) > 4 else None
    games = {i: [f for d in os.environ['GAMES'].split(':') for f in glob.glob(os.path.join(os.path.abspath(d), i + '-*'))][0] for i in IDS}
    sys.path[:0] = [str(tree / 'tests'), str(tree / 'tools')]
    os.chdir(tree)
    import test_games_native_cdda_route as T
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    results = {}
    with tempfile.TemporaryDirectory(prefix='kui-sm2-') as temporary:
        work = Path(temporary)
        binary, formatter = build(T, tree, work), private_formatter(work)
        volume, clean = work / 'fat32.volume', work / 'fat32.clean'
        T.run([formatter, 'fat32', volume])
        partition_image(volume, clean, 'fat32')
        names = ('retail-native-dual', 'retail-native-standalone', 'retail-native-cdda', 'retail-physical')
        installs = [(f'0:/KUI/apps/games/{n}.kui', readers / f'{n}.kui') for n in names]
        installs += [('0:/KUI/apps/games/retail-native-cdda-sm2.kui', sm2)] if sm2 else []

        def launches(i):
            disc(T, work / i, games[i])
            cards, answers = T.Cards(binary, work, 'card' + i, clean), {}
            for name, flags in (('CD music On, New (X)', T.CDDA | T.NEW_X), ('CD music Off, New (X)', T.NEW_X),
                                ('CD music Off, Background Off', 0)):
                run = ('ready', 'whole', flags)
                made = cards.launches(work / i, 'cdda-reader', 'off', installs, [run, run], in_turn=True)
                for when, launch in zip(('first', 'again'), made):
                    report = launch.report and {k: v for k, v in launch.report.items() if k != 'sequence'}
                    answers[f'{i} {name}, {when}'] = dict(
                        ready=launch.prepared, refusal=launch.refusal, staged=launch.staged, map=launch.map, report=report,
                        payload=launch.payload and hashlib.sha256(launch.payload).hexdigest(), log=launch.log)
            return answers
        with ThreadPoolExecutor(int(os.environ.get('JOBS', 2))) as pool:
            for answers in pool.map(launches, games):
                results |= answers
    out.write_text(json.dumps(results, indent=1, sort_keys=True) + '\n')


if __name__ == '__main__':
    compare(*sys.argv[2:]) if sys.argv[1] == '--compare' else main()
