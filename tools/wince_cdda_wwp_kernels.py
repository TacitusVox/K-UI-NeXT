#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Derive the placement of each kernel of World Party's CD music group from the kernel itself.

World Party's group is the kernels that carry the reviewed Worms World Party US
kernel's nk.exe and coredll.dll builds, with its sndcore.dll, dsound.dll and
wsegacd.dll or another reviewed build of them (SOUND_BUILDS)
(docs/evidence/world-party-kernel-contracts-2026-10-15.md,
docs/evidence/world-party-sound-contracts-2026-10-15.md,
docs/evidence/wince-cdda-wwp-sound-builds-2026-12-24.md). For each kernel this
checks that, and derives what include/kui/wince_cdda_wwp_kernels.h records:

- nk.exe: World Party's section layout and one data copy record with the same
  source and sizes. Every loaded word is World Party's or moved by exactly the
  shift of the kernel's data block (the copy destination's difference), except
  the ROM header pointer. Stored padding past a section's loaded size is not
  part of the kernel and is not compared;
- the four DLLs: World Party's section layout, and code equal apart from
  addresses that move with a module's base or with the data block. Their
  compressed data sections are compared by layout: the module checks what it
  reads of them at run time (its section records, the DirectSound object, the
  import entries by the code they reach). A kernel with another sound build is
  compared with that build's reviewed kernel for the three sound DLLs, which
  must be among the kernels given;
- the sound contract of include/kui/wince_cdda_wwp_sound.h: section sizes, the
  method tables' entries and the CRCs of the witnessed code, read from the kernel;
- the ROM header: its address, the CRC32 of its 84 bytes, RAM start and free,
  RAM end and the OEM globals. These are World Party's, so the pool and
  controller placements below RAM end hold unchanged, except for the kernels in
  OTHER_RAM_ENDS: their pool lies below their own RAM end, clear of K-UI's stage,
  or keeps World Party's place where that RAM end is higher (POOL_ENDS);
- the Win32 record and the callback sentinel, unchanged;
- the load prefix's and the body's CRC32 (the stage's admission), the size and
  the SHA-256.

The kernels in MANATEE_NAMES hold no dsound.dll: the game plays its sound through
Sega's MANATEE driver. Its module plays the CD music through that driver
(KUI_CE_CDDA_OUTPUT=manatee, docs/wince-cdda-manatee.md); the record has
mapledev.dll's ROM table entry in place of the two sound DLLs', which only the
game's process loads (game_module in tools/wince_cdda_bam4_kernels.py).

Kernels are private inputs: only their SHA-256 and the derived values are
written. Usage:
  wince_cdda_wwp_kernels.py --reference WWP.BIN NAME=KERNEL.BIN ... [--output JSON] [--check-header]
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from armada_ce_rom_audit import ROMInventory  # noqa: E402

HEADER = ROOT / 'include/kui/wince_cdda_wwp_kernels.h'
REFERENCE_SHA256 = '189719d8d3763284f74c5e66704710b9f9968118cb58aeb0a0844bd121a629ab'
NAMES = ('WORMS_WORLD_PARTY', 'DUCATI_WORLD', 'CHAMPIONSHIP_SURFER', 'NEXT_TETRIS_ONLINE',
         'RAILROAD_TYCOON_II', 'FOUR_BY_FOUR_EVOLUTION', 'STARLANCER', 'HIDDEN_AND_DANGEROUS',
         'HIDDEN_AND_DANGEROUS_PAL', 'ATARI_ANNIVERSARY', 'HOYLE_CASINO', 'BEAT_UP_A_MILLIONAIRE',
         'QBERT', 'TOMB_RAIDER_CHRONICLES', 'ARCADE_HITS_2', 'QUARTERBACK_CLUB_2001',
         'URBAN_CHAOS', 'SPIRIT_OF_SPEED_1937', 'HELLO_KITTY_COOKIES', 'NET_DE_PARA',
         'GUNSHIP_ELITE', 'MISS_MOONLIGHT', 'SNO_CROSS', 'RAINBOW_SIX', 'KISS_PSYCHO_CIRCUS',
         'NIGHTMARE_CREATURES_2', 'HUNDRED_SWORDS', 'HUNDRED_SWORDS_KEY_VERSION',
         'PRINCESS_MAKER_COLLECTION', 'YUKIGATARI', 'NEKORONDE', 'EVANGELION_TYPE_E',
         'EVANGELION_TYPE_C', 'KISS_PSYCHO_CIRCUS_PAL', 'NIGHTMARE_CREATURES_2_PAL',
         'TAXI_2_FRANCE', 'SNO_CROSS_PAL', 'GIANT_KILLERS', 'NEXT_TETRIS_PAL', 'RAINBOW_SIX_PAL')
# No DirectSound: the CD music plays through the game's own MANATEE driver.
MANATEE_NAMES = ('HUNDRED_SWORDS', 'HUNDRED_SWORDS_KEY_VERSION')
DLLS = ('coredll.dll', 'sndcore.dll', 'dsound.dll', 'wsegacd.dll')
RAM_END = 0x8cfd0000
OEM = (0x8cfd0000, 0x30000)
# RAM end and the OEM globals' bytes of the kernels that have their own.
OTHER_RAM_ENDS = {'QBERT': (0x8cad0000, 0x40000), 'TOMB_RAIDER_CHRONICLES': (0x8cdd0000, 0x30000),
                  'RAINBOW_SIX': (0x8c500000, 0x30000), 'RAINBOW_SIX_PAL': (0x8c500000, 0x30000),
                  'KISS_PSYCHO_CIRCUS': (0x8cff0000, 0x10000),
                  'KISS_PSYCHO_CIRCUS_PAL': (0x8cff0000, 0x10000)}
# The pool ends at RAM end, except where that lies above World Party's: K-UI's
# stage has its own end and its stack there, so the pool stays World Party's and
# Windows CE gives up the memory between the two as well.
POOL_ENDS = {'KISS_PSYCHO_CIRCUS': RAM_END, 'KISS_PSYCHO_CIRCUS_PAL': RAM_END}
# The sound builds other than World Party's: the reviewed kernel whose sound DLLs
# define each, its SHA-256, and the kernels that carry them.
SOUND_HEADER = ROOT / 'include/kui/wince_cdda_wwp_sound.h'
SOUND_DLLS = ('sndcore.dll', 'dsound.dll', 'wsegacd.dll')
SOUND_BUILDS = {
    'ARCADE_HITS_2': ('1e092410c41e493e6248b164f201873c16f24c2017d8e1ef830d7b62790b59a8',
                      ('ARCADE_HITS_2', 'QUARTERBACK_CLUB_2001', 'HELLO_KITTY_COOKIES', 'RAINBOW_SIX',
                       'NIGHTMARE_CREATURES_2')),
    'URBAN_CHAOS': ('10a7d074a1159aa2d235abbbd01801090b6677f8571a40385bab92f50206793c',
                    ('URBAN_CHAOS', 'SPIRIT_OF_SPEED_1937', 'NIGHTMARE_CREATURES_2_PAL', 'TAXI_2_FRANCE')),
    'NET_DE_PARA': ('6f6a72907071088aff4be2db799c5f3ce06a36d2dd1e077780426f9637d4cc8c', ('NET_DE_PARA',)),
    'GUNSHIP_ELITE': ('e6f4e1b3830e72767b5aa359ef888b1b52ec54c4bc02ec489428a22fad32f727',
                      ('GUNSHIP_ELITE', 'MISS_MOONLIGHT', 'PRINCESS_MAKER_COLLECTION', 'YUKIGATARI',
                       'NEKORONDE', 'EVANGELION_TYPE_E', 'EVANGELION_TYPE_C', 'GIANT_KILLERS', 'NEXT_TETRIS_PAL')),
    'SNO_CROSS': ('b68a732a30ce51452873455cd546d7fdb978ab2f1e09f88542a97e039d4dd5a7', ('SNO_CROSS', 'SNO_CROSS_PAL')),
    'KISS_PSYCHO_CIRCUS': ('0fe894cfd69748d1f6e63c5800815cd2cda000a899fc6bb3c49f60d9cd96bfb4',
                           ('KISS_PSYCHO_CIRCUS', 'KISS_PSYCHO_CIRCUS_PAL')),
}
POOL_BYTES, CONTROLLER_OFFSET, STAGE_BEGIN = 0x80000, 0x57000, 0x8ce00000
WIN32_RECORD, CALLBACK_SENTINEL = 0x8c011b20, 0x8c011aa4


def crc32(data):
    return zlib.crc32(data) & 0xffffffff


def loaded(rom, section):
    """The section's stored words that the kernel loads (not its stored padding)."""
    count = min(section['stored_bytes'], section['virtual_bytes']) // 4
    data = rom.address_read(section['data_address'], count * 4) if count else b''
    return struct.unpack('<%dI' % count, data)


def layout(module):
    return [(s['rva'], s['virtual_bytes'], s['flags']) for s in module['sections']]


def same_place(reference, rom, wa, wb):
    """Both words point at the same offset into a module of the same name and span."""
    for name, r_mod in reference.modules.items():
        k_mod = rom.modules.get(name)
        if not k_mod or r_mod['virtual_bytes'] != k_mod['virtual_bytes']:
            continue
        offset = (wa - r_mod['nominal_virtual_base']) & 0xffffffff
        if offset < r_mod['virtual_bytes'] and (wb - k_mod['nominal_virtual_base']) & 0xffffffff == offset:
            return True
    return False


def compare_nk(reference, rom, label="World Party's"):
    """label names the reference in refusals (another group's tool reuses this)."""
    r_nk, k_nk = reference.modules['nk.exe'], rom.modules['nk.exe']
    if [(s['rva'], s['virtual_bytes'], s['stored_bytes'], s['flags']) for s in r_nk['sections']] != \
       [(s['rva'], s['virtual_bytes'], s['stored_bytes'], s['flags']) for s in k_nk['sections']]:
        raise ValueError("nk.exe is not %s build (section layout differs)" % label)
    if len(reference.copies) != 1 or len(rom.copies) != 1:
        raise ValueError('Expected one kernel data copy record')
    r_copy, k_copy = reference.copies[0], rom.copies[0]
    if (k_copy['source'], k_copy['copied_bytes'], k_copy['total_bytes']) != \
       (r_copy['source'], r_copy['copied_bytes'], r_copy['total_bytes']):
        raise ValueError("The kernel data copy record's source or sizes differ from " + label)
    shift = (k_copy['destination'] - r_copy['destination']) & 0xffffffff
    if any(s['compressed'] for s in r_nk['sections'] + k_nk['sections']):
        raise ValueError('nk.exe has a compressed section')
    # World Party's nk.exe holds its ROM header's address in exactly one word.
    pointers = [(i, at) for i, s in enumerate(r_nk['sections'])
                for at, w in enumerate(loaded(reference, s)) if w == reference.header_address]
    if len(pointers) != 1:
        raise ValueError("%s nk.exe must hold one ROM header pointer, found %d" % (label, len(pointers)))
    differing = moved = 0
    for i, (r_sec, k_sec) in enumerate(zip(r_nk['sections'], k_nk['sections'])):
        k_words = loaded(rom, k_sec)
        for at, (wa, wb) in enumerate(zip(loaded(reference, r_sec), k_words)):
            if (i, at) == pointers[0]:
                if wb != rom.header_address:
                    raise ValueError("nk.exe's ROM header pointer is not the kernel's ROM header")
                continue
            if wa == wb:
                continue
            differing += 1
            if (wb - wa) & 0xffffffff != shift:
                raise ValueError('nk.exe word at rva %#x differs by more than the data block shift'
                                 % (r_sec['rva'] + 4 * at))
            moved += 1
    section, at = pointers[0]
    return dict(shift=shift if shift < 0x80000000 else shift - (1 << 32), differing=differing,
                moved=moved, romhdr_pointer_rva=r_nk['sections'][section]['rva'] + 4 * at)


def debug_stamp_rvas(module):
    """The TimeDateStamp words of a module's debug directory entries (PE directory 6,
    28-byte entries): link metadata, not code."""
    rva, size = module['directories'][6]
    return {rva + 28 * i + 4 for i in range(size // 28)}


def compare_dll(reference, rom, name, shift, label="World Party's", allow_stamps=False):
    """allow_stamps admits a different debug-directory TimeDateStamp (and only that
    word, located from the module's own debug directory), reported as 'stamps'.
    Words explained only by an address packed at an odd offset are counted as 'straddled'."""
    r_mod, k_mod = reference.modules[name], rom.modules.get(name)
    if k_mod is None:
        raise ValueError(name + ' is not in the kernel ROM')
    if layout(r_mod) != layout(k_mod) or r_mod['virtual_bytes'] != k_mod['virtual_bytes']:
        raise ValueError("%s is not %s build (section layout differs)" % (name, label))
    base_shift = (k_mod['nominal_virtual_base'] - r_mod['nominal_virtual_base']) & 0xffffffff
    stamps = (debug_stamp_rvas(r_mod) if allow_stamps and
              k_mod['directories'][6] == r_mod['directories'][6] else set())
    stamp_words = []

    def relocated(wa, wb):
        return ((wb - wa) & 0xffffffff in (base_shift, shift & 0xffffffff) or
                same_place(reference, rom, wa, wb))
    compared = straddled = 0
    for r_sec, k_sec in zip(r_mod['sections'], k_mod['sections']):
        if r_sec['compressed'] != k_sec['compressed']:
            raise ValueError(name + ' compresses a different section')
        if r_sec['compressed']:
            continue
        if r_sec['stored_bytes'] != k_sec['stored_bytes']:
            raise ValueError(name + ' stores a different amount of an uncompressed section')
        a, b = loaded(reference, r_sec), loaded(rom, k_sec)
        unexplained = []
        for at, (wa, wb) in enumerate(zip(a, b)):
            compared += 1
            if wa == wb or relocated(wa, wb):
                continue
            # An address packed at an odd offset straddles two aligned words.
            raw_a = struct.pack('<%dI' % len(a), *a)
            raw_b = struct.pack('<%dI' % len(b), *b)
            if any(0 <= 4 * at + d and 4 * at + d + 4 <= len(raw_a) and
                   relocated(struct.unpack_from('<I', raw_a, 4 * at + d)[0],
                             struct.unpack_from('<I', raw_b, 4 * at + d)[0])
                   for d in (-3, -2, -1, 1, 2, 3)):
                straddled += 1
                continue
            if r_sec['rva'] + 4 * at in stamps:
                stamp_words.append(dict(rva=r_sec['rva'] + 4 * at, reference=wa, kernel=wb))
                continue
            unexplained.append((wa, wb))
        if unexplained:
            raise ValueError("%s differs from %s in %d words" % (name, label, len(unexplained)))
    if not compared:
        raise ValueError(name + ' has no uncompressed code to compare')
    return dict(toc=k_mod['toc_address'], base=k_mod['nominal_virtual_base'],
                span=k_mod['virtual_bytes'], words_compared=compared, stamps=stamp_words,
                straddled=straddled)


def ram_layout(name):
    return OTHER_RAM_ENDS.get(name, (RAM_END, OEM[1]))


def pool_end(name):
    return POOL_ENDS.get(name, ram_layout(name)[0])


def pool_begin(name):
    return pool_end(name) - POOL_BYTES


def sound_build(name):
    return next((build for build, (_, kernels) in SOUND_BUILDS.items() if name in kernels), 'WORLD_PARTY')


def sound_contract(build, text=None):
    """The values the sound header gives for one build, without their KUI_WWP_CE_ prefix."""
    text = text if text is not None else SOUND_HEADER.read_text()
    match = re.search(r'#(?:el)?if KUI_WINCE_CDDA_WWP_SOUND == KUI_WINCE_CDDA_WWP_SOUND_' + build +
                      r'\n(.*?)\n#(?:elif|else)', text, re.S)
    if not match:
        raise ValueError('Sound header has no build ' + build)
    shared = re.sub(r'#if KUI_WINCE_CDDA_WWP_SOUND ==.*?#error[^\n]*\n#endif', '', text, flags=re.S)
    return {key.lower(): int(value, 16) for key, value in
            re.findall(r'#define KUI_WWP_CE_(\w+) (0x[0-9a-f]+)\n', shared + match.group(1) + '\n')}


def check_sound(rom, contract):
    """The kernel's sound DLLs have the header's section sizes, method tables and witnessed code."""
    def text(name):
        module = rom.modules[name]
        section = module['sections'][0]
        data = rom.address_read(section['data_address'], section['stored_bytes'])
        return module, (lambda rva, count: data[rva - section['rva']:rva - section['rva'] + count])
    c = contract
    dsound, ds = text('dsound.dll')
    sndcore, sn = text('sndcore.dll')
    if ([(s['rva'], s['virtual_bytes']) for s in dsound['sections']] !=
            [(0x1000, c['dsound_text_bytes']), (0x8000, 0x460), (0x9000, c['dsound_pdata_bytes'])] or
            [(s['rva'], s['virtual_bytes']) for s in sndcore['sections']] !=
            [(0x1000, c['sndcore_text_bytes']), (0x5000, 0x118c), (0x7000, c['sndcore_pdata_bytes'])]):
        raise ValueError("The sound DLLs' sections are not the sound header's")
    base = dsound['nominal_virtual_base']
    # IDirectSound: AddRef, Release, CreateSoundBuffer, SetCooperativeLevel; the
    # buffer's Release, GetCaps, GetCurrentPosition, GetStatus, Lock, Play,
    # SetCurrentPosition, Stop and Unlock (kui/armada_ce_live_sound.h).
    device = {4: 0x1a90, 8: 0x1a98, 12: c['dsound_create_buffer_rva'], 24: 0x1cc4}
    buffer = {8: 'release', 12: 'get_caps', 16: 'get_position', 36: 'get_status', 44: 'lock',
              48: 'play', 52: 'position', 72: 'stop', 76: 'unlock'}
    for table, slots in ((c['dsound_device_vtable_rva'], device),
                         (c['dsound_buffer_vtable_rva'],
                          {at: c['dsound_%s_rva' % method] for at, method in buffer.items()})):
        for at, rva in slots.items():
            if struct.unpack('<I', ds(table + at, 4))[0] != base + rva:
                raise ValueError('dsound.dll method table %#x slot %d is not %#x' % (table, at // 4, rva))
    # DirectSoundCreate finds the sound object through the holder's address.
    create = ds(c['dsound_create_rva'], 0x120)
    if struct.pack('<I', base + c['dsound_singleton_rva']) not in create:
        raise ValueError("dsound.dll's DirectSoundCreate does not use the header's object holder")
    for read, prefix, methods in ((ds, 'dsound_', ('create', 'create_buffer', 'play', 'position')),
                                  (sn, 'sndcore_', ('entry', 'init', 'release'))):
        for method in methods:
            rva = c['sndcore_release_rva'] if prefix == 'sndcore_' and method == 'release' else c[prefix + method + '_rva']
            if crc32(read(rva, 32)) != c[prefix + method + '_crc']:
                raise ValueError('%s%s code at %#x is not the reviewed code' % (prefix, method, rva))


def derive(reference, rom, raw, name=NAMES[0], sound_reference=None):
    nk = compare_nk(reference, rom)
    shift = nk['shift']
    for address, count in ((WIN32_RECORD, 3), (CALLBACK_SENTINEL, 1)):
        if rom.address_read(address, 4 * count) != reference.address_read(address, 4 * count):
            raise ValueError('The Win32 record or callback sentinel differs from World Party\'s')
    h = rom.header
    ram_end, oem_bytes = ram_layout(name)
    if (h['ram_end'], h['driver_globals_address'], h['driver_globals_bytes']) != (ram_end, ram_end, oem_bytes):
        raise ValueError("RAM end or OEM globals differ from World Party's: other pool placement")
    end = pool_end(name)
    if not h['ram_free'] < end - POOL_BYTES < end <= ram_end or end != RAM_END and end > STAGE_BEGIN:
        raise ValueError("The stream pool below this RAM end is not clear of the kernel and K-UI's stage")
    build = sound_build(name)
    manatee = name in MANATEE_NAMES
    if manatee:
        from wince_cdda_bam4_kernels import game_module
        if 'dsound.dll' in rom.modules:
            raise ValueError('dsound.dll is in the kernel ROM: a game with DirectSound')
        dlls = {dll: compare_dll(reference, rom, dll, shift) for dll in ('coredll.dll', 'wsegacd.dll')}
    elif build == 'WORLD_PARTY':
        dlls = {dll: compare_dll(reference, rom, dll, shift) for dll in DLLS}
    else:
        if sound_reference is None:
            raise ValueError("%s's sound build needs the kernel of %s" % (name, build))
        label = build + "'s"
        dlls = {'coredll.dll': compare_dll(reference, rom, 'coredll.dll', shift)}
        sound_shift = compare_nk(sound_reference, rom, label)['shift']
        dlls.update({dll: compare_dll(sound_reference, rom, dll, sound_shift, label) for dll in SOUND_DLLS})
    if not manatee:
        check_sound(rom, sound_contract(build))
    return dict(
        kernel_bytes=len(raw), prefix_crc=crc32(raw[:2048]), body_crc=crc32(raw[2048:]),
        data_shift=shift, nk_words_differing=nk['differing'], nk_words_moved=nk['moved'],
        romhdr=rom.header_address, romhdr_crc=crc32(rom.address_read(rom.header_address, 84)),
        ram_start=h['ram_start'], ram_free=h['ram_free'], ram_end=h['ram_end'],
        **({'oem_bytes': oem_bytes} if ram_end != RAM_END else {}),
        **({'pool_end': end} if name in POOL_ENDS else {}),
        coredll_toc=dlls['coredll.dll']['toc'],
        **({'sndcore_toc': 0, 'dsound_toc': 0, 'mapledev_toc': game_module(rom)} if manatee else
           {'sndcore_toc': dlls['sndcore.dll']['toc'], 'dsound_toc': dlls['dsound.dll']['toc']}),
        dll_bases={dll: dlls[dll]['base'] for dll in DLLS if dll in dlls},
        dll_words_compared={dll: dlls[dll]['words_compared'] for dll in DLLS if dll in dlls},
        **({'sound': build} if build != 'WORLD_PARTY' else {}))


HEADER_KEYS = ('data_shift', 'romhdr', 'romhdr_crc', 'ram_start', 'ram_free', 'coredll_toc',
               'sndcore_toc', 'dsound_toc', 'kernel_bytes', 'prefix_crc', 'body_crc')
RAM_END_KEYS = ('ram_end', 'oem_bytes')  # in the records of OTHER_RAM_ENDS only
POOL_END_KEYS = ('pool_end',)  # in the records of POOL_ENDS only


def header_values(text=None):
    """The values the header records for each kernel."""
    text = text if text is not None else HEADER.read_text()
    out = {}
    for name in NAMES:
        macro = 'KUI_WINCE_CDDA_WWP_KERNEL_' + name
        match = re.search(r'#(?:el)?if KUI_WINCE_CDDA_WWP_KERNEL == ' + macro +
                          r'\n(.*?)(?=\n#(?:elif|else|endif))', text, re.S)
        if not match:
            raise ValueError('Header has no block for ' + name)
        block = match.group(1)
        values = {}
        for key, value in re.findall(r'#define KUI_WINCE_CDDA_WWP_(\w+) \(?(-?(?:0x[0-9a-f]+|\d+))\)?\n', block + '\n'):
            values[key.lower()] = int(value, 0)
        sha = re.search(r'#define KUI_WINCE_CDDA_WWP_SHA256_BYTES \\\n(.*?)(?:\n(?!\s)|\Z)', block, re.S)
        if not sha:
            raise ValueError('Header block for %s has no SHA-256' % name)
        sound = re.search(r'#define KUI_WINCE_CDDA_WWP_SOUND KUI_WINCE_CDDA_WWP_SOUND_(\w+)\n', block + '\n')
        if sound:
            values['sound'] = sound.group(1)
        values['kernel_sha256'] = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', sha.group(1))).hex()
        out[name] = values
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--controller', metavar='NAME', help="print the stream controller's address for NAME's module")
    parser.add_argument('--reference', type=Path, help="World Party US 0WINCEOS.BIN")
    parser.add_argument('kernels', nargs='*', help='NAME=PATH, NAME one of ' + ', '.join(NAMES[1:]))
    parser.add_argument('--output', type=Path)
    parser.add_argument('--check-header', action='store_true')
    args = parser.parse_args()
    if args.controller:
        if args.controller not in header_values():
            parser.error('Unknown World Party group kernel ' + args.controller)
        print('%#010x' % (pool_begin(args.controller) + CONTROLLER_OFFSET))
        return
    if not args.reference:
        parser.error('--reference is required')
    reference_raw = args.reference.read_bytes()
    if hashlib.sha256(reference_raw).hexdigest() != REFERENCE_SHA256:
        parser.error('--reference is not the reviewed World Party US kernel')
    reference = ROMInventory(args.reference)
    inputs = [(NAMES[0], args.reference)] + [tuple(item.split('=', 1)) for item in args.kernels]
    report = {'schema': 'kui.wince.cdda-wwp-kernels.v1', 'reference': NAMES[0],
              'reference_sha256': REFERENCE_SHA256, 'kernels': {}}
    sound_references = {}
    for name, path in inputs:
        if name in SOUND_BUILDS:
            if hashlib.sha256(Path(path).read_bytes()).hexdigest() != SOUND_BUILDS[name][0]:
                parser.error('%s is not the reviewed kernel of its sound build' % name)
            sound_references[name] = ROMInventory(Path(path))
    for name, path in inputs:
        if name not in NAMES:
            parser.error('Unknown World Party group kernel ' + name)
        raw = Path(path).read_bytes()
        values = derive(reference, ROMInventory(Path(path)), raw, name,
                        sound_references.get(sound_build(name)))
        values['kernel_sha256'] = hashlib.sha256(raw).hexdigest()
        report['kernels'][name] = values
        print('%-26s %s shift %+#8x  ROMHDR %08x crc %08x  TOCs %08x %08x %08x  nk.exe words moved %d of %d'
              % (name, values['kernel_sha256'][:12], values['data_shift'], values['romhdr'],
                 values['romhdr_crc'], values['coredll_toc'], values['sndcore_toc'], values['dsound_toc'],
                 values['nk_words_moved'], values['nk_words_differing']))
    if args.check_header:
        recorded = header_values()
        for name, values in report['kernels'].items():
            want = {key: values[key] for key in HEADER_KEYS + (RAM_END_KEYS if name in OTHER_RAM_ENDS else ()) +
                    (POOL_END_KEYS if name in POOL_ENDS else ()) +
                    (('mapledev_toc',) if name in MANATEE_NAMES else ())}
            want['kernel_sha256'] = values['kernel_sha256']
            if 'sound' in values:
                want['sound'] = values['sound']
            if recorded[name] != want:
                raise SystemExit('Header values for %s differ: %s against %s' % (name, recorded[name], want))
        print('Header agrees with the kernels')
    if args.output:
        args.output.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
