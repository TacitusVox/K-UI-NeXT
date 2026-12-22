#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the delivered stand-alone reader's manual-copy ZIP (docs/bgcall-delivered.md).

    python3 docs/evidence/bgcall-delivered/make_package.py OUTPUT_DIR STAMP

The module is resources/distribution/apps/games/retail-native-standalone.kui,
build 8ba142e721b5; STAMP the CST date and time, e.g. 22DEC2026-0745.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
BUILD = '8ba142e721b5'
SHA256 = '0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0'


def main():
    out, stamp = Path(sys.argv[1]), sys.argv[2]
    module = (ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui').read_bytes()
    if hashlib.sha256(module).hexdigest() != SHA256:
        sys.exit('the distributed file is not build ' + BUILD)
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='The stand-alone New reader with SCI3, runs and the call rule, as distributed',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(module='resources/distribution/apps/games/retail-native-standalone.kui '
                                         '(tools/build_standalone_runs.py; record docs/bgcall-delivered.md)'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={TARGET: dict(role='the distributed stand-alone New reader', bytes=len(module),
                                         sha256=SHA256, build=BUILD)})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {'README.txt': (HERE / 'package-README.txt').read_bytes(), 'inventory.json': inv, TARGET: module}
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-StandaloneReader-CallRule-{stamp}CST-{BUILD}.zip'
    out.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(out / name, 'w', zipfile.ZIP_DEFLATED) as z:
        for path in ['README.txt', 'inventory.json', 'SHA256SUMS.txt', TARGET]:
            info = zipfile.ZipInfo(path, datetime.datetime.strptime(stamp, '%d%b%Y-%H%M').timetuple()[:6])
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, members[path])
    (HERE / 'package-inventory.json').write_bytes(inv)
    (HERE / 'package-SHA256SUMS.txt').write_bytes(members['SHA256SUMS.txt'])
    data = (out / name).read_bytes()
    print(name, len(data), hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    main()
