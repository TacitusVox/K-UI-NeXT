#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy the startup programs K-UI's two open game lists still need.

Usage: python3 kui-collect-programs.py GAMES_FOLDER OUTPUT_FOLDER

One run covers the regular games of the quick CD music list and the PAL and
Japanese Windows CE games. Keep this script beside
kui-library-startup-bundle.py and kui-cdda-startup-bundle.py.

Reads .chd, .gdi and .cue images and finds the games by the product number in
the disc header, so names do not matter. CHD needs MAME's chdman. A CHD is not
unpacked: chdman is asked only for the sectors that are needed. Should that
fail for one wanted disc, that disc is unpacked to a temporary folder beside
the output, which needs 1.5 GB free, and removed again. Source images are read
only, and no audio is copied.
"""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import types
import zipfile

UNIT = 2448          # one CHD CD frame: 2,352 sector bytes and 96 of subcode
CHUNK = 512          # sectors asked of chdman at a time
PART = 25 * 1024 * 1024
UNPACK_ROOM = 1536 * 1024 * 1024
TIMEOUT = 600
# Product numbers with spaces and dashes removed.
FEW_TRACKS = {
    'T41405N': 'Arabian Nights (US)',
    'T9706N': 'NBA Showtime (US)',
    'T9706D50': 'NBA Showtime (PAL)',
    'T9709N': 'NBA Hoopz (US)',
    'T9713D': 'NBA Hoopz (PAL)',
    'T9703N': 'NFL Blitz 2000 (US)',
    'T9703D50': 'NFL Blitz 2000 (PAL)',
    'T9712N': 'NFL Blitz 2001 (US)',
    'T15111N': 'Striker Pro 2000 (US)',
    'T40212N': 'Soldier of Fortune (US)',
    'T17726D50': 'Soldier of Fortune (PAL)',
    'T36808N': 'Sydney 2000 (US)',
    'T36808D05': 'Sydney 2000 (PAL)',
    '5103150': 'Sega Worldwide Soccer 2000 (PAL)',
    'MK5108350': 'Sega Worldwide Soccer 2000 Euro Edition (PAL)',
    'T9704N': 'Ready 2 Rumble Boxing (US)',
    'T9704D50': 'Ready 2 Rumble Boxing (PAL)',
    'MK51059': 'Shenmue (US)',
    '36801N': 'Fighting Force 2 (US)',
    '36802D80': 'Fighting Force 2 (PAL)',
    'MK51025': 'NHL 2K (US)',
    'T36807N': 'Omikron (US)',
    'T44306N': 'Fatal Fury: Mark of the Wolves (US)',
    'T44305N': 'The Last Blade 2 (US)',
}
WINDOWS_CE = {
    'T40502N': 'Hidden & Dangerous (US)',
    'T9504M': 'Nightmare Creatures II (US)',
    'T42101N00': 'Wild Metal (US)',
    'T19504M': 'Happy Lesson: First Lesson (JPN)',
    '6107132': 'Morita no Saikyou Reversi (JPN)',
    '6107803': 'Super Runabout (JPN)',
    '6107390': 'WebTV Connection Kit (JPN)',
    '6107117': 'WebTV Connection Kit (JPN)',
    'T8109D50': 'Bust-A-Move 4 (PAL)',
    '12502D50': 'Caesars Palace 2000 (PAL)',
    'T41402D': 'Championship Surfer (PAL)',
    'T41402D50': 'Championship Surfer (PAL)',
    'T8121D50': 'Ducati World (PAL)',
    'T45401D50': 'Giant Killers (PAL)',
    'T40503D50': 'Hidden & Dangerous (PAL)',
    'T7001D50': "Jimmy White's 2: Cueball (PAL)",
    'T40506D50': 'KISS Psycho Circus: The Nightmare Child (PAL)',
    'T9710D50': "Midway's Greatest Arcade Hits Vol. 1 (PAL)",
    'T8102D50': 'NFL Quarterback Club 2000 (PAL)',
    'T9502D50': 'Nightmare Creatures II (PAL)',
    'T40505D50': 'Railroad Tycoon II (PAL)',
    'T7004D50': 'Resident Evil 2 (PAL)',
    'MK5101950': 'Sega Rally 2 (PAL)',
    'T17722D50': 'Sno-Cross Championship Racing (PAL)',
    'T8105D50': "South Park: Chef's Luv Shack (PAL)",
    'T8117D50': 'Spirit of Speed 1937 (PAL)',
    'T17723D05': 'Starlancer (PAL)',
    'T7014D50': 'Super Runabout (PAL)',
    'TAXI2': 'Taxi 2 (PAL)',
    'T17717D50': 'The Next Tetris (PAL)',
    'T45001D05': "Tom Clancy's Rainbow Six (PAL)",
    'T45001D09': "Tom Clancy's Rainbow Six (PAL)",
    'T45001D18': "Tom Clancy's Rainbow Six (PAL)",
    'T36815D05': 'Tomb Raider Chronicles (PAL)',
    'T36815D06': 'Tomb Raider Chronicles (PAL)',
    'T36815D09': 'Tomb Raider Chronicles (PAL)',
    'T36815D13': 'Tomb Raider Chronicles (PAL)',
    'T36815D18': 'Tomb Raider Chronicles (PAL)',
    'T36804D05': 'Tomb Raider: The Last Revelation (PAL)',
    'T36810D50': 'Urban Chaos (PAL)',
    'T40501D50': 'Wild Metal (PAL)',
    'T40601D50': 'Worms Armageddon (PAL)',
    'T7016D50': 'Worms World Party (PAL)',
}
WANTED = {**FEW_TRACKS, **WINDOWS_CE}
# Boot files that only load another program.
EXTRA = {'T40212N': ('SOF.BIN',), 'T17726D50': ('SOF.BIN',)}


def key(product):
    return ''.join(c for c in product.upper() if c.isalnum())


def load():
    path = Path(__file__).resolve().with_name('kui-library-startup-bundle.py')
    if not path.is_file():
        raise SystemExit(f'{path.name} must be in the same folder as this script')
    spec = importlib.util.spec_from_file_location('kui_library_startup_bundle', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


library = load()
disc = library.disc


class Track:
    """One CHD track, readable like the track file chdman would write."""

    def __init__(self, image, name, frame, sectors, stride):
        self.image, self.name = image, name
        self.frame, self.sectors, self.stride = frame, sectors, stride
        self.chunk, self.data = None, b''

    def open(self, mode):
        return Reader(self)

    def stat(self):
        return types.SimpleNamespace(st_size=self.sectors * self.stride)

    def read(self, position, size):
        if position % self.stride or size != self.stride:
            raise ValueError('Unexpected read of a CHD track')
        sector = position // self.stride
        if sector >= self.sectors:
            return b''
        chunk = sector // CHUNK
        if chunk != self.chunk:
            first = chunk * CHUNK
            count = min(CHUNK, self.sectors - first)
            self.data = self.image.frames(self.frame + first, count)
            self.chunk = chunk
        offset = (sector - chunk * CHUNK) * UNIT
        return self.data[offset:offset + self.stride]


class Reader:
    def __init__(self, track):
        self.track, self.position = track, 0

    def __enter__(self):
        return self

    def __exit__(self, *_):
        pass

    def seek(self, position):
        self.position = position

    def read(self, size):
        data = self.track.read(self.position, size)
        self.position += len(data)
        return data


class Chd:
    def __init__(self, chdman, path, folder):
        self.chdman, self.path, self.folder = chdman, path, Path(folder)
        text = self.run('info', '-v', '-i', str(path))
        rows = re.findall(r'TRACK:(\d+) +TYPE:(\S+) +SUBTYPE:\S+ +FRAMES:(\d+) +PAD:(\d+)', text)
        if "Tag='CHGD'" not in text or not rows:
            raise NotGdRom('not a GD-ROM CHD')
        self.tracks, lines = [], [str(len(rows))]
        lba = frame = 0
        for index, (number, kind, frames, pad) in enumerate(rows, 1):
            frames, pad = int(frames), int(pad)
            if int(number) != index or kind not in ('AUDIO', 'MODE1', 'MODE1_RAW') or pad >= frames:
                raise ValueError('unsupported CHD track list')
            control = 0 if kind == 'AUDIO' else 4
            stride = disc.DATA if kind == 'MODE1' else disc.RAW
            name = f'disc{index:02d}.' + ('raw' if control == 0 else 'bin')
            track = Track(self, name, frame, frames - pad, stride)
            self.tracks.append((lba, lba + frames - pad, control, track, stride, 0))
            lines.append(f'{index} {lba} {control} {stride} {name} 0')
            lba += frames
            frame += (frames + 3) // 4 * 4      # chdman starts each track on four frames
        self.gdi = '\n'.join(lines) + '\n'

    def run(self, *arguments):
        try:
            result = subprocess.run([self.chdman, *arguments], stdin=subprocess.DEVNULL,
                                    capture_output=True, text=True, errors='replace', timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            raise ValueError('chdman did not answer') from None
        if result.returncode:
            lines = (result.stderr or result.stdout).strip().splitlines()
            raise ValueError('chdman: ' + (lines[-1] if lines else 'failed'))
        return result.stdout + result.stderr

    def frames(self, first, count):
        target = self.folder / 'sectors.bin'
        self.run('extractraw', '-i', str(self.path), '-o', str(target), '-f',
                 '-isb', str(first * UNIT), '-ib', str(count * UNIT))
        data = target.read_bytes()
        target.unlink()
        if len(data) != count * UNIT:
            raise ValueError('chdman returned too few sectors')
        return data

    def descriptor(self):
        path = self.folder / 'disc.gdi'
        path.write_text(self.gdi, encoding='ascii')
        LAZY[path] = self.tracks
        return path


class NotGdRom(ValueError):
    pass


LAZY = {}
parse_gdi = disc.parse_gdi


def parse_any(gdi, original):
    if gdi in LAZY:
        return LAZY[gdi], [{'geometry': 'CHD track metadata'} for _ in LAZY[gdi]]
    return parse_gdi(gdi, original)


disc.parse_gdi = parse_any


def header(path, work, chdman):
    """The disc header fields alone; (fields, error)."""
    try:
        if path.suffix.lower() != '.chd':
            return library.peek_ip(path), None
        with tempfile.TemporaryDirectory(dir=work) as folder:
            image = Chd(chdman, path, folder)
            track = next((t for t in image.tracks if t[2] == 4 and t[0] >= 45000), None)
            if track is None:
                raise ValueError('no high-density data track')
            sector = image.frames(track[3].frame, 1)[:track[4]]
            ip = sector[16:16 + disc.DATA] if track[4] == disc.RAW else sector
            if ip[:16] != b'SEGA SEGAKATANA ':
                raise ValueError('no Dreamcast disc header')
            return library.ip_fields(ip), None
    except NotGdRom as error:
        return {}, str(error)
    except Exception as error:  # one bad image must not stop the run
        return {}, str(error) or type(error).__name__


def bundle(descriptor, product):
    entries, report = disc.extract(descriptor)
    listed = {item['path'] for item in report['inventory'] if not item['flags'] & 2}
    extra = [path for path in EXTRA.get(product, ()) if path in listed]
    if extra:
        entries, report = disc.extract(descriptor, extra)
    elif not report['windows_ce']:
        entries, report = library.trim_optional(entries, report)
    # Windows CE keeps every library: a music module depends on them.
    return entries, report


def startup(path, product, work, chdman):
    if path.suffix.lower() != '.chd':
        return bundle(path, product)
    with tempfile.TemporaryDirectory(dir=work) as folder:
        descriptor = None
        try:
            descriptor = Chd(chdman, path, folder).descriptor()
            return bundle(descriptor, product)
        except Exception as error:
            if shutil.disk_usage(work).free < UNPACK_ROOM:
                raise ValueError(f'{error}; unpacking it needs 1.5 GB free') from None
        finally:
            LAZY.pop(descriptor, None)
    with tempfile.TemporaryDirectory(dir=work) as folder:
        return bundle(library.extract_chd(chdman, path, folder), product)


def write_parts(output, games, rows):
    parts, size = [[]], 0
    for name, path in games:
        length = path.stat().st_size
        if parts[-1] and size + length > PART:
            parts.append([])
            size = 0
        parts[-1].append((name, path))
        size += length
    created = []
    for number, part in enumerate(parts, 1):
        target = output / f'Programs-{number:02d}.zip'
        with zipfile.ZipFile(target, 'x', zipfile.ZIP_STORED) as archive:
            archive.writestr('programs.json', json.dumps(
                {'schema': 'kui.collect-programs.v1', 'part': number, 'parts': len(parts),
                 'games': rows}, indent=1) + '\n')
            for name, path in part:
                archive.write(path, 'games/' + name)
        with zipfile.ZipFile(target) as archive:
            if archive.testzip() is not None:
                raise ValueError(f'{target} failed its check')
        created.append(target)
    return created


def collect(root, output, chdman, log=print):
    descriptors, others = library.find_images(root)
    images = descriptors + [path for path in others if path.suffix.lower() == '.chd']
    if any(path.suffix.lower() == '.chd' for path in images) and not chdman:
        raise SystemExit('Your folder holds CHD images, and chdman is not installed.\n'
                         'Install it (Debian, Ubuntu, Mint: sudo apt install mame-tools; '
                         'Fedora: sudo dnf install mame-tools; Arch: sudo pacman -S mame-tools) '
                         'and run this again.')
    rows, games, found, seen, failed = [], [], set(), {}, []
    with tempfile.TemporaryDirectory(prefix='.kui-collect-', dir=output) as work:
        log(f'Reading the headers of {len(images)} images; nothing is unpacked.')
        with ThreadPoolExecutor(4) as pool:
            headers = []
            for index, answer in enumerate(pool.map(lambda p: header(p, work, chdman), images), 1):
                headers.append(answer)
                if index % 50 == 0:
                    log(f'  {index} of {len(images)}')
        jobs = []
        for path, (fields, error) in zip(images, headers):
            name = path.relative_to(root).as_posix()
            if error or not fields:
                failed.append((name, error or 'no Dreamcast disc header'))
            elif key(fields['product']) in WANTED:
                jobs.append((path, name, fields))
        log(f'{len(jobs)} of them are on the list.')
        for index, (path, name, fields) in enumerate(jobs, 1):
            product = key(fields['product'])
            try:
                entries, report = startup(path, product, work, chdman)
                digest = library.startup_key(entries, report)
                mark = (product, fields['version'], fields['disc'], digest)
                found.add(product)
                if mark in seen:
                    rows.append({'source': name, 'duplicate_of': seen[mark], **fields})
                    log(f'[{index}/{len(jobs)}] same as another copy: {name}')
                    continue
                blob = library.game_zip(entries, report, library.compression())
                inner = library.slug(index, fields['product'], fields['title']) + '.zip'
                stored = Path(work) / inner
                stored.write_bytes(blob)
            except Exception as error:  # one bad disc must not stop the run
                failed.append((name, str(error) or type(error).__name__))
                log(f'[{index}/{len(jobs)}] FAILED, going on: {name}: {error}')
                continue
            seen[mark] = name
            games.append((inner, stored))
            rows.append({'source': name, 'archive': 'games/' + inner, **fields,
                         'windows_ce': report['windows_ce'], 'archive_bytes': len(blob),
                         'archive_sha256': hashlib.sha256(blob).hexdigest()})
            log(f'[{index}/{len(jobs)}] copied {name}')
        rows += [{'source': name, 'error': error} for name, error in failed]
        created = write_parts(output, games, rows) if games else []
    log('')
    missing = [title for product, title in WANTED.items() if product not in found]
    if missing:
        log('On the list but not found or not copied: ' + ', '.join(missing))
    if failed:
        log(f'{len(failed)} images could not be read:')
        for name, error in failed:
            log(f'  {name}: {error}')
    if not created:
        raise SystemExit('No listed game was copied, so no ZIP was written.')
    log(f'Copied {len(games)} discs. Upload every one of these files:')
    for path in created:
        log(f'  {path} ({path.stat().st_size / 1e6:.1f} MB)')
    return rows


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    root, output = Path(sys.argv[1]).expanduser().resolve(), Path(sys.argv[2]).expanduser().resolve()
    if not root.is_dir():
        raise SystemExit(f'{root} is not a folder.')
    output.mkdir(parents=True, exist_ok=True)
    if any(output.glob('Programs-*.zip')):
        raise SystemExit(f'{output} already holds Programs ZIPs; choose another folder.')
    collect(root, output, shutil.which('chdman'), lambda line: print(line, flush=True))


if __name__ == '__main__':
    main()
