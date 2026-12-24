#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the read timer pair's manual-copy ZIP (docs/bgtime-test.md).

    python3 docs/evidence/bgtime-test/make_package.py CONTROL_MODULE RUN_MODULE OUTPUT_DIR STAMP

CONTROL_MODULE is build/native-standalone-bgtime-test/run-0/retail-native-standalone.kui
(KUI_BG_RUN=0 BUILD_ID=f3cd81fdbd05), RUN_MODULE run-1's (KUI_BG_RUN=1
BUILD_ID=1c42658ecc3f), both built at f3cd81fd; STAMP the CST date and time,
e.g. 21DEC2026-1217.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
RELEASE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
CONTROL_BUILD, RUN_BUILD = 'f3cd81fdbd05', '1c42658ecc3f'


def describe(data, role, build):
    return dict(role=role, bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), build=build)


def main():
    control_path, run_path, out, stamp = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4]
    control, run, release = control_path.read_bytes(), run_path.read_bytes(), RELEASE.read_bytes()
    for data, build in ((control, CONTROL_BUILD), (run, RUN_BUILD)):
        if build.encode() not in data:
            sys.exit('module does not carry build ' + build)
    files = {
        '1-CONTROL/' + TARGET: (control, describe(control, 'SCI3 stage 1 with the read timer: '
            'Makefile.native-standalone-bgtime-test KUI_BG_RUN=0 BUILD_ID=' + CONTROL_BUILD, CONTROL_BUILD)),
        '2-RUNS/' + TARGET: (run, describe(run, 'the run reader with the read timer: '
            'Makefile.native-standalone-bgtime-test KUI_BG_RUN=1 BUILD_ID=' + RUN_BUILD, RUN_BUILD)),
        'RELEASE-COPY/' + TARGET: (release, describe(release, "the release's stand-alone reader, pinned in "
            'config/distribution.json, for putting back if the backup is lost', '5032d31d211d')),
    }
    readme = (HERE / 'package-README.txt').read_bytes()
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='Read timer pair, Dead or Alive 2: two console launches (control, run reader)',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(modules='Makefile.native-standalone-bgtime-test at f3cd81fd '
                                  '(record docs/bgtime-test.md); both modules also build from 1c42658e',
                                  release='resources/distribution/apps/games/retail-native-standalone.kui'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={path: meta for path, (_, meta) in files.items()})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {path: data for path, (data, _) in files.items()}
    members['README.txt'] = readme
    members['inventory.json'] = inv
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-ReadTimer-DOA2-{stamp}CST-{RUN_BUILD}.zip'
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
