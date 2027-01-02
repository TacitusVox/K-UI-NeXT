#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The collector of European discs on original synthetic images."""
import io
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

from games_fixture import SESSION, make_fixture, record
from test_library_startup_bundle import ROOT, add_root_records, patch

TOOL = ROOT / 'tools/kui-collect-european.py'
CHDMAN = shutil.which('chdman')
PROGRAM = 210 * 1024


class European(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.games, self.out = Path(temporary.name) / 'games', Path(temporary.name) / 'out'
        for name, product, region in (('a', b'T00001D 50', b'  E     '), ('z', b'T-8101D-50', b'  E     '),
                                      ('sent', b'T7014D  50', b'  E     '),
                                      ('sent2', b'T45002D-05', b'  E     '), ('us', b'T00002N   ', b' U      '),
                                      ('all', b'T00003M   ', b'JUE     '),
                                      # every region in the header: the product number, then the name, says Europe
                                      ('b', b'T00004D 50', b'JUE     '), ('c (Europe)', b'T00005    ', b'JUE     ')):
            make_fixture(self.games / name, title=b'TRICKSTYLE' if name == 'z' else name.encode())
            patch(self.games / name, 0, 64, product)
            patch(self.games / name, 0, 48, region)
        for track in sorted((self.games / 'z').glob('track*'))[-1:]:
            with track.open('ab') as data:          # room for the program
                data.write((b'\0' + b'\xff' * 10 + b'\0' + bytes(3) + b'\1' + bytes(2336)) * 120)
        add_root_records(self.games / 'z', record(b'RELEASE.BIN;1', SESSION + 22, PROGRAM))

    def collect(self):
        done = subprocess.run([sys.executable, '-B', str(TOOL), str(self.games), str(self.out)],
                              capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        found = []
        with zipfile.ZipFile(self.out / 'Programs-01.zip') as archive:
            self.assertTrue(json.loads(archive.read('programs.json'))['games'])
            for name in archive.namelist():
                if name.startswith('games/'):
                    with zipfile.ZipFile(io.BytesIO(archive.read(name))) as game:
                        found.append((game.read('IP.BIN')[64:74], {n: len(game.read(n)) for n in game.namelist()}))
        return found, done.stdout

    def check(self):
        found, log = self.collect()
        self.assertEqual([product for product, _ in found], [b'T-8101D-50', b'T00001D 50', b'T00004D 50', b'T00005    '], log)
        self.assertEqual(found[0][1].get('RELEASE.BIN'), PROGRAM, log)

    def test_gdi(self):
        self.check()

    @unittest.skipUnless(CHDMAN, 'chdman is not installed')
    def test_chd(self):
        for folder in list(self.games.iterdir()):
            subprocess.run([CHDMAN, 'createcd', '-i', str(folder / 'disc.gdi'),
                            '-o', str(self.games / f'{folder.name}.chd')], check=True, capture_output=True)
            shutil.rmtree(folder)
        self.check()


if __name__ == '__main__':
    unittest.main()
