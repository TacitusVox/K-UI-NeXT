#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Worms Armageddon group tool on authored CE 2 images (no kernel bytes)."""
import copy
import hashlib
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest import mock
import zlib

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

    def test_another_sound_build(self):
        name = 'QUARTERBACK_CLUB_2000'
        self.assertEqual(worms.needed_kernels(name), {name})
        changed = bytearray(image(shift=-0x8000))
        changed[2048 + 0x5000 + 3 * 0x100 + 0x20] ^= 0x40  # its own dsound.dll
        changed = bytes(changed)
        rom = self.rom(changed)
        with self.assertRaisesRegex(ValueError, 'dsound.dll differs'):
            worms.derive(self.reference, rom, changed)
        with self.assertRaisesRegex(ValueError, 'needs the kernel'):
            worms.derive(self.reference, rom, changed, name)
        values = dict(worms.derive(self.reference, rom, changed, name, {name: rom}), kernel_sha256='00' * 32)
        self.assertEqual((values['sound'], 'core' in values), (name, False))
        self.assertIn('SOUND KUI_WINCE_CDDA_WORMS_SOUND_' + name, worms.emit('X', values))
        # Only dsound.dll may be another build: sndcore.dll stays the reference's.
        raw = bytearray(changed)
        raw[2048 + 0x5000 + 2 * 0x100 + 0x20] ^= 0x40
        rom = self.rom(bytes(raw))
        with self.assertRaisesRegex(ValueError, 'sndcore.dll differs'):
            worms.derive(self.reference, rom, bytes(raw), name, {name: rom})

    def test_missing_sound_dll_is_refused(self):
        raw = image()
        rom = self.rom(raw)
        del rom.modules['dsound.dll']
        with self.assertRaisesRegex(ValueError, 'no DirectSound'):
            worms.derive(self.reference, rom, raw)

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


class Nk:
    """An authored nk.exe: text with an entry function, its functions' records, a data block."""
    TEXT, ENTRY = 0x8c011000, 0x8c011040

    def __init__(self, entry_bytes, shift, stamp):
        grown = entry_bytes - 0x1c
        word = lambda *values: struct.pack('<%dI' % len(values), *values)
        self.header_address = 0x8c100000 + shift
        head = word(0, stamp, 0, 1, 0x50 + stamp % 7, 0, 0) + word(self.header_address, self.TEXT + 0x60 + grown,
                                                                 0x8c120000 + shift, 7, 0, 0, 0, 0, 0)
        entry = bytes([stamp]) * (entry_bytes - 4) + word(0x8c0121b0)
        tail = word(self.TEXT + 0x64 + grown, 0x8c120010 + shift, 9, 0x00090009)
        text = head + entry + tail
        records = word(self.ENTRY, entry_bytes // 2 - 2 << 8 | 0x40000003,
                       self.ENTRY + 0x20 + grown, 0x40000403)
        data = word(5, 0x8c120020 + shift)
        self.memory = {self.TEXT: text + bytes(0x200 - len(text)), 0x8c030000: records, 0x8c031000: data}
        directories = [(0, 0)] * 16
        directories[3], directories[6] = (0x20000, len(records)), (0x1000, 28)
        self.modules = {'nk.exe': dict(directories=directories, sections=[
            dict(rva=rva, virtual_bytes=len(loaded), stored_bytes=len(self.memory[address]), flags=0x60000020,
                 data_address=address, compressed=False)
            for rva, loaded, address in ((0x1000, text, self.TEXT), (0x20000, records, 0x8c030000),
                                         (0x22000, data, 0x8c031000))])}
        self.copies = [dict(source=0x8c031000, copied_bytes=8, total_bytes=8, destination=0x8c120000 + shift)]

    def address_read(self, address, count):
        base = next(b for b in self.memory if b <= address < b + len(self.memory[b]))
        return self.memory[base][address - base:address - base + count]

    def flip(self, address):
        base = next(b for b in self.memory if b <= address < b + len(self.memory[b]))
        data = bytearray(self.memory[base])
        data[address - base] ^= 1
        self.memory[base] = bytes(data)


class OwnNk:
    """An authored nk.exe of functions in a given order: (name, number, literals). A literal is
    a function's name, or an address of the data block at no shift."""
    TEXT, TABLE, DATA = 0x8c011000, 0x8c030000, 0x8c031000

    def __init__(self, functions, shift, moved={}):
        self.header = {'ram_start': 0x8c11f000 + shift}
        self.header_address = 0x8c100000 + shift
        # Numbered moves, a load and a nop for each literal, the return, the literals.
        self.at, at = {}, self.TEXT + 0x40
        for name, number, literals in functions:
            self.at[name] = at
            at += 4 * (4 + 2 * len(literals))
        text, records = bytearray(at - self.TEXT), b''
        for name, number, literals in functions:
            start, count = self.at[name] - self.TEXT, len(literals)
            loads = [0xd100 | (16 + 4 * count + 4 * i - (8 + 2 * i & ~3) - 4) // 4 for i in range(count)]
            code = [0xe000 | number] * 4 + loads + [0x0009] * count + [0x000b, 0x0009, 0x0009, 0x0009]
            pool = [self.at.get(v) or v + moved.get(v, shift) for v in literals]
            struct.pack_into('<%dH%dI' % (len(code), count), text, start, *code, *pool)
            size = 2 * len(code) + 4 * count
            records += struct.pack('<2I', self.at[name], (size // 2) << 8 | 0x40000003)
        data = struct.pack('<2I', self.header_address, 5)
        self.memory = {self.TEXT: bytes(text), self.TABLE: records, self.DATA: data}
        directories = [(0, 0)] * 16
        directories[3] = (0x20000, len(records))
        self.modules = {'nk.exe': dict(directories=directories, sections=[
            dict(rva=rva, virtual_bytes=len(self.memory[address]), stored_bytes=len(self.memory[address]),
                 flags=0x60000020, data_address=address, compressed=False)
            for rva, address in ((0x1000, self.TEXT), (0x20000, self.TABLE), (0x22000, self.DATA))])}
        self.copies = [dict(source=self.DATA, copied_bytes=8, total_bytes=8, destination=0x8c121c00 + shift)]

    address_read, flip = Nk.address_read, Nk.flip


class OtherBuilds(unittest.TestCase):
    """The rule for the older nk.exe build, and the places in each build's DLLs."""

    def older(self, shift=0x30000):
        rom = Nk(0x5c, shift, 3)
        entry = (Nk.ENTRY, 0x5c, hashlib.sha256(rom.address_read(Nk.ENTRY, 0x5c)).hexdigest(), 0x1c)
        self.enterContext(mock.patch.object(worms, 'OLDER_ENTRY', entry))
        return rom

    def test_older_nk(self):
        result = worms.compare_older_nk(Nk(0x1c, 0, 2), self.older())
        self.assertEqual(result, dict(shift=0x30000, differing=8, moved=3, moved_text=3, metadata=2))

    def test_any_other_change_is_refused(self):
        reference, rom = Nk(0x1c, 0, 2), self.older()
        worms.compare_older_nk(reference, rom)
        for section in rom.modules['nk.exe']['sections']:
            address = section['data_address']
            for at in range(address, address + section['virtual_bytes'], 4):
                # A link date or path length may be anything.
                if at in (Nk.TEXT + 4, Nk.TEXT + 16):
                    continue
                changed = copy.deepcopy(rom)
                changed.flip(at)
                with self.subTest(hex(at)), self.assertRaises(ValueError):
                    worms.compare_older_nk(reference, changed)
        changed = copy.deepcopy(rom)
        changed.modules['nk.exe']['sections'][1]['virtual_bytes'] += 4
        with self.assertRaisesRegex(ValueError, 'layout'):
            worms.compare_older_nk(reference, changed)

    HEAP, TAIL = 0x8c126410, 0x8c128c64

    def own(self, order='ACBE', shift=0x54000, moved={0x8c128c64: 0x53ffc}):
        functions = dict(A=(1, ['B', self.HEAP]), B=(2, [self.HEAP, self.TAIL]), C=(3, ['A']), D=(4, ['C']),
                         E=(5, ['A', self.HEAP]))
        return OwnNk([(name, *functions[name]) for name in order], shift, moved)

    def test_own_nk(self):
        reference, rom = self.own('ABCD', 0, {}), self.own()
        code = {name: rom.address_read(rom.at[name], 32 if name == 'E' else 0) for name in 'E'}
        reviewed = dict(functions={rom.at['E']: hashlib.sha256(code['E']).hexdigest()}, gone=(reference.at['D'],),
                        moved=((self.TAIL, self.TAIL + 4, 0x53ffc),))
        self.assertEqual(worms.compare_own_nk(reference, rom, reviewed),
                         dict(shift=0x54000, differing=3, moved=2, functions=3))
        # Any other instruction, address or function is refused.
        for at in range(rom.TEXT + 0x40, rom.TEXT + len(rom.memory[rom.TEXT]), 4):
            changed = copy.deepcopy(rom)
            changed.flip(at)
            with self.subTest(hex(at)), self.assertRaises(ValueError):
                worms.compare_own_nk(reference, changed, reviewed)
        for name, value in (('functions', {}), ('gone', ()), ('moved', ()),
                            ('moved', reviewed['moved'] + ((self.HEAP + 4, self.HEAP + 8, 0x54010),))):
            with self.subTest(name), self.assertRaises(ValueError):
                worms.compare_own_nk(reference, rom, dict(reviewed, **{name: value}))
        with self.assertRaises(ValueError):
            worms.compare_own_nk(reference, self.own('AACBE'), reviewed)
        rom.memory[rom.DATA] = bytes(8)
        with self.assertRaisesRegex(ValueError, 'ROM header pointer'):
            worms.compare_own_nk(reference, rom, reviewed)

    def test_own_build(self):
        name = 'SEGA_RALLY_2_JPN'
        self.assertEqual(worms.needed_kernels(name), {name})
        # The words the player and the loader use move with the data block.
        self.assertEqual(len(worms.nk_globals()), 10)
        for low, high, shift in worms.OWN_BUILDS[name]['moved']:
            self.assertFalse([word for word, at in worms.nk_globals().items() if low <= at < high])

    @staticmethod
    def code(crc):
        """32 authored bytes with this CRC32."""
        want = crc ^ 0xffffffff
        for _ in range(32):
            want = ((want ^ 0xedb88320) << 1 | 1 if want >> 31 else want << 1) & 0xffffffff
        return bytes(28) + struct.pack('<I', want ^ zlib.crc32(bytes(28)) ^ 0xffffffff)

    def sound(self, c, reloc):
        """Authored sound DLLs at the header's places."""
        base, memory = 0x01c00000, [bytearray(0xc000), bytearray(0x9000)]
        for table, slots in (('device', {4: 'addref', 8: 'device_release', 12: 'create_buffer', 24: 'cooperative'}),
                             ('buffer', {8: 'release', 12: 'get_caps', 16: 'get_position', 36: 'get_status',
                                         44: 'lock', 48: 'play', 52: 'position', 72: 'stop', 76: 'unlock'})):
            for at, name in slots.items():
                struct.pack_into('<I', memory[0], c['dsound_%s_vtable_rva' % table] + at, base + c['dsound_%s_rva' % name])
        struct.pack_into('<I', memory[0], c['dsound_create_rva'] + 0x40, base + c['dsound_singleton_rva'])
        for key, value in c.items():
            if key.endswith('_crc') and key.startswith(('dsound_', 'sndcore_')):
                rva = c[key[:-4] + '_rva']
                memory[key.startswith('sndcore_')][rva:rva + 32] = self.code(value)
        layouts = ([(0x1000, c['dsound_text_bytes']), (0x9000, 0x400), (0xa000, 0x610), (0xb000, c['dsound_reloc_bytes'])],
                   [(0x1000, c['sndcore_text_bytes']), (0x5000, c['sndcore_data_bytes']),
                    (0x7000, c['sndcore_pdata_bytes']), (0x8000, c['sndcore_reloc_bytes'])])
        for place, value in ((c['sndcore_release_rva'] + 0x60, c['sndcore_users_rva']), (0x2b58, c['sndcore_memory_rva']),
                             (c['sndcore_memory_table_rva'] + 16, c['sndcore_memory_free_rva'])):
            struct.pack_into('<I', memory[1], place, base + value)
        symbols = [dict(iat_rva=0x9000 + 4 * i, ordinal=100 + i) for i in range(8)]
        for name, ordinal in (('enter', 4), ('leave', 5)):
            symbols[(c['dsound_%s_iat_rva' % name] - 0x9000) // 4]['ordinal'] = ordinal
        return [dict(base=base, span=len(data), reloc=reloc, sections=layout[:4 if reloc else 3], memory=data,
                     read=lambda rva, count, data=data: bytes(data[rva:rva + count]),
                     imports=[dict(dll='COREDLL.dll', symbols=symbols)])
                for data, layout in zip(memory, layouts)]

    def test_sound_places(self):
        builds = [worms.contract(), worms.contract('KITAHEI_GOLD', 'KITAHEI_GOLD'),
                  worms.contract('KITAHEI_GOLD', 'EISEI_MEIJIN_III'), worms.contract('QUARTERBACK_CLUB_2000'),
                  worms.contract('SEGA_RALLY_2_JPN', 'SEGA_RALLY_2_JPN')]
        self.assertEqual([c['coredll_text_bytes'] for c in builds], [0x1a0ef, 0x2153f, 0x1a04f, 0x1a0ef, 0x12d46])
        critical = dict(enter=4, leave=5)
        for c in builds:
            for reloc in (False, True):
                worms.check_sound(*self.sound(c, reloc), c, critical)
                for other in builds:
                    if c['dsound_text_bytes'] != other['dsound_text_bytes']:
                        with self.assertRaises(ValueError):
                            worms.check_sound(*self.sound(c, reloc), other, critical)
        # Each value of the header is one that the check reads.
        for c in builds[1], builds[3], builds[4]:
            for key in c:
                if key.startswith(('dsound_', 'sndcore_')) and key not in ('dsound_toc', 'sndcore_toc'):
                    with self.subTest(key), self.assertRaises(ValueError):
                        worms.check_sound(*self.sound(c, True), dict(c, **{key: c[key] ^ 4}), critical)

    def test_records_of_the_other_builds(self):
        records = worms.header_values()
        for name, core in worms.OLDER_KERNELS.items():
            self.assertEqual((records[name]['sound'], records[name]['core']), (worms.OLDER, core))
            self.assertEqual(records[name]['kernel_sha256'], worms.CANDIDATES[name])
            self.assertEqual(records[name]['dsound_toc'] == 0, records[name]['sndcore_toc'] == 0)
        for name, sound in worms.OWN_SOUND.items():
            self.assertEqual((records[name]['sound'], 'core' in records[name]), (sound, False))
        for name in worms.OWN_BUILDS:
            self.assertEqual((records[name]['sound'], records[name]['core']), (name, name))
            self.assertEqual(records[name]['kernel_sha256'], worms.CANDIDATES[name])
        for name in set(records) - set(worms.OLDER_KERNELS) - set(worms.OWN_SOUND) - set(worms.OWN_BUILDS):
            self.assertNotIn('sound', records[name])


if __name__ == '__main__':
    unittest.main()
