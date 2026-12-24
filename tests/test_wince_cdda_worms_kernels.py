#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Worms Armageddon group tool on authored CE 2 images (no kernel bytes)."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import armada_ce_rom_audit  # noqa: E402
import wince_cdda_worms_kernels as worms  # noqa: E402

BASE, BODY = 0x8c010000, 0x8000
MODULES = ('nk.exe', 'coredll.dll', 'sndcore.dll', 'dsound.dll', 'wsegacd.dll')


def image(shift=0, header=0x4000, first=0, ram_end=0x8cef0000, marker=False):
    """A markerless image: nk.exe and the four DLLs, its data block at a shift."""
    body = bytearray(BODY)
    word = lambda at, *values: struct.pack_into('<%dI' % len(values), body, at, *values)
    if marker:
        body[0x40:0x44] = b'ECEC'
        word(0x44, BASE + header)
    data_block = BASE + 0x10000 + shift
    word(worms.WIN32_RECORD - BASE, 0x32336e57, 0x00900003, 0x8c01193c)
    word(worms.CALLBACK_SENTINEL - BASE, 0xffffffff)
    # An unrelated module first in the table moves the sound DLLs' entries.
    names = MODULES[:1] + ('extra.dll',) * first + MODULES[1:]
    word(header, 0, 0, BASE, BASE + BODY, len(names), BASE + 0x20000 + shift, BASE + 0x28000 + shift,
         ram_end, 1, BASE + 0x3000, 0, 0, 0, 0, 0, ram_end, 0x8d000000 - ram_end, 0, 0, 0, 0)
    word(0x3000, BASE + 0x3010, data_block, 4, 8)
    for i, name in enumerate(names):
        code, info, nominal = 0x5000 + i * 0x100, 0x6000 + i * 0x100, 0x01d00000 - i * 0x10000 - shift
        word(header + 84 + i * 32, 0, 0, 0, 0, BASE + info, BASE + info + 0x20, BASE + info + 0x90, nominal)
        body[info:info + len(name) + 1] = name.encode() + b'\0'
        struct.pack_into('<HHII', body, info + 0x20, 1, 0x2102, 0x1000, nominal)
        word(info + 0x34, 0x3000)
        word(info + 0x90, 0x40, 0x1000, 0x40, BASE + code, nominal + 0x1000, 0x60000020)
        word(code, 0x000b0009, data_block + 4, nominal + 0x1010, *([0x00090009] * 13))
        if name == 'nk.exe':
            word(code + 8, BASE + header)
    prefix = bytearray(2048)
    struct.pack_into('<5I', prefix, 16, 1, BASE & 0x7fffffff, 2048, BODY, BASE & 0x7fffffff)
    return bytes(prefix + body)


class WormsGroup(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix='kui-worms-group-')
        self.addCleanup(temp.cleanup)
        self.directory = Path(temp.name)
        recorded = dict(armada_ce_rom_audit.LEGACY_INVENTORY_HEADERS)
        self.addCleanup(armada_ce_rom_audit.LEGACY_INVENTORY_HEADERS.update, recorded)
        self.addCleanup(armada_ce_rom_audit.LEGACY_INVENTORY_HEADERS.clear)
        self.reference = self.rom(image())

    def rom(self, raw):
        path = self.directory / 'kernel.bin'
        path.write_bytes(raw)
        return worms.inventory(path, raw)

    def test_moved_kernel_and_record(self):
        raw = image(shift=0x10000, header=0x4400, first=1)
        values = worms.derive(self.reference, self.rom(raw), raw)
        self.assertEqual((values['data_shift'], values['romhdr']), (0x10000, BASE + 0x4400))
        self.assertEqual(values['coredll_toc'], BASE + 0x4400 + 84 + 2 * 32)
        self.assertEqual(values['dsound_toc'], BASE + 0x4400 + 84 + 4 * 32)
        self.assertEqual((values['nk_words_moved'], values['nk_words_differing']), (1, 1))
        values['kernel_sha256'] = bytes(range(32)).hex()
        name = 'KUI_WINCE_CDDA_WORMS_KERNEL_SYNTHETIC'
        text = worms.HEADER.read_text().replace(
            '#ifndef KUI_WINCE_CDDA_WORMS_KERNEL\n', '#define %s 99\n#ifndef KUI_WINCE_CDDA_WORMS_KERNEL\n' % name, 1)
        text = text.replace('#else\n#error', worms.emit('SYNTHETIC', values) + '#else\n#error', 1)
        recorded = worms.header_values(text)
        self.assertEqual(list(recorded), [*worms.header_values(), 'SYNTHETIC'])
        self.assertEqual(recorded['SYNTHETIC'],
                         {key: values[key] for key in worms.HEADER_KEYS + ('kernel_sha256',)})

    def test_negative_shift(self):
        raw = image(shift=-0x8000)
        values = dict(worms.derive(self.reference, self.rom(raw), raw), kernel_sha256='00' * 32)
        self.assertEqual(values['data_shift'], -0x8000)
        self.assertIn('DATA_SHIFT (-0x8000)', worms.emit('X', values))

    def test_marker_kernel_uses_its_marker(self):
        raw = image(marker=True)
        self.assertEqual(self.rom(raw).header_provenance, 'ECEC marker at body +0x40')

    def test_changed_module_is_refused(self):
        for index, name in enumerate(MODULES):
            raw = bytearray(image(shift=0x10000))
            raw[2048 + 0x5000 + index * 0x100 + 0x20] ^= 0x40
            with self.subTest(name), self.assertRaises(ValueError):
                worms.derive(self.reference, self.rom(bytes(raw)), bytes(raw))

    def test_word_explained_at_an_odd_offset_is_counted(self):
        raw = bytearray(image(shift=0x10000))
        raw[2048 + 0x5000 + 3 * 0x100 + 0x20] ^= 1
        values = worms.derive(self.reference, self.rom(bytes(raw)), bytes(raw))
        self.assertEqual(values['dll_words_straddled'],
                         {'coredll.dll': 0, 'sndcore.dll': 0, 'dsound.dll': 1, 'wsegacd.dll': 0})

    def test_other_ram_end_and_win32_record_are_refused(self):
        raw = image(ram_end=0x8cfd0000)
        with self.assertRaisesRegex(ValueError, 'RAM end'):
            worms.derive(self.reference, self.rom(raw), raw)
        raw = bytearray(image(shift=0x10000))
        raw[2048 + worms.WIN32_RECORD - BASE + 8] ^= 4
        with self.assertRaisesRegex(ValueError, 'Win32'):
            worms.derive(self.reference, self.rom(bytes(raw)), bytes(raw))

    def test_header_must_be_unique(self):
        raw = bytearray(image())
        raw[2048 + 0x7000:2048 + 0x7054] = raw[2048 + 0x4000:2048 + 0x4054]
        with self.assertRaisesRegex(ValueError, 'found 2'):
            worms.find_header(bytes(raw))
        with self.assertRaisesRegex(ValueError, 'found 0'):
            worms.find_header(bytes(4096))

    def test_reference_record_is_the_reviewed_kernel(self):
        record = worms.header_values()[worms.REFERENCE_NAME]
        self.assertEqual(record['kernel_sha256'], worms.REFERENCE_SHA256)
        self.assertEqual(record['romhdr'],
                         armada_ce_rom_audit.LEGACY_INVENTORY_HEADERS[worms.REFERENCE_SHA256])
        self.assertEqual(record['data_shift'], 0)


if __name__ == '__main__':
    unittest.main()
