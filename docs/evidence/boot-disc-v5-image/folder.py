#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The whole K-UI folder for boot disc 5, as one ZIP for tools/pack_boot_disc.py.

    python3 docs/evidence/boot-disc-v5-image/folder.py OUT.zip

Three parts, nothing else: the reviewed software of tools/stage_distribution.py --output (readers for CD music Off,
Windows CE, disc programs, themes, guides, menu songs); K-UI 5ea69e1572cb as boot.kui and runtime.kui; and the CD music
reader files that K-UI takes, each as last delivered. Every one of those is checked against that K-UI's own source: build,
payload size and CRC-32 of a row that names its path. The everyday, cartridge and Expendable files have no such row: K-UI
reads their own marks, and here the path must stand in that K-UI. Every reader's bytes must be in the inventory of a ZIP that
was delivered. A path that a row of that K-UI names and this folder lacks is an error."""
import hashlib
import re
import subprocess
import sys
import tempfile
import zipfile
import zlib
from pathlib import Path

R = Path(__file__).resolve().parents[3]
E = R / 'docs/evidence'
sys.path.insert(0, str(R / 'tools'))
from runtime_package import verify  # noqa: E402

KUI = '5ea69e1572cb'
FOLDERS = {**dict.fromkeys(['', 'cart', 'exp', *'cfghijlsv'], 'cdda-run-fix'), 'm': 'cdda-sg2-room-build',
           'rows': 'cdda-rows-early-shutdown', 'sm': 'cdda-sound-memory-build', 'w': 'cdda-hidden-start-build',
           't': 'cdda-shutokou-trial-build', 'r': 'cdda-rogue-spear-build', 'vr': 'cdda-v-rally-build',
           'b1': 'cdda-b1-fire-pro', 'pd202': 'cdda-cleopatra-build', 'fp': 'cdda-fire-pro-at-once',
           'rd': 'cdda-b2-build', 'b2': 'cdda-b2-build', 'mk': 'cdda-mk-gold-channels', 'y': 'cdda-yamazaki-build'}


def require(ok, message):
    if not ok:
        raise SystemExit('FAIL ' + message)


def main():
    out = Path(sys.argv[1])
    gui = (E / f'cdda-mk-gold-channels/kui-runtime-{KUI}.kui').read_bytes()
    require(verify(gui)['build'] == KUI, 'another K-UI')
    source = subprocess.check_output(['git', 'show', KUI + ':src/apps/games_cdda_trials.inc'], cwd=R, text=True)
    paths, takes = {}, {}
    delivered = ' '.join(p.read_text() for p in E.glob('*/*INVENTORY.json'))
    for name, path, build, size, crc in re.findall(
            r'(trial_\w+)=\{\s*"0:/KUI/([^"]+)","(\w{12})",(\d+)u,0x([0-9a-f]+)u\}', source):
        paths[name] = path
        takes.setdefault(path, set()).add((build, int(size), int(crc, 16)))
    for name, build, size, crc in re.findall(r'\{&(trial_\w+),\{"(\w{12})",(\d+)u,0x([0-9a-f]+)u\}\}', source):
        takes[paths[name]].add((build, int(size), int(crc, 16)))
    with tempfile.TemporaryDirectory() as tmp:
        stage = Path(tmp) / 'stage'
        subprocess.run([sys.executable, 'tools/stage_distribution.py', '--output', str(stage)], cwd=R, check=True,
                       stdout=subprocess.DEVNULL)
        files = {p.relative_to(stage).as_posix(): p.read_bytes() for p in stage.rglob('*') if p.is_file()}
    print(len(files), 'files of the reviewed software')
    files['boot.kui'] = files['runtime.kui'] = gui
    for kit, folder in FOLDERS.items():
        path = 'apps/games/retail-native-cdda' + ('-' + kit if kit else '') + '.kui'
        found = [p for p in (E / folder).glob('retail-native-cdda' + ('-' + kit if kit else '') + '-*.kui')
                 if re.fullmatch(r'[0-9a-f]{12}', p.stem.rsplit('-', 1)[1]) and
                 p.stem[:-13] == 'retail-native-cdda' + ('-' + kit if kit else '')]
        require(len(found) == 1, f'{len(found)} files for {path} in {folder}')
        data = found[0].read_bytes()
        info = verify(data)
        facts = (info['build'], len(data) - 64, zlib.crc32(data[64:]))
        if path in takes:
            require(facts in takes[path], f'{path}: {facts} is in no row of K-UI {KUI}')
        else:
            require(('0:/KUI/' + path).encode() in gui, f'{path} is not in K-UI {KUI}')
        require(hashlib.sha256(data).hexdigest() in delivered, f'{path}: {info["build"]} is in no delivered inventory')
        require(path not in files, 'twice: ' + path)
        files[path] = data
        print(f'{path} {info["build"]} {len(data)}', 'by a row' if path in takes else 'by its path')
    require(takes.keys() <= files.keys(), 'no file for ' + ', '.join(sorted(takes.keys() - files.keys())))
    with zipfile.ZipFile(out, 'x', zipfile.ZIP_DEFLATED) as z:
        for name in sorted(files):
            info = zipfile.ZipInfo('KUI/' + name, (2026, 12, 26, 22, 0, 0))
            info.compress_type, info.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
            z.writestr(info, files[name])
    print(len(files), 'files,', sum(map(len, files.values())), 'bytes;', out.name, hashlib.sha256(out.read_bytes()).hexdigest())


if __name__ == '__main__':
    main()
