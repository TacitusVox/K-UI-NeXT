#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Input confinement for the legacy standalone GDI helper, using synthetic sectors."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from games_fixture import DATA, RAW, SESSION, make_fixture

SCRIPT = Path(__file__).resolve().parents[1] / 'tools/kui-startup-bundle.py'
SPEC = importlib.util.spec_from_file_location('legacy_startup_bundle', SCRIPT)
bundle = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(bundle)


@unittest.skipUnless(os.open in os.supports_dir_fd and hasattr(os, 'O_NOFOLLOW'),
                     'Requires POSIX directory descriptors and no-follow opens')
class LegacyStartupBundleTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name)
        self.source = self.folder / 'disc'
        make_fixture(self.source)
        self.gdi = self.source / 'disc.gdi'
        self.track = self.source / 'track03.bin'
        self.output = self.folder / 'startup.zip'

    def run_cli(self):
        return subprocess.run([sys.executable, str(SCRIPT), str(self.gdi),
                               '--output', str(self.output)],
                              capture_output=True, text=True, timeout=10)

    def test_quoted_split_tracks_and_normalized_descriptor(self):
        data = self.track.read_bytes()
        self.track.write_bytes(data[:22 * RAW])
        (self.source / 'tail track.bin').write_bytes(data[22 * RAW:])
        text = self.gdi.read_text().replace('3\n', '4\n', 1)
        text += f'4 {SESSION + 22} 4 2352 "tail track.bin" 0\n'
        self.gdi.write_bytes(text.replace('\n', '\r\n').encode('utf-8-sig'))
        result = self.run_cli()
        self.assertEqual(result.returncode, 0, result.stderr)
        with zipfile.ZipFile(self.output) as archive:
            self.assertEqual(set(archive.namelist()),
                             {'IP.BIN', '1ST_READ.BIN', 'disc.gdi', 'startup-info.json'})
            self.assertEqual(archive.read('disc.gdi'), text.encode())
            boot = b''.join(data[i * RAW + 16:i * RAW + 16 + DATA] for i in (21, 22))
            self.assertEqual(archive.read('1ST_READ.BIN'), boot)
            report = json.loads(archive.read('startup-info.json'))
            self.assertEqual(report['boot_sha256'], hashlib.sha256(boot).hexdigest())

    def test_symlinked_inputs_and_fifos_do_not_publish(self):
        for path in (self.gdi, self.track, self.source / 'track02.raw'):
            original = path.rename(self.folder / path.name)
            for kind in ('symlink', 'fifo'):
                with self.subTest(path=path.name, kind=kind):
                    if kind == 'symlink':
                        path.symlink_to(original)
                    else:
                        os.mkfifo(path)
                    result = self.run_cli()
                    self.assertEqual(result.returncode, 1, result.stderr)
                    self.assertIn('Extraction stopped', result.stderr)
                    self.assertFalse(self.output.exists())
                    path.unlink()
            original.rename(path)

    def test_path_swaps_after_size_checks_cannot_redirect_reads(self):
        expected = bundle.extract(self.gdi)
        pending = {path.stat().st_ino: path for path in (self.gdi, self.track)}
        fstat = os.fstat

        def swap_after_check(fd):
            info = fstat(fd)
            path = pending.pop(info.st_ino, None)
            if path:
                path.rename(self.folder / path.name)
                path.write_bytes(b'unrelated replacement')
            return info

        with patch.object(os, 'fstat', swap_after_check):
            self.assertEqual(bundle.extract(self.gdi), expected)
        self.assertFalse(pending)

    def test_rejects_oversized_descriptor_and_out_of_directory_tracks(self):
        text = self.gdi.read_text()
        for invalid in (text.ljust(65537), text.replace('track03.bin', '../track03.bin'),
                        text.replace('track03.bin', str(self.track.resolve()))):
            self.gdi.write_text(invalid)
            with self.assertRaises(ValueError):
                bundle.extract(self.gdi)


if __name__ == '__main__':
    unittest.main()
