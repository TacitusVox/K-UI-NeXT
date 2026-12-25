#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Worms Armageddon group tool on authored CE 2 images (no kernel bytes)."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import armada_ce_rom_audit  # noqa: E402
import wince_cdda_worms_kernels as worms  # noqa: E402
import wince_cdda_wwp_kernels as wwp  # noqa: E402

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
        # The authored DLLs hold no sound code; SoundContract covers that check.
        self.sound = mock.patch.object(worms, 'check_sound')
        self.sound.start()
        self.addCleanup(self.sound.stop)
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

    def test_another_sound_build(self):
        name = 'QUARTERBACK_CLUB_2000'
        changed = bytearray(image(shift=-0x8000))
        changed[2048 + 0x5000 + 3 * 0x100 + 0x20] ^= 0x40  # its own dsound.dll
        changed = bytes(changed)
        rom = self.rom(changed)
        with self.assertRaisesRegex(ValueError, 'dsound.dll differs'):
            worms.derive(self.reference, rom, changed)
        with self.assertRaisesRegex(ValueError, 'needs the kernel'):
            worms.derive(self.reference, rom, changed, name)
        values = dict(worms.derive(self.reference, rom, changed, name, rom), kernel_sha256='00' * 32)
        self.assertEqual(values['sound'], name)
        self.assertIn('SOUND KUI_WINCE_CDDA_WORMS_SOUND_' + name, worms.emit('X', values))
        self.assertEqual(worms.check_sound.call_args[0][1], worms.sound_contract(name, worms.SOUND_HEADER.read_text(), 'WORMS'))
        # Only dsound.dll may be another build: sndcore.dll stays the reference's.
        raw = bytearray(changed)
        raw[2048 + 0x5000 + 2 * 0x100 + 0x20] ^= 0x40
        rom = self.rom(bytes(raw))
        with self.assertRaisesRegex(ValueError, 'sndcore.dll differs'):
            worms.derive(self.reference, rom, bytes(raw), name, rom)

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
        self.assertNotIn('sound', record)


class SoundContract(unittest.TestCase):
    """check_sound on authored sound DLLs laid out by a build's own contract."""

    def dlls(self, contract):
        images = {}
        for name, data, pdata in (('dsound', 0x9000, 0xa000), ('sndcore', 0x5000, 0x7000)):
            base = 0x01d00000 if name == 'dsound' else 0x01e00000
            text = bytearray(contract[name + '_text_bytes'] + 3 & ~3)
            sections = [dict(rva=0x1000, virtual_bytes=contract[name + '_text_bytes'], data_address=base, stored_bytes=len(text)),
                        dict(rva=data, virtual_bytes=0x400 if name == 'dsound' else 0x1184),
                        dict(rva=pdata, virtual_bytes=contract[name + '_pdata_bytes'])]
            images[name + '.dll'] = (dict(nominal_virtual_base=base, sections=sections), text)
        module, text = images['dsound.dll']
        base = module['nominal_virtual_base']
        put = lambda rva, value: struct.pack_into('<I', text, rva - 0x1000, value)
        for at, rva in {4: 0x18dc, 8: 0x18e4, 12: 0x1924, 24: 0x1b08}.items():
            put(contract['dsound_device_vtable_rva'] + at, base + rva)
        for at, method in {8: 'release', 12: 'get_caps', 16: 'get_position', 36: 'get_status', 44: 'lock',
                           48: 'play', 52: 'position', 72: 'stop', 76: 'unlock'}.items():
            put(contract['dsound_buffer_vtable_rva'] + at, base + contract['dsound_%s_rva' % method])
        put(contract['dsound_create_rva'] + 0x40, base + contract['dsound_singleton_rva'])
        for name, methods in (('dsound', ('create', 'create_buffer', 'play', 'position')),
                              ('sndcore', ('entry', 'init', 'release'))):
            for method in methods:
                at = contract['%s_%s_rva' % (name, method)] - 0x1000
                contract['%s_%s_crc' % (name, method)] = wwp.crc32(images[name + '.dll'][1][at:at + 32])

        class ROM:
            modules = {name: module for name, (module, _) in images.items()}

            @staticmethod
            def address_read(address, count):
                return next(bytes(text[:count]) for module, text in images.values()
                            if module['nominal_virtual_base'] == address)
        return ROM, images

    def test_each_build(self):
        for build in (worms.REFERENCE_NAME, *worms.SOUND_BUILDS):
            contract = worms.sound_contract(build, worms.SOUND_HEADER.read_text(), 'WORMS')
            self.assertEqual(len(contract), 30)
            rom, images = self.dlls(contract)
            worms.check_sound(rom, contract, worms.SOUND_PLACES)
            text = images['dsound.dll'][1]
            for rva in (contract['dsound_buffer_vtable_rva'] + 48, contract['dsound_device_vtable_rva'] + 24,
                        contract['dsound_create_rva'] + 0x40, contract['dsound_play_rva'] + 28):
                with self.subTest(build=build, rva=hex(rva)):
                    text[rva - 0x1000] ^= 4
                    with self.assertRaises(ValueError):
                        worms.check_sound(rom, contract, worms.SOUND_PLACES)
                    text[rva - 0x1000] ^= 4
            other = dict(contract, dsound_text_bytes=contract['dsound_text_bytes'] + 0x10)
            with self.assertRaisesRegex(ValueError, 'sections'):
                worms.check_sound(rom, other, worms.SOUND_PLACES)


if __name__ == '__main__':
    unittest.main()
