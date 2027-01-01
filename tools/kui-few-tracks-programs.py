#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy only the startup files of the games in the few-tracks list.

Usage: python3 kui-few-tracks-programs.py /path/to/Games OUTPUT.zip
Keep this script beside kui-library-startup-bundle.py and
kui-cdda-startup-bundle.py. It finds the games by the product number in the
disc header, so folder names do not matter. Reads .gdi and .cue images; a .chd
is only named. Source images are read only, and no audio is copied.
"""
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import zipfile

# Product number (spaces and dashes removed) and extra program files wanted.
WANTED = {
    'T41405N': (), 'T9706N': (), 'T9706D50': (), 'T9709N': (), 'T9713D': (),
    'T9703N': (), 'T9703D50': (), 'T9712N': (), 'T15111N': (),
    'T40212N': ('SOF.BIN',), 'T17726D50': ('SOF.BIN',),
    'T36808N': (), 'T36808D05': (), '5103150': (), 'MK5108350': (), 'MK51083': (),
    'T9704N': (), 'T9704D50': (), 'MK51059': (), '36801N': (), 'T36801N': (),
    '36802D80': (), 'MK51025': (), 'T36807N': (), 'T44306N': (), 'T44305N': (),
}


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


def collect(root, destination, log=print):
    library = load()
    descriptors, others = library.find_images(root)
    found, rows = {}, []
    with tempfile.TemporaryDirectory(prefix='.kui-few-', dir=destination.parent) as work:
        staged = Path(work) / 'bundle.zip'
        with zipfile.ZipFile(staged, 'w', zipfile.ZIP_STORED) as archive:
            for index, descriptor in enumerate(descriptors, 1):
                name = descriptor.relative_to(root).as_posix()
                try:
                    header = library.peek_ip(descriptor)
                    product = key(header.get('product', ''))
                    if product not in WANTED:
                        continue
                    entries, report = library.disc.extract(descriptor)
                    listed = {item['path'] for item in report['inventory'] if not item['flags'] & 2}
                    extra = [path for path in WANTED[product] if path in listed]
                    if extra:
                        entries, report = library.disc.extract(descriptor, extra)
                    else:
                        entries, report = library.trim_optional(entries, report)
                    blob = library.game_zip(entries, report, library.compression())
                    inner = 'games/' + library.slug(index, header['product'], header['title']) + '.zip'
                    archive.writestr(inner, blob)
                except (OSError, ValueError, UnicodeError) as error:
                    rows.append({'source': name, 'error': str(error)})
                    log(f'NOT COPIED {name}: {error}')
                    continue
                found[product] = header['title']
                rows.append({'source': name, 'archive': inner, **header})
                log(f'copied {header["title"]} ({header["product"]})')
            archive.writestr('few-tracks.json', json.dumps(rows, indent=1) + '\n')
        if not found:
            raise SystemExit('None of the listed games was found as .gdi or .cue; no ZIP was written.')
        with destination.open('xb') as out, staged.open('rb') as source:
            while block := source.read(1 << 20):
                out.write(block)
    chds = [path for path in others if path.suffix.lower() == '.chd']
    if chds:
        log(f'{len(chds)} CHD images were not read.')
    log(f'Created {destination} with {sum("archive" in row for row in rows)} discs. Upload this one file.')
    return rows


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    root, destination = Path(sys.argv[1]).expanduser(), Path(sys.argv[2]).expanduser().resolve()
    if not root.is_dir() or not destination.parent.is_dir():
        raise SystemExit('The games folder or the output folder does not exist.')
    if destination.exists():
        raise SystemExit(f'{destination} already exists; choose another name.')
    collect(root, destination)


if __name__ == '__main__':
    main()
