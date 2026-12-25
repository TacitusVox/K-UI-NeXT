#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the call rule's three-launch manual-copy ZIP (docs/bgcall-test.md).

    python3 docs/evidence/bgcall-test/make_package.py BASELINE CALLRULE WIDE OUTPUT_DIR STAMP

All three built from a clean checkout of 850609be:
BASELINE  build/native-standalone-bgintro-test/control/retail-native-standalone.kui
          (Makefile.native-standalone-bgintro-test KUI_BG_TAIL_WIDE=0 BUILD_ID=850609be5ffd)
CALLRULE  build/native-standalone-bgtime-test/run-1/retail-native-standalone.kui
          (Makefile.native-standalone-bgtime-test KUI_BG_RUN=1 BUILD_ID=8ba142e721b5)
WIDE      build/native-standalone-bgintro-test/wide/retail-native-standalone.kui
          (Makefile.native-standalone-bgintro-test KUI_BG_TAIL_WIDE=1 BUILD_ID=ea58bb43cff8)
STAMP the CST date and time, e.g. 21DEC2026-2047.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
RELEASE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
BUILDS = ('850609be5ffd', '8ba142e721b5', 'ea58bb43cff8')
INTRO = 'Makefile.native-standalone-bgintro-test'
TIMER = 'Makefile.native-standalone-bgtime-test'


def describe(data, role, build):
    return dict(role=role, bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), build=build)


def main():
    paths, out, stamp = [Path(p) for p in sys.argv[1:4]], Path(sys.argv[4]), sys.argv[5]
    baseline, rule, wide = (p.read_bytes() for p in paths)
    release = RELEASE.read_bytes()
    for data, build in zip((baseline, rule, wide), BUILDS):
        if build.encode() not in data:
            sys.exit('module does not carry build ' + build)
    files = {
        '1-BASELINE/' + TARGET: (baseline, describe(baseline, 'SCI3 stage 1 with the read timer and the intro '
            'recorder (KUI_BG_INTRO): ' + INTRO + ' KUI_BG_TAIL_WIDE=0 BUILD_ID=' + BUILDS[0], BUILDS[0])),
        '2-CALLRULE/' + TARGET: (rule, describe(rule, 'SCI3 stage 1 with the read timer, runs and the call '
            'rule (a GD call never waits on a run; still guard; MAXC on the timer row): ' + TIMER +
            ' KUI_BG_RUN=1 BUILD_ID=' + BUILDS[1], BUILDS[1])),
        '3-WIDE/' + TARGET: (wide, describe(wide, 'as 1-BASELINE with the rejected wide tail trial '
            '(KUI_BG_TAIL_WIDE): ' + INTRO + ' KUI_BG_TAIL_WIDE=1 BUILD_ID=' + BUILDS[2], BUILDS[2])),
        'RELEASE-COPY/' + TARGET: (release, describe(release, "the release's stand-alone reader, pinned in "
            'config/distribution.json, for putting back if the backup is lost', '5032d31d211d')),
    }
    readme = (HERE / 'package-README.txt').read_bytes()
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='Call rule and intro recorder, Dead or Alive 2: three console launches '
                             '(baseline with the recorder, the call rule, wide with the recorder)',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(modules=INTRO + ' and ' + TIMER + ' at 850609be (record docs/bgcall-test.md)',
                                  release='resources/distribution/apps/games/retail-native-standalone.kui'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={path: meta for path, (_, meta) in files.items()})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {path: data for path, (data, _) in files.items()}
    members['README.txt'] = readme
    members['inventory.json'] = inv
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-CallRule-DOA2-{stamp}CST-{BUILDS[1]}.zip'
    out.mkdir(parents=True, exist_ok=True)
    order = ['README.txt', 'inventory.json', 'SHA256SUMS.txt'] + list(files)
    with zipfile.ZipFile(out / name, 'w', zipfile.ZIP_DEFLATED) as z:
        for path in order:
            info = zipfile.ZipInfo(path, datetime.datetime.strptime(stamp, '%d%b%Y-%H%M').timetuple()[:6])
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, members[path])
    (HERE / 'package-inventory.json').write_bytes(inv)
    (HERE / 'package-SHA256SUMS.txt').write_bytes(members['SHA256SUMS.txt'])
    data = (out / name).read_bytes()
    print(name, len(data), hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    main()
