#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the run reader's manual-copy ZIP (docs/bgrun-test.md).

    python3 docs/evidence/bgrun-test/make_package.py RUN_MODULE CONTROL_MODULE OUTPUT_DIR STAMP BUILD

RUN_MODULE is build/native-standalone-bgrun-test/run-1/retail-native-standalone.kui
built at the source commit; CONTROL_MODULE is SCI3 stage 1's delivered module
(KUI-SCI3-Stage1-DOA2-20DEC2026-0825CST-2b6b9115bd54.zip, folder 2-SCI3);
STAMP is the CST date and time, e.g. 21DEC2026-0833; BUILD the run module's.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
RELEASE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
CONTROL_BUILD = '2b6b9115bd54'


def describe(data, role, build):
    return dict(role=role, bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), build=build)


def main():
    run_path, control_path, out, stamp, build = (Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]),
                                                 sys.argv[4], sys.argv[5])
    run, control, release = run_path.read_bytes(), control_path.read_bytes(), RELEASE.read_bytes()
    files = {
        '1-CONTROL/' + TARGET: (control, describe(control, 'SCI3 stage 1 (the control): the module delivered on '
            '20 December in KUI-SCI3-Stage1-DOA2-20DEC2026-0825CST-2b6b9115bd54.zip, folder 2-SCI3, byte '
            'for byte; Makefile.native-standalone-bgrun-test KUI_BG_RUN=0 BUILD_ID=2b6b9115bd54 rebuilds it',
            CONTROL_BUILD)),
        '2-RUNS/' + TARGET: (run, describe(run, 'the run reader: SCI3 stage 1 with KUI_BG_RUN=1 '
            '(Makefile.native-standalone-bgrun-test, docs/background-run-spec.md)', build)),
        'RELEASE-COPY/' + TARGET: (release, describe(release, "the release's stand-alone reader, pinned in "
            'config/distribution.json, for putting back if the backup is lost', '5032d31d211d')),
    }
    readme = (HERE / 'package-README.txt').read_bytes()
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='Run reader, Dead or Alive 2: two console launches (control, run reader)',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(run='Makefile.native-standalone-bgrun-test at ' + build +
                                  ' (record docs/bgrun-test.md)',
                                  control='SCI3 stage 1 as delivered (docs/sci3-stage1-result.md)',
                                  release='resources/distribution/apps/games/retail-native-standalone.kui'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={path: meta for path, (_, meta) in files.items()})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {path: data for path, (data, _) in files.items()}
    members['README.txt'] = readme
    members['inventory.json'] = inv
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-RunReader-DOA2-{stamp}CST-{build}.zip'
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
