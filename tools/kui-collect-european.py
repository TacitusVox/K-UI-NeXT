#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy the startup programs of every European disc that K-UI has not read yet.

Usage: python3 kui-collect-european.py GAMES_FOLDER OUTPUT_FOLDER

For the list of European games that ask for a 50 Hz picture. It takes every
disc whose header names Europe and not the US, except the ones sent before.
Keep this script beside kui-collect-programs.py, which does the work, and its
two helpers. Reads .chd, .gdi and .cue images. Source images are read only, and
no audio, movie or picture is copied. Rogue Spear and TrickStyle come first, so
Programs-01.zip alone already helps.
"""
import importlib.util
from pathlib import Path
import sys

FIRST = ('T45002D05', 'TRICKSTYLE', 'TRICK-STYLE')
# A boot file smaller than this may only load another program of the disc.
LOADER_BYTES = 400 * 1024
PROGRAM_BYTES = (200 * 1024, 8 * 1024 * 1024)
PROGRAMS = 4


def load():
    path = Path(__file__).resolve().with_name('kui-collect-programs.py')
    if not path.is_file():
        raise SystemExit(f'{path.name} must be in the same folder as this script')
    spec = importlib.util.spec_from_file_location('kui_collect_programs', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


base = load()
SENT = frozenset(base.WANTED)
base.WANTED = {'T45002D05': 'Rogue Spear (PAL)'}
find_header, take_bundle, put_parts = base.header, base.bundle, base.write_parts


def european(fields):
    region = fields.get('region', '').upper()
    return 'E' in region and 'U' not in region and base.key(fields['product']) not in SENT


def header(path, work, chdman):
    fields, error = find_header(path, work, chdman)
    if fields and not error and european(fields):
        base.WANTED.setdefault(base.key(fields['product']), f"{fields['title']} ({fields['product']})")
    return fields, error


def followers(report):
    """Programs in the disc's root that a small boot file may start."""
    files = {item['path']: item for item in report['inventory'] if not item['flags'] & 2}
    boot = report['boot_path']
    if report['windows_ce'] or files[boot]['bytes'] >= LOADER_BYTES:
        return ()
    low, high = PROGRAM_BYTES
    names = [name for name, item in files.items()
             if '/' not in name and name != boot and name.upper().endswith(('.BIN', '.PRG', '.ELF')) and
             low <= item['bytes'] <= high]
    return tuple(sorted(names, key=lambda name: (-files[name]['bytes'], name))[:PROGRAMS])


def bundle(descriptor, product):
    _, report = base.disc.extract(descriptor)
    base.EXTRA[product] = followers(report)
    return take_bundle(descriptor, product)


def write_parts(output, games, rows):
    def last(game):
        name = game[0].upper()
        return not any(word in name or word in base.key(name) for word in FIRST)
    return put_parts(output, sorted(games, key=last), rows)


base.header, base.bundle, base.write_parts = header, bundle, write_parts

if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    base.main()
