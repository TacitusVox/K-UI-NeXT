#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import unittest
import wave
import zlib

ROOT = Path(__file__).resolve().parents[1]
MUSIC = ROOT / 'resources/music'
CHECKER = ROOT / 'build/music-asset-check'
ORIGINAL = 'resources/music/original_generator.py'
# Harbor Lights joined the rotation after 1.5 from K-UI NeXT's own generator.
DEMO = 'tools/generate_music_demo.py'
NEXT = 'tools/generate_next_music.py'
# Six songs the owner supplied already encoded on 26 December 2026.
SUPPLIED = 'supplied'
CLASSIC = 6

class MusicAssets(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads((MUSIC / 'manifest.json').read_text())
        cls.generated = tempfile.TemporaryDirectory(prefix='kui-original-music-')
        # The eight longer songs need NumPy and SciPy to re-render. Their
        # actual shipped bytes and predictor closure are always checked below.
        cls.rebuild_next = os.environ.get('KUI_REBUILD_NEXT_MUSIC') == '1'
        generators = ['tools/generate_menu_music.py']
        if cls.rebuild_next:
            generators.append(NEXT)
        for tool in generators:
            subprocess.run([sys.executable, str(ROOT / tool), '--adpcm', '--directory', cls.generated.name],
                           check=True, stdout=subprocess.DEVNULL)

    @classmethod
    def tearDownClass(cls):
        cls.generated.cleanup()

    def test_original_generator_and_recordings(self):
        manifest = self.manifest
        source = (MUSIC / 'original_generator.py').read_bytes()
        self.assertEqual(hashlib.sha256(source).hexdigest(), manifest['source_sha256'])
        blob = b'blob ' + str(len(source)).encode() + b'\0' + source
        self.assertEqual(hashlib.sha1(blob).hexdigest(), manifest['source_git_blob'])
        self.assertEqual([track['generator'] for track in manifest['tracks']], [ORIGINAL] * 5 + [DEMO] + [NEXT] * 8 + [SUPPLIED] * 6)
        for track in manifest['tracks']:
            with self.subTest(track=track['file']):
                if track['generator'] == SUPPLIED:
                    # No recording is kept; the card bytes are checked below.
                    self.assertNotIn('ogg', track)
                    self.assertNotIn('bytes', track)
                    self.assertEqual((track['channels'], track['sample_rate']), (1, 22050))
                    continue
                if track['generator'] == NEXT:
                    self.assertNotIn('ogg', track)
                    self.assertEqual((track['channels'], track['sample_bits'], track['sample_rate']), (1, 16, 22050))
                    self.assertEqual(track['bytes'], 44 + 2 * track['frames'])
                    if not self.rebuild_next:
                        continue
                path = Path(self.generated.name) / track['file']
                data = path.read_bytes()
                self.assertEqual(len(data), track['bytes'])
                if track['generator'] == ORIGINAL:
                    # 1.5 cards may still hold these WAVs as bundled fallbacks.
                    self.assertLessEqual(len(data), 2 * 1024 * 1024)
                self.assertEqual(hashlib.sha256(data).hexdigest(), track['sha256'])
                with wave.open(str(path), 'rb') as wav:
                    self.assertEqual(wav.getnchannels(), track['channels'])
                    self.assertEqual(wav.getsampwidth() * 8, track['sample_bits'])
                    self.assertEqual(wav.getframerate(), track['sample_rate'])
                    self.assertEqual(wav.getnframes(), track['frames'])
                    pcm = wav.readframes(wav.getnframes())
                    self.assertTrue(any(pcm))
                    self.assertEqual(len(pcm), track['frames'] * track['channels'] * 2)

    def test_adpcm_encodings(self):
        """Reproduce the card bytes and decode each loop independently."""
        for track in self.manifest['tracks']:
            with self.subTest(track=track['file']):
                entry = track['adpcm']
                self.assertEqual(entry['file'], Path(track['file']).stem + '-aica.wav')
                data = (MUSIC / entry['file']).read_bytes()
                self.assertEqual(len(data), entry['bytes'])
                self.assertEqual(hashlib.sha256(data).hexdigest(), entry['sha256'])
                self.assertEqual(f"{zlib.crc32(data):08x}", entry['crc32'])
                self.assertLessEqual(len(data), 2 * 1024 * 1024)
                frames = track['frames'] & ~1
                # An odd number of sample bytes is followed by one pad byte.
                pad = frames // 2 & 1
                self.assertEqual(len(data), 58 + frames // 2 + pad)
                if track['generator'] != SUPPLIED:
                    self.assertEqual(pad, 0)
                self.assertEqual(struct.unpack('<4sI8sIHHIIHHH4sII4sI', data[:58]), (
                    b'RIFF', len(data) - 8, b'WAVEfmt ', 18, 0x20, 1, 22050, 11025,
                    1, 4, 0, b'fact', 4, frames, b'data', frames // 2))
                reference = None
                if track['generator'] not in (NEXT, SUPPLIED) or self.rebuild_next:
                    self.assertEqual(data, (Path(self.generated.name) / entry['file']).read_bytes())
                    with wave.open(str(Path(self.generated.name) / track['file']), 'rb') as wav:
                        reference = struct.iter_unpack('<h', wav.readframes(frames))
                # Every possible join starts within 15 sample units of zero.
                self.assertEqual(data[58] & 7, 0)
                sample, step = 0, 127
                signal = noise = 0
                scales = (230, 230, 230, 230, 307, 409, 512, 614)
                for byte in data[58:58 + frames // 2]:
                    for nibble in (byte & 15, byte >> 4):
                        magnitude = nibble & 7
                        delta = step * (2 * magnitude + 1) >> 3
                        if delta > 32767:
                            self.fail("Delta may clip on the AICA")
                        sample += -delta if nibble & 8 else delta
                        sample = min(32767, max(-32768, sample))
                        step = min(24576, max(127, step * scales[magnitude] >> 8))
                        if reference is not None:
                            expected, = next(reference)
                            signal += expected * expected
                            noise += (sample - expected) ** 2
                        else:
                            signal += sample * sample
                # A second pass starts in exactly the initial predictor state.
                self.assertEqual((sample, step), (0, 127))
                self.assertGreater(signal, frames * 100 ** 2)  # reject near-silence
                if reference is not None:
                    self.assertGreater(signal, 100 * noise)  # at least 20 dB

    def test_legacy_ogg_encodings(self):
        """The fallback Oggs still decode to the corresponding recordings."""
        tracks = self.manifest['tracks'][:CLASSIC]
        pairs = []
        for track in tracks:
            with self.subTest(track=track['ogg']['file']):
                data = (MUSIC / track['ogg']['file']).read_bytes()
                self.assertEqual(len(data), track['ogg']['bytes'])
                self.assertEqual(hashlib.sha256(data).hexdigest(), track['ogg']['sha256'])
                self.assertLessEqual(len(data), 2 * 1024 * 1024)
                self.assertEqual(Path(track['ogg']['file']).stem, Path(track['file']).stem)
                pairs += [str(MUSIC / track['ogg']['file']), str(Path(self.generated.name) / track['file'])]
        self.assertTrue(CHECKER.exists(), 'build/music-asset-check is missing; run make test')
        result = subprocess.run([str(CHECKER), *pairs], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_runtime_filenames(self):
        tracks = self.manifest['tracks']
        source = (ROOT / 'src/apps/music.c').read_text()

        def names(array, length='KUI_MUSIC_TRACKS'):
            body = re.search(r'\b%s\[%s\]\s*=\s*\{(.*?)\};' % (array, length), source, re.S)
            self.assertIsNotNone(body, f"Missing bundled music array: {array}")
            return [name or None for name in re.findall(r'"([^"]+)"|\bNULL\b', body.group(1))]

        self.assertEqual(names('titles'), [track['title'] for track in tracks])
        self.assertEqual(names('adpcm_files'), [track['adpcm']['file'] for track in tracks])
        self.assertEqual(names('files', 'KUI_MUSIC_CLASSIC'), [track['ogg']['file'] for track in tracks[:CLASSIC]])
        self.assertEqual(names('legacy_files', 'KUI_MUSIC_CLASSIC'),
                         [t['file'] if t['generator'] == ORIGINAL else None for t in tracks[:CLASSIC]])
        header = (ROOT / 'include/kui/music.h').read_text()
        self.assertIn('#define KUI_MUSIC_TRACKS %du' % len(tracks), header)
        self.assertIn('#define KUI_MUSIC_CLASSIC %du' % CLASSIC, header)
        pins = (ROOT / 'src/apps/music_adpcm.h').read_text()
        self.assertEqual(re.findall(r'\{\s*(\d+)u,\s*0x([0-9a-f]{8})u,([01])u\}', pins),
                         [(str(t['adpcm']['bytes']), t['adpcm']['crc32'], str(t['frames'] // 2 & 1))
                          for t in tracks])

if __name__ == '__main__':
    unittest.main()
