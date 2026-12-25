#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the frame-cost row pair's manual-copy ZIP (docs/bgframe-test.md).

    python3 docs/evidence/bgframe-test/make_package.py BASELINE_MODULE WIDE_MODULE OUTPUT_DIR STAMP

BASELINE_MODULE is build/native-standalone-bgframe-test/control/retail-native-standalone.kui
(Makefile.native-standalone-bgframe-test KUI_BG_TAIL_WIDE=0 BUILD_ID=3140e3a8583f),
WIDE_MODULE wide/'s (KUI_BG_TAIL_WIDE=1 BUILD_ID=8d26082d18b4), both built at
8d26082d; STAMP the CST date and time, e.g. 21DEC2026-1651.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
RELEASE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
BASELINE_BUILD = '3140e3a8583f'
WIDE_BUILD = '8d26082d18b4'
RECIPE = 'Makefile.native-standalone-bgframe-test'


def describe(data, role, build):
    return dict(role=role, bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), build=build)


def main():
    baseline_path, wide_path, out, stamp = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4]
    baseline, wide, release = baseline_path.read_bytes(), wide_path.read_bytes(), RELEASE.read_bytes()
    for data, build in ((baseline, BASELINE_BUILD), (wide, WIDE_BUILD)):
        if build.encode() not in data:
            sys.exit('module does not carry build ' + build)
    files = {
        '1-BASELINE/' + TARGET: (baseline, describe(baseline, 'SCI3 stage 1 with the read timer, the '
            'read-boundary timeline and the frame row (KUI_BG_FRAME): ' + RECIPE +
            ' KUI_BG_TAIL_WIDE=0 BUILD_ID=' + BASELINE_BUILD, BASELINE_BUILD)),
        '2-WIDE/' + TARGET: (wide, describe(wide, 'the same with the wide tail trial (KUI_BG_TAIL_WIDE): ' +
            RECIPE + ' KUI_BG_TAIL_WIDE=1 BUILD_ID=' + WIDE_BUILD, WIDE_BUILD)),
        'RELEASE-COPY/' + TARGET: (release, describe(release, "the release's stand-alone reader, pinned in "
            'config/distribution.json, for putting back if the backup is lost', '5032d31d211d')),
    }
    readme = (HERE / 'package-README.txt').read_bytes()
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='Frame-cost row, Dead or Alive 2: two console launches (baseline, wide tail), '
                             'each with a K.O.-to-GET READY clip',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(modules=RECIPE + ' at 8d26082d (record docs/bgframe-test.md)',
                                  release='resources/distribution/apps/games/retail-native-standalone.kui'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={path: meta for path, (_, meta) in files.items()})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {path: data for path, (data, _) in files.items()}
    members['README.txt'] = readme
    members['inventory.json'] = inv
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-FrameCost-DOA2-{stamp}CST-{WIDE_BUILD}.zip'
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
