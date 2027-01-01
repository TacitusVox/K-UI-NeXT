#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The few-tracks program collector on original synthetic images."""
import hashlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import zipfile

from games_fixture import DATA, SESSION, make_fixture, record
from test_library_startup_bundle import ROOT, add_root_records, patch

TOOL = ROOT / 'tools/kui-few-tracks-programs.py'


class FewTracks(unittest.TestCase):
    def test_only_listed_games(self):
        with tempfile.TemporaryDirectory() as folder:
            games, out = Path(folder) / 'My Games', Path(folder) / 'out.zip'
            for name, product in (('a', b'T40212N   '), ('b', b'T17726D 50'), ('c', b'OTHER-1   ')):
                make_fixture(games / name, title=name.encode())
                patch(games / name, 0, 64, product)
            add_root_records(games / 'a', record(b'SOF.BIN;1', SESSION + 22, DATA))
            (games / 'broken').mkdir()
            (games / 'broken/disc.gdi').write_text('not a gdi\n')
            before = {p: hashlib.sha256(p.read_bytes()).digest() for p in games.rglob('*') if p.is_file()}
            run = [sys.executable, '-B', str(TOOL), str(games), str(out)]
            done = subprocess.run(run, capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stderr)
            with zipfile.ZipFile(out) as archive:
                inner = [n for n in archive.namelist() if n.startswith('games/')]
                self.assertEqual(len(inner), 2, done.stdout)
                files = [zipfile.ZipFile(io.BytesIO(archive.read(n))).namelist() for n in inner]
            self.assertEqual(sum('SOF.BIN' in names for names in files), 1)
            self.assertTrue(all('1ST_READ.BIN' in names for names in files))
            self.assertEqual(before, {p: hashlib.sha256(p.read_bytes()).digest() for p in before})
            self.assertNotEqual(subprocess.run(run, capture_output=True).returncode, 0)


if __name__ == '__main__':
    unittest.main()
