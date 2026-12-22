#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the call rule's other-games manual-copy ZIP (docs/bgcall-games-test.md).

    python3 docs/evidence/bgcall-games/make_package.py FRAME_ZIP CALLRULE_ZIP OUTPUT_DIR STAMP

No new build: both modules are copied byte for byte out of ZIPs already delivered.
FRAME_ZIP     KUI-FrameCost-DOA2-21DEC2026-1651CST-8d26082d18b4.zip (its 1-BASELINE, build 3140e3a8583f)
CALLRULE_ZIP  KUI-CallRule-DOA2-21DEC2026-2047CST-8ba142e721b5.zip (its 2-CALLRULE, build 8ba142e721b5)
STAMP the CST date and time, e.g. 21DEC2026-2135.
"""
import datetime, hashlib, json, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
TARGET = 'KUI/apps/games/retail-native-standalone.kui'
RELEASE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
PINNED = {  # sha256 of the delivered bytes, from each ZIP's own inventory
    'baseline': ('3140e3a8583f', '50417ac59e7ae4a7f9cca939163b08f1ddca8ceb74117738a73550261eaf103e'),
    'rule': ('8ba142e721b5', '0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0'),
}


def member(zip_path, name, role):
    data = zipfile.ZipFile(zip_path).read(name)
    build, sha = PINNED[role]
    if hashlib.sha256(data).hexdigest() != sha or build.encode() not in data:
        sys.exit(f'{zip_path}:{name} is not the delivered {role} module')
    return data


def describe(data, role, build):
    return dict(role=role, bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), build=build)


def main():
    frame_zip, rule_zip, out, stamp = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4]
    baseline = member(frame_zip, '1-BASELINE/' + TARGET, 'baseline')
    rule = member(rule_zip, '2-CALLRULE/' + TARGET, 'rule')
    release = RELEASE.read_bytes()
    files = {
        '1-BASELINE/' + TARGET: (baseline, describe(baseline, "today's single-block reader with the read timer, "
            'the read-boundary timeline and the frame row (OVER8, MAXC); the 1-BASELINE of '
            + frame_zip.name + ', byte for byte', '3140e3a8583f')),
        '2-CALLRULE/' + TARGET: (rule, describe(rule, 'the run reader with the call rule and MAXC, passed on '
            'Dead or Alive 2 on 21 December; the 2-CALLRULE of ' + rule_zip.name + ', byte for byte',
            '8ba142e721b5')),
        'RELEASE-COPY/' + TARGET: (release, describe(release, "the release's stand-alone reader, pinned in "
            'config/distribution.json, for putting back if the backup is lost', '5032d31d211d')),
    }
    readme = (HERE / 'package-README.txt').read_bytes()
    inventory = dict(schema='kui.manual-zip.inventory.v1',
                     package='Call rule on more Background games: one baseline and one call-rule launch per game',
                     changed_on_card=[TARGET], retained='everything else on the card, K-UI included',
                     sources=dict(modules='copied from delivered ZIPs, no new build (record docs/bgcall-games-test.md)',
                                  release='resources/distribution/apps/games/retail-native-standalone.kui'),
                     excluded='no K-UI, game data, saves, cards, banks, KUPs or settings',
                     files={path: meta for path, (_, meta) in files.items()})
    inv = (json.dumps(inventory, indent=2) + '\n').encode()
    members = {path: data for path, (data, _) in files.items()}
    members['README.txt'] = readme
    members['inventory.json'] = inv
    sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {p}\n' for p, d in sorted(members.items()))
    members['SHA256SUMS.txt'] = sums.encode()
    name = f'KUI-CallRule-Games-{stamp}CST-8ba142e721b5.zip'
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
