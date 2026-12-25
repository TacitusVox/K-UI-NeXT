#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Collect a launcher disc's game program and its settings file by name.

Usage:
  python3 kui-launcher-files-bundle.py "/path/to/disc.gdi" RELEASE.BIN GINSU.INI
  python3 kui-launcher-files-bundle.py "/path/to/disc.cue" SPACERACE.BIN

Put this file beside kui-cdda-startup-bundle.py. It reads the disc's file
list, finds every file whose name matches (in any folder, any letter case),
and asks kui-cdda-startup-bundle.py to include them. The ZIP also holds the
disc header, the boot file and the full file list, as that helper always
does. Source tracks are read only. Audio tracks are never opened.
"""
import argparse
import importlib.util
import os
from pathlib import Path
import sys


def load_helper():
    here = Path(__file__).resolve().parent
    path = here / 'kui-cdda-startup-bundle.py'
    if not path.is_file():
        sys.exit(f'Put kui-cdda-startup-bundle.py beside this script ({here}).')
    spec = importlib.util.spec_from_file_location('kui_cdda_startup_bundle', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('descriptor', type=Path, help='The disc .gdi or .cue')
    parser.add_argument('names', nargs='+', help='File names to collect, e.g. RELEASE.BIN')
    parser.add_argument('--output', type=Path,
                        help='New ZIP name (default: <disc name>-launcher-files.zip)')
    args = parser.parse_args()
    helper = load_helper()
    output = args.output or Path(f'{args.descriptor.stem}-launcher-files.zip')
    try:
        if os.path.lexists(output):
            raise ValueError(f'{output} already exists; choose a new --output name')
        _, report = helper.extract(args.descriptor, [])
        wanted = {name.upper() for name in args.names}
        found = sorted(item['path'] for item in report['inventory']
                       if not item.get('flags', 0) & 2
                       and item['path'].rsplit('/', 1)[-1].upper() in wanted)
        seen = {path.rsplit('/', 1)[-1].upper() for path in found}
        missing = sorted(wanted - seen)
        if missing:
            raise ValueError('Not on this disc: ' + ', '.join(missing))
        print('Found: ' + ', '.join(found))
        entries, report = helper.extract(args.descriptor, found)
        helper.write_bundle(output, entries, report)
        print(f'Created {output.resolve()} ({output.stat().st_size:,} bytes)')
        print('Send this ZIP back. Source tracks were read only.')
    except (OSError, ValueError, UnicodeError) as error:
        sys.exit(f'Stopped: {error}')


if __name__ == '__main__':
    main()
