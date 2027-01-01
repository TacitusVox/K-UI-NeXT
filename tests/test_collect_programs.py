#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The program collector on original synthetic GDI and CHD images."""
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile

from games_fixture import DATA, SESSION, make_fixture, record
from test_library_startup_bundle import ROOT, add_root_records, patch

TOOL = ROOT / 'tools/kui-collect-programs.py'
CHDMAN = shutil.which('chdman')


class Collect(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name)
        self.games, self.out = self.folder / 'My Games', self.folder / 'out'
        for name, product in (('a', b'T40212N   '), ('b', b'T17726D 50'), ('c', b'OTHER-1   ')):
            make_fixture(self.games / name, title=name.encode())
            patch(self.games / name, 0, 64, product)
        add_root_records(self.games / 'a', record(b'SOF.BIN;1', SESSION + 22, DATA))

    def run_tool(self, path=None):
        environment = dict(os.environ, **({'PATH': path} if path else {}))
        return subprocess.run([sys.executable, '-B', str(TOOL), str(self.games), str(self.out)],
                              capture_output=True, text=True, env=environment)

    def bundles(self):
        with zipfile.ZipFile(self.out / 'Programs-01.zip') as archive:
            rows = json.loads(archive.read('programs.json'))['games']
            inner = {}
            for name in archive.namelist():
                if name.startswith('games/'):
                    with zipfile.ZipFile(io.BytesIO(archive.read(name))) as game:
                        inner[game.read('IP.BIN')[64:74]] = {n: game.read(n) for n in game.namelist()
                                                             if n not in ('startup-info.json', 'disc.gdi')}
        return inner, rows

    def to_chd(self):
        for name in 'abc':
            subprocess.run([CHDMAN, 'createcd', '-i', str(self.games / name / 'disc.gdi'),
                            '-o', str(self.games / f'{name}.chd')], check=True, capture_output=True)
            shutil.rmtree(self.games / name)
        (self.games / 'bad.chd').write_bytes(b'not a chd')

    def test_gdi(self):
        (self.games / 'broken').mkdir()
        (self.games / 'broken/disc.gdi').write_text('not a gdi\n')
        done = self.run_tool()
        self.assertEqual(done.returncode, 0, done.stderr)
        inner, _ = self.bundles()
        self.assertEqual(set(inner), {b'T40212N   ', b'T17726D 50'})
        self.assertIn('SOF.BIN', inner[b'T40212N   '])
        self.assertIn('1 images could not be read', done.stdout)
        self.assertNotEqual(self.run_tool().returncode, 0)

    @unittest.skipUnless(CHDMAN, 'chdman is not installed')
    def test_chd_same_as_gdi(self):
        self.run_tool()
        expected, _ = self.bundles()
        shutil.rmtree(self.out)
        self.to_chd()
        before = {p: hashlib.sha256(p.read_bytes()).digest() for p in self.games.iterdir()}
        done = self.run_tool()
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual(self.bundles()[0], expected)
        self.assertIn('bad.chd', done.stdout)
        self.assertEqual([p.name for p in self.out.iterdir()], ['Programs-01.zip'])
        self.assertEqual(before, {p: hashlib.sha256(p.read_bytes()).digest() for p in self.games.iterdir()})

    @unittest.skipUnless(CHDMAN, 'chdman is not installed')
    def test_unpacks_one_disc_when_reading_fails(self):
        self.run_tool()
        expected, _ = self.bundles()
        shutil.rmtree(self.out)
        self.to_chd()
        tools = self.folder / 'bin'
        tools.mkdir()
        # Answers the header read of one sector and refuses every larger one.
        (tools / 'chdman').write_text(
            '#!/bin/sh\ncase "$*" in extractraw*"-ib 2448") ;; extractraw*) exit 1;; esac\n'
            f'exec {CHDMAN} "$@"\n')
        (tools / 'chdman').chmod(0o755)
        done = self.run_tool(f'{tools}:{os.environ["PATH"]}')
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual(self.bundles()[0], expected, done.stdout)
        self.assertEqual([p.name for p in self.out.iterdir()], ['Programs-01.zip'])

    def test_says_when_chdman_is_missing(self):
        (self.games / 'x.chd').write_bytes(b'')
        empty = self.folder / 'empty'
        empty.mkdir()
        done = self.run_tool(str(empty))
        self.assertNotEqual(done.returncode, 0)
        self.assertIn('apt install mame-tools', done.stderr)


if __name__ == '__main__':
    unittest.main()
