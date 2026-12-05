#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 103 (PAGE): its auxiliary's linker script is the shared one with lines
added, and its worker's script is the compact one with one symbol.

src/loader/toy_cdda_page_aux.ld must hold every line of
src/loader/native_readahead_aux.ld, in order and unchanged; what it adds is
listed, so that a change to the shared script which this one did not follow
fails here.
"""
import difflib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
ADDED = 16


def main():
    base = (ROOT / 'src/loader/native_readahead_aux.ld').read_text().splitlines()
    page = (ROOT / 'src/loader/toy_cdda_page_aux.ld').read_text().splitlines()
    added = []
    for line in difflib.ndiff(base, page):
        if line.startswith('- '):
            raise AssertionError('The PAGE script lacks a line of the shared script: ' + line[2:])
        if line.startswith('+ '):
            added.append(line[2:])
    if len(added) != ADDED:
        raise AssertionError('The PAGE script adds %d lines, not %d' % (len(added), ADDED))
    text = '\n'.join(added)
    for needed in ('front PT_LOAD FLAGS(5);', '__native_ra_front_bytes = 0x1000;',
                   '. = 0x8c421000 - __native_ra_front_bytes;',
                   '.front : { KEEP(*(.native_ra_front)) *(.native_ra_front_code) } :front',
                   '_kui_toy_cdda_page_probe == ADDR(.front)',
                   '__native_ra_extra_code == 0x3900 && __native_ra_stack_bytes == 0x700',
                   'SIZEOF(.front) > 0 && . <= 0x8c421000'):
        if needed not in text:
            raise AssertionError('The PAGE script lacks: ' + needed)
    worker = [line for line in (ROOT / 'src/loader/toy_cdda_page_worker.ld').read_text().splitlines()
              if line and not line.lstrip().startswith(('/*', '*'))]
    if worker != ['__kui_toy_cdda_page_worker_layout = 1;',
                  'INCLUDE src/loader/vmu_native_background_compact.ld']:
        raise AssertionError('The PAGE worker script is not the compact one with its one symbol')
    print('PASS Test 103 PAGE scripts: the auxiliary script is the shared one plus %d lines; '
          'the worker script is the compact one plus its symbol' % ADDED)


if __name__ == '__main__':
    sys.exit(main())
