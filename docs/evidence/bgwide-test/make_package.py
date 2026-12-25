#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the wide tail trial's manual-copy ZIP (docs/bgwide-test.md).

    python3 docs/evidence/bgwide-test/make_package.py WIDE_MODULE OUTPUT_DIR STAMP

WIDE_MODULE is build/native-standalone-bgwide-test/retail-native-standalone.kui
(Makefile.native-standalone-bgwide-test BUILD_ID=bebd015399bc, built at
bebd0153); STAMP the CST date and time, e.g. 21DEC2026-1310.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
RELEASE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
BUILD = 'bebd015399bc'


def describe(data, role, build):
    return dict(role=role, bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), build=build)


def main():
    module_path, out, stamp = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    module, release = module_path.read_bytes(), RELEASE.read_bytes()
    if BUILD.encode() not in module:
        sys.exit('module does not carry build ' + BUILD)
    files = {
        '1-WIDE/' + TARGET: (module, describe(module, 'SCI3 stage 1 with the read timer, the read-boundary '
            'timeline, the END split and the wide tail trial (KUI_BG_TAIL_WIDE): Makefile.native-standalone-bgwide-test BUILD_ID=' + BUILD, BUILD)),
        'RELEASE-COPY/' + TARGET: (release, describe(release, "the release's stand-alone reader, pinned in "
            'config/distribution.json, for putting back if the backup is lost', '5032d31d211d')),
    }
    readme = (HERE / 'package-README.txt').read_bytes()
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='Wide tail trial, Dead or Alive 2: one console launch (the END split with the wide tail rule)',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(module='Makefile.native-standalone-bgwide-test at bebd0153 '
                                  '(record docs/bgwide-test.md)',
                                  release='resources/distribution/apps/games/retail-native-standalone.kui'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={path: meta for path, (_, meta) in files.items()})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {path: data for path, (data, _) in files.items()}
    members['README.txt'] = readme
    members['inventory.json'] = inv
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-ReadWide-DOA2-{stamp}CST-{BUILD}.zip'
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
