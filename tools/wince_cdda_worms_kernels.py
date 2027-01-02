#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Derive the placement of each kernel of Worms Armageddon's CD music group from the kernel itself.

Worms Armageddon's group is the Windows CE 2 kernels that carry the reviewed
Worms Armageddon US kernel's nk.exe build and its coredll.dll, sndcore.dll,
dsound.dll and wsegacd.dll with its RAM end. The method is World Party's
group's (tools/wince_cdda_wwp_kernels.py), with three differences of CE 2:

- these kernels have no ECEC marker, so the ROM header is found by its
  structure (find_header: the rule of docs/evidence/wince-kernel-ram-layouts-
  2026-11-21.json), which must match at exactly one address;
- the RAM end is 0x8cef0000 with 0x110000 bytes of OEM globals above it, so
  the stream pool is Worms Armageddon's, 0x8ce70000;
- the Win32 record and the callback sentinel are at the CE 2 addresses.

NFL Quarterback Club 2000's dsound.dll is another reviewed build (OWN_SOUND):
it is compared with the reviewed kernel of that build instead.

The kernels in OLDER_KERNELS carry an older build of the same system
(docs/evidence/wince-cdda-worms-older-build-2026-12-25.md). Their nk.exe must
be Worms Armageddon's after a longer entry function (compare_older_nk); their
DLLs are compared with the reviewed kernel of each build, which must be among
the kernels given. Two of them hold no sound DLL: theirs are the files on the
disc (--disc-dlls), known by SHA-256.

The kernels in MANATEE_NAMES hold no dsound.dll, and no file on their discs is
one: the game plays its sound through Sega's MANATEE driver. Its module plays
the CD music through that driver (KUI_CE_CDDA_OUTPUT=manatee,
docs/wince-cdda-manatee.md); the record has mapledev.dll's ROM table entry in
place of the two sound DLLs', which only the game's process loads
(game_module in tools/wince_cdda_bam4_kernels.py).

The kernels in OWN_BUILDS carry their own link of nk.exe and of every DLL
(docs/evidence/wince-cdda-worms-sega-rally-2-jpn-2026-12-25.md). Their nk.exe
must have Worms Armageddon's functions but for the reviewed ones, which are named
by the SHA-256 of their code, and every address in them must move as reviewed
(compare_own_nk). Each defines its DLL builds itself, as OWN_SOUND's.

For every kernel the values of include/kui/wince_cdda_worms_dlls.h are read
back from its own DLLs (check_sound, check_core).

A record goes into include/kui/wince_cdda_worms_kernels.h only from this
tool's --emit output. Kernels are private inputs: only their SHA-256 and the
derived values are written. Usage:
  wince_cdda_worms_kernels.py --reference WORMS.BIN NAME=KERNEL.BIN ...
      [--disc-dlls DIRECTORY] [--emit] [--output JSON] [--check-header]
"""
import argparse
import collections
import difflib
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import armada_ce_rom_audit  # noqa: E402
from armada_pe_audio_audit import PE  # noqa: E402
from wince_cdda_bam4_kernels import game_module  # noqa: E402
from wince_cdda_wwp_kernels import (DLLS, HEADER_KEYS, compare_dll, compare_nk, crc32,  # noqa: E402
                                    loaded)

HEADER = ROOT / 'include/kui/wince_cdda_worms_kernels.h'
LABEL = "Worms Armageddon's"
REFERENCE_NAME = 'WORMS_ARMAGEDDON'
REFERENCE_SHA256 = '39b80e305947056551318bb65529cccc886021be60406c06f3110f7fe03bf571'
# The library's kernels with this DirectSound and nk.exe build and CD music
# (docs/evidence/wince-universal-scope-2026-11-17.json). A name admits only its
# own file; the comparison below decides whether that file joins the group.
CANDIDATES = {
    'SEGA_RALLY_2': '018e747e54e5452bab05770b56a5ffa20330cdc1fb898840836a5ddae8d947b3',
    'SEGA_RALLY_2_PAL': 'bbea2717ffdb59c8ea4b3bea3b51e3cba79e676ec0303e76e05dea298ed7d5f9',
    'SEGA_RALLY_2_PAL_B': '085f114ce0c7468b9bbb6d2e8263269f45f0d76db81a10bc0d54ffb73a2d878c',
    'SPACE_GRIFFON': '562da08daac5c92b2677fee6441d9a3bb515cedda1654d7d5c5b59f386908a0b',
    'KITAHEI_GOLD': 'f567fb8938cc5b247bae98fd8adb37fad677d1db1347bd87a0676bc5460480bb',
    'EISEI_MEIJIN_III': 'a7732659338338da63e797de99805609ab89e7a5351a15046750cc874a2ee936',
    'SUPER_PRODUCERS': '45ffe778a6d07b8b66e45f94bfd777ba8f070a640136d1e3324c23c877ff993f',
    'QUARTERBACK_CLUB_2000': '3bc1b35610c9a5f8d7bf8fca79832a8f8158c9a9d97ac3e2171843f2961adfdc',
    'QUARTERBACK_CLUB_2000_PAL': '546805e0454453a5d2cec2b39bc36eed2922b81975218c77b676a00a1772eaa1',
    'UNDERCOVER': 'de89652550181482a1edc13f69d05e30fa234b3028360ea5a4a583c5de98a6d4',
    'SEGA_RALLY_2_JPN': '26fd1b380981588989473e3c6ad32d6778b7f39c292d6376bf022790867fd67a',
}
# No DirectSound: the CD music plays through the game's own MANATEE driver.
MANATEE_NAMES = ('UNDERCOVER',)
# The kernels that are Worms Armageddon's but for another dsound.dll build, and
# the reviewed kernel whose DLL defines it.
OWN_SOUND = {'QUARTERBACK_CLUB_2000': 'QUARTERBACK_CLUB_2000',
             'QUARTERBACK_CLUB_2000_PAL': 'QUARTERBACK_CLUB_2000'}
# The older build of the system: its reviewed kernel, and for each kernel that
# carries it the kernel whose coredll.dll was reviewed for it.
OLDER = 'KITAHEI_GOLD'
OLDER_KERNELS = {'KITAHEI_GOLD': 'KITAHEI_GOLD', 'EISEI_MEIJIN_III': 'EISEI_MEIJIN_III',
                 'SUPER_PRODUCERS': 'EISEI_MEIJIN_III'}
# Its nk.exe's one changed function, the entry: address, bytes and their
# SHA-256, and Worms Armageddon's bytes at the same address.
OLDER_ENTRY = (0x8c0120e0, 0x5c, 'f0b963bf1f19b2436f50e7ba7433e06976ab9b6cd3d5477721309720e8b8f238', 0x1c)
SOUND_DLLS = ('sndcore.dll', 'dsound.dll')
# Its sound DLLs as files, the same on the discs of all three games.
DISC_DLLS = {'dsound.dll': 'f396a9238dd4e9c86bb135dcc88feff89072d85e542ec8e80abc8e3917a96e18',
             'sndcore.dll': '7f2a90b8495f1ca759aa032106689d8f206964453059758d5a591d9418d55949'}
# The kernels with their own link of nk.exe. 'functions' are its functions that
# are not Worms Armageddon's: address and the SHA-256 of the code. 'gone' are
# Worms Armageddon's that it lacks or has changed. 'moved' are the ranges of Worms
# Armageddon's data with a shift of their own, not the data block's; none of them
# holds a word that the player or the loader reads.
OWN_BUILDS = {'SEGA_RALLY_2_JPN': {
    'functions': {0x8c02d874: '4d423a3e4ab9683365f4d6b74cce8f7647c9d11d394721e4b4c9c089ccb504b9',
                  0x8c02e060: '10eced58f78df66113ff9df6f5d5de247a98120264cb48c4fdd1aa426f2af746',
                  0x8c02e528: '5d451cbe503f82349a86cf6e272777acfc56fbabe6d03afbd7968fe82948e817'},
    'gone': (0x8c02d5d8, 0x8c02dda8, 0x8c02e56c, 0x8c02e5b4, 0x8c02e91c, 0x8c02e970),
    'moved': ((0x8c121ea4, 0x8c1220e0, 0x54010), (0x8c1220e0, 0x8c122104, 0x53dc4),
              (0x8c128c64, 0x8c128c68, 0x53ffc)),
    'disc_dlls': {'dsound.dll': '3f8561542297ed3285e4bdb5e02c19202d782692bb971d09d752f037c1d7c1e8',
                  'sndcore.dll': '669ebfd50c29418a8dd9416f18b2bd4c6f1ec2e49a7dfdf58e131f2342f52933'}}}
RAM_END = 0x8cef0000
OEM = (0x8cef0000, 0x110000)
WIN32_RECORD, CALLBACK_SENTINEL = 0x8c011b7c, 0x8c011b00
PREFIX_BYTES, BODY_BASE, RAM_LIMIT = 2048, 0x8c010000, 0x8d000000


def find_header(raw):
    """The one address whose words are a CE ROM header of this body."""
    body = raw[PREFIX_BYTES:]
    image_end = BODY_BASE + len(body)
    matches = []
    at = body.find(struct.pack('<I', BODY_BASE))
    while at >= 0:
        header = at - 8  # physfirst is the header's third word
        if header >= 0 and not header & 3 and header + 84 <= len(body):
            h = struct.unpack_from('<21I', body, header)
            if (h[2] < h[3] <= image_end and h[3] <= h[5] <= h[6] < h[7] <= RAM_LIMIT and
                    not h[7] & 0xfff and h[15] == h[7] and h[7] + h[16] == RAM_LIMIT):
                matches.append(BODY_BASE + header)
        at = body.find(struct.pack('<I', BODY_BASE), at + 1)
    if len(matches) != 1:
        raise ValueError('Expected one CE ROM header, found %d' % len(matches))
    return matches[0]


def inventory(path, raw):
    """ROMInventory of a kernel with or without the ECEC marker."""
    if raw[PREFIX_BYTES + 64:PREFIX_BYTES + 68] != b'ECEC':
        headers = armada_ce_rom_audit.LEGACY_INVENTORY_HEADERS
        found = find_header(raw)
        if headers.setdefault(hashlib.sha256(raw).hexdigest(), found) != found:
            raise ValueError('The ROM header found differs from the recorded one')
    return armada_ce_rom_audit.ROMInventory(path)


def compare_older_nk(reference, rom):
    """nk.exe is Worms Armageddon's after a longer entry function. Every loaded word is
    equal, moved with the text behind that function, moved with the data block, the ROM
    header pointer, or a link date or path length in the debug directory."""
    entry, entry_bytes, entry_sha256, reference_bytes = OLDER_ENTRY
    grown = entry_bytes - reference_bytes
    r_nk, k_nk = reference.modules['nk.exe'], rom.modules['nk.exe']
    if hashlib.sha256(rom.address_read(entry, entry_bytes)).hexdigest() != entry_sha256:
        raise ValueError("nk.exe's entry function is not the reviewed older one")

    def rows(module, extra):
        return [(s['rva'], s['virtual_bytes'] + (extra if i == 0 else 0), s['stored_bytes'], s['flags'],
                 s['data_address'] if s['stored_bytes'] else 0) for i, s in enumerate(module['sections'])]
    if rows(r_nk, grown) != rows(k_nk, 0):
        raise ValueError("nk.exe is not the older build of %s (section layout differs)" % LABEL)
    r_copy, k_copy = reference.copies, rom.copies
    if len(r_copy) != 1 or len(k_copy) != 1 or any(
            r_copy[0][key] != k_copy[0][key] for key in ('source', 'copied_bytes', 'total_bytes')):
        raise ValueError("The kernel data copy record's source or sizes differ from " + LABEL)
    shift = (k_copy[0]['destination'] - r_copy[0]['destination']) & 0xffffffff
    text = r_nk['sections'][0]['data_address']
    text_end = text + r_nk['sections'][0]['virtual_bytes']
    debug, size = r_nk['directories'][6]
    if k_nk['directories'][6] != (debug, size):
        raise ValueError("nk.exe's debug directory moved")
    metadata = {text - r_nk['sections'][0]['rva'] + debug + 28 * i + at for i in range(size // 28) for at in (4, 16)}
    count = collections.Counter()

    def compare(at, address, wa, wb):
        kind = ('equal' if wa == wb else
                'romhdr' if (wa, wb) == (reference.header_address, rom.header_address) else
                'text' if entry + reference_bytes <= wa <= text_end and wb - wa == grown else
                'data' if (wb - wa) & 0xffffffff == shift else
                'metadata' if address in metadata else None)
        if not kind:
            raise ValueError('nk.exe word at %#x differs: %#x, %#x' % (at, wa, wb))
        count[kind] += 1
    for i, (r_sec, k_sec) in enumerate(zip(r_nk['sections'], k_nk['sections'])):
        base = r_sec['data_address']
        a, b = loaded(reference, r_sec), loaded(rom, k_sec)
        if i == 0:  # the entry function was compared whole above
            first, behind = (entry - base) // 4, (entry + reference_bytes - base) // 4
            b = b[:first] + a[first:behind] + b[(entry + entry_bytes - base) // 4:]
        if len(a) != len(b):
            raise ValueError('nk.exe loads a different amount')
        for at, (wa, wb) in enumerate(zip(a, b)):
            address = base + 4 * at
            # .pdata's record of the entry function has its length in instructions.
            if a[at - 1] == entry and r_sec['virtual_bytes'] == r_nk['directories'][3][1] and at:
                lengths = [(w >> 8) & 0x3fffff for w in (wa, wb)]
                if (wa ^ wb) & 0xc00000ff or not lengths[0] * 2 < reference_bytes < lengths[1] * 2 < entry_bytes:
                    raise ValueError("nk.exe's record of its entry function differs")
                count['entry record'] += 1
                continue
            compare(address, address, wa, wb)
    if count['romhdr'] != 1:
        raise ValueError('nk.exe must hold one ROM header pointer, found %d' % count['romhdr'])
    return dict(shift=shift if shift < 0x80000000 else shift - (1 << 32),
                differing=count['data'] + count['text'] + count['metadata'], moved=count['data'],
                moved_text=count['text'], metadata=count['metadata'])


def nk_functions(rom):
    """nk.exe's functions by its .pdata: address, bytes, and their code with the literals
    apart: (code, [(offset, value)]). Calls and branches out of a function are literals."""
    module = rom.modules['nk.exe']
    text = module['sections'][0]
    low, high = text['data_address'], text['data_address'] + text['virtual_bytes']
    table = next(s for s in module['sections'] if s['virtual_bytes'] == module['directories'][3][1])
    words = loaded(rom, table)
    out = []
    for at in range(0, len(words) - 1, 2):
        start, size = words[at], ((words[at + 1] >> 8) & 0x3fffff) * 2
        if not start:
            continue
        if not low <= start < start + size <= high:
            raise ValueError("nk.exe's function table has %#x" % start)
        code = struct.unpack('<%dH' % (size // 2), rom.address_read(start, size))
        plain, literals, pool = [], [], set()
        for i, word in enumerate(code):
            if i in pool:
                continue
            address, kind = start + 2 * i, word >> 12
            if kind == 0xd:
                place = (address & ~3) + 4 + (word & 0xff) * 4
                pool |= {(place - start) // 2, (place - start) // 2 + 1}
                literals.append((2 * i, struct.unpack('<I', rom.address_read(place, 4))[0]))
                plain.append((kind, word >> 8 & 15))
            elif kind == 9:
                place = address + 4 + (word & 0xff) * 2
                pool.add((place - start) // 2)
                plain.append((kind, word >> 8 & 15, struct.unpack('<H', rom.address_read(place, 2))[0]))
            elif kind in (10, 11):
                target = address + 4 + 2 * ((word & 0xfff) - ((word & 0x800) << 1))
                if start <= target < start + size:
                    plain.append((kind, target - start))
                else:
                    literals.append((2 * i, target))
                    plain.append((kind,))
            else:
                plain.append(word)
        out.append((start, size, tuple(plain), literals))
    return sorted(out)


def nk_globals():
    """The words of nk.exe that the player and the loader use, at Worms Armageddon's places."""
    text = (ROOT / 'include/kui/wince_cdda_worms_kernel.h').read_text()
    return {name: int(value, 16) for name, value in re.findall(
        r'^#define KUI_WORMS_CE_(\w+) \(UINT32_C\((0x[0-9a-f]+)\)\+KUI_WORMS_CE_SHIFT\)$', text, re.M)}


def compare_own_nk(reference, rom, reviewed):
    """nk.exe is Worms Armageddon's in another link: every function of either is the same
    code in the other or is named in reviewed. Every address in the common ones maps to one
    address: a function's to its pair's, one of the data by the data block's shift or by
    that of its reviewed range. The counts are of different addresses, not of words."""
    r_copy, k_copy = reference.copies, rom.copies
    if len(r_copy) != 1 or len(k_copy) != 1:
        raise ValueError('Expected one kernel data copy record')
    shift = (k_copy[0]['destination'] - r_copy[0]['destination']) & 0xffffffff
    r_functions, k_functions = nk_functions(reference), nk_functions(rom)
    pairs, left = [], []
    for tag, i, j, k, l in difflib.SequenceMatcher(None, [f[2] for f in r_functions],
                                                   [f[2] for f in k_functions], autojunk=False).get_opcodes():
        if tag == 'equal':
            pairs += list(zip(r_functions[i:j], k_functions[k:l]))
        else:
            left.append((r_functions[i:j], k_functions[k:l]))
    # Functions that moved past others, and those whose literals another function loads.
    r_left = [f for r, _ in left for f in r]
    k_left = [f for _, k in left for f in k]
    image = range(BODY_BASE, RAM_END)

    def words(source, f):
        start, end = f[0] + 3 & ~3, f[0] + f[1] & ~3
        return struct.unpack('<%dI' % ((end - start) // 4), source.address_read(start, end - start))
    for f in list(r_left):
        for g in k_left:
            if g[2] == f[2]:
                pairs.append((f, g))
            elif g[1] == f[1] and not (g[0] - f[0]) & 3:
                both = list(zip(words(reference, f), words(rom, g)))
                addresses = [w for w in both if w[0] in image and w[1] in image]
                if any(w[0] != w[1] and w not in addresses for w in both):
                    continue
                pairs.append(tuple((*h[:3], [(0, w[side]) for w in addresses]) for side, h in enumerate((f, g))))
            else:
                continue
            r_left.remove(f)
            k_left.remove(g)
            break
    found = {f[0]: hashlib.sha256(rom.address_read(f[0], f[1])).hexdigest() for f in k_left}
    if tuple(f[0] for f in r_left) != tuple(reviewed['gone']) or found != reviewed['functions']:
        raise ValueError("nk.exe's functions that are not %s are not the reviewed ones: %s and %s" % (
            LABEL, [hex(f[0]) for f in r_left], {hex(at): digest for at, digest in found.items()}))
    moved = {}
    for f, g in pairs:
        for (at, wa), (_, wb) in zip(f[3], g[3]):
            if moved.setdefault(wa, wb) != wb:
                raise ValueError('nk.exe has two places for %#x: %#x, %#x' % (wa, moved[wa], wb))
    ram, count = range(reference.header['ram_start'], RAM_END), collections.Counter()
    starts = {f[0]: g[0] for f, g in pairs}

    def shift_at(address):
        return next((own for low, high, own in reviewed['moved'] if low <= address < high), shift)
    for wa, wb in moved.items():
        if wa in ram and (wb - wa) & 0xffffffff != shift_at(wa) or starts.get(wa, wb) != wb:
            raise ValueError('nk.exe has %#x where %#x moved elsewhere' % (wb, wa))
        count['data' if wa in ram else 'other'] += wa != wb
    for name, place in nk_globals().items():
        if shift_at(place) != shift:
            raise ValueError('%s lies in a range that moved elsewhere' % name)
    for source in (reference, rom):
        held = [word for section in source.modules['nk.exe']['sections'] for word in loaded(source, section)]
        if held.count(source.header_address) != 1:
            raise ValueError('nk.exe must hold one ROM header pointer')
    return dict(shift=shift if shift < 0x80000000 else shift - (1 << 32), differing=sum(count.values()),
                moved=count['data'], functions=len(pairs))


def rom_dll(rom, name):
    """A DLL in the kernel ROM: nominal base, section places and sizes, reader, imports."""
    module = rom.modules[name]
    return dict(base=module['nominal_virtual_base'], span=module['virtual_bytes'], reloc=False,
                sections=[(s['rva'], s['virtual_bytes']) for s in module['sections']],
                read=lambda rva, count: rom.rva_read(module, rva, count), imports=rom.imports(module))


def disc_dll(path, name, known=None):
    """The same of a DLL file on a disc, known by its SHA-256."""
    file = next((f for f in Path(path).iterdir() if f.name.lower() == name), None)
    if file is None:
        raise ValueError('No %s in %s' % (name, path))
    pe = PE(file)
    if hashlib.sha256(pe.data).hexdigest() != (known or DISC_DLLS)[name]:
        raise ValueError('%s is not the reviewed file' % file)
    return dict(base=pe.image_base, span=pe.image_bytes, reloc=True,
                sections=[(s['rva'], s['virtual_bytes']) for s in pe.sections],
                read=lambda rva, count: pe.read(pe.rva_offset(rva, count), count), imports=pe.imports())


def contract(sound=REFERENCE_NAME, core=REFERENCE_NAME):
    """The values include/kui/wince_cdda_worms_dlls.h gives two builds, without their KUI_WORMS_CE_ prefix."""
    out = subprocess.run(
        ['cc', '-E', '-dM', '-x', 'c', '-I', str(ROOT / 'include'), '-include', 'kui/wince_cdda_worms_dlls.h',
         *('-DKUI_WINCE_CDDA_WORMS_{0}=KUI_WINCE_CDDA_WORMS_{0}_{1}'.format(*build)
           for build in (('SOUND', sound), ('CORE', core))), '/dev/null'],
        check=True, capture_output=True, text=True).stdout
    return {key.lower(): int(value, 16) for key, value in
            re.findall(r'^#define KUI_WORMS_CE_(\w+) (0x[0-9a-f]+)$', out, re.M)}


# The player's coredll.dll functions (kui/armada_ce_live_sound.h): Worms
# Armageddon's place, which names the export, the witnessed bytes and their CRC.
CORE_FUNCTIONS = {
    'create_thread': (0x8900, 8, 0xc1eabb03), 'resume_thread': (0x83f4, 8, 0xd3f7581f),
    'sleep': (0x82e4, 32, 0xa6a3bf77), 'set_thread_priority': (0x8414, 8, 0xe1c13a9d),
    'wait_single': (0x8358, 32, 0xddf88da0), 'close_handle': (0x8110, 8, 0x4dcea5a7),
    'virtual_alloc': (0x848c, 8, 0x3a94fd2a), 'virtual_free': (0x8494, 8, 0x08a29fa8),
    'set_kmode': (0x8824, 20, 0x7ae32575), 'flush_cache': (0x88b8, 8, 0x914c763f),
    'tick_count': (0x84ec, 8, 0xdce3a077), 'enter': (0x8a78, 32, None),
    'leave': (0x8adc, 32, None)}  # None: the header's, as each build has its own


def check_core(reference, rom, c):
    """coredll.dll has the header's layout, and its exports of the player's functions are there."""
    module = rom.modules['coredll.dll']
    want = [(0x1000, c['coredll_text_bytes']), (c['coredll_data_rva'], c['coredll_data_bytes']),
            (c['coredll_pdata_rva'], c['coredll_pdata_bytes']), (c['coredll_rsrc_rva'], c['coredll_rsrc_bytes'])]
    if ([(s['rva'], s['virtual_bytes']) for s in module['sections']] != want or
            module['virtual_bytes'] != c['coredll_span']):
        raise ValueError("coredll.dll's layout is not the header's")
    ordinals = {e['rva']: e['ordinal'] for e in reference.exports(reference.modules['coredll.dll'])}
    places = {e['ordinal']: e['rva'] for e in rom.exports(module)}
    for name, (rva, count, crc) in CORE_FUNCTIONS.items():
        at = c['coredll_%s_rva' % name]
        crc = c['coredll_%s_crc' % name] if crc is None else crc
        if places.get(ordinals[rva]) != at or crc32(rom.rva_read(module, at, count)) != crc:
            raise ValueError("coredll.dll's %s is not the header's" % name)
    return {name: ordinals[CORE_FUNCTIONS[name][0]] for name in ('enter', 'leave')}


def check_sound(dsound, sndcore, c, critical):
    """The sound DLLs have the header's section sizes, method tables, critical section
    imports (critical: coredll.dll's ordinals) and witnessed code."""
    for dll, name, want in (
            (dsound, 'dsound.dll', [(0x1000, c['dsound_text_bytes']), (0x9000, 0x400),
                                    (0xa000, c['dsound_pdata_bytes']), (0xb000, c['dsound_reloc_bytes'])]),
            (sndcore, 'sndcore.dll', [(0x1000, c['sndcore_text_bytes']), (0x5000, c['sndcore_data_bytes']),
                                      (0x7000, c['sndcore_pdata_bytes']), (0x8000, c['sndcore_reloc_bytes'])])):
        if dll['sections'] != want[:4 if dll['reloc'] else 3] or dll['span'] != {'dsound.dll': 0xc000}.get(name, 0x9000):
            raise ValueError("%s's layout is not the header's" % name)
    def word(at):
        return struct.unpack('<I', dsound['read'](at, 4))[0]
    device = {4: 'addref', 8: 'device_release', 12: 'create_buffer', 24: 'cooperative'}
    buffer = {8: 'release', 12: 'get_caps', 16: 'get_position', 36: 'get_status', 44: 'lock',
              48: 'play', 52: 'position', 72: 'stop', 76: 'unlock'}
    for table, slots in (('device', device), ('buffer', buffer)):
        for at, method in slots.items():
            if word(c['dsound_%s_vtable_rva' % table] + at) != dsound['base'] + c['dsound_%s_rva' % method]:
                raise ValueError("dsound.dll's %s method table slot %d is not %s" % (table, at // 4, method))
    slots = {s['iat_rva']: s.get('ordinal') for d in dsound['imports'] if d['dll'].lower() == 'coredll.dll'
             for s in d['symbols']}
    for name in ('enter', 'leave'):
        if slots.get(c['dsound_%s_iat_rva' % name]) != critical[name]:
            raise ValueError("dsound.dll's import of %sCriticalSection is not at the header's place" % name.title())
    if struct.pack('<I', dsound['base'] + c['dsound_singleton_rva']) not in dsound['read'](c['dsound_create_rva'], 0x120):
        raise ValueError("dsound.dll's DirectSoundCreate does not use the header's object holder")
    # The sound restart's places: the user's close loads the count, the memory's
    # code its object, whose method 4 is the free.
    table = struct.unpack('<5I', sndcore['read'](c['sndcore_memory_table_rva'], 20))
    for word, start, count in (('users', c['sndcore_release_rva'], 0x80),
                               ('memory', 0x1000, c['sndcore_text_bytes'])):
        if struct.pack('<I', sndcore['base'] + c['sndcore_%s_rva' % word]) not in sndcore['read'](start, count):
            raise ValueError("sndcore.dll's %s word is not at the header's place" % word)
    if table[4] != sndcore['base'] + c['sndcore_memory_free_rva']:
        raise ValueError("sndcore.dll's sound memory method is not at the header's place")
    for dll, prefix, names in ((dsound, 'dsound_', ('create', 'create_buffer', 'play', 'position')),
                               (sndcore, 'sndcore_', ('entry', 'init', 'release'))):
        for name in names:
            if crc32(dll['read'](c[prefix + name + '_rva'], 32)) != c[prefix + name + '_crc']:
                raise ValueError('%s%s is not the reviewed code' % (prefix, name))


def needed_kernels(name):
    """The reviewed kernels, by name, that this one's DLLs are compared with besides the reference."""
    return ({OLDER, OLDER_KERNELS[name]} if name in OLDER_KERNELS else
            {OWN_SOUND[name]} if name in OWN_SOUND else {name} if name in OWN_BUILDS else set())


def derive(reference, rom, raw, name=REFERENCE_NAME, references=None):
    """references: the kernels of needed_kernels, by name."""
    older, own = name in OLDER_KERNELS, name in OWN_BUILDS
    nk = (compare_older_nk(reference, rom) if older else
          compare_own_nk(reference, rom, OWN_BUILDS[name]) if own else compare_nk(reference, rom, LABEL))
    shift = nk['shift']
    for address, count in ((WIN32_RECORD, 3), (CALLBACK_SENTINEL, 1)):
        if rom.address_read(address, 4 * count) != reference.address_read(address, 4 * count):
            raise ValueError('The Win32 record or callback sentinel differs from ' + LABEL)
    h = rom.header
    if h['ram_end'] != RAM_END or (h['driver_globals_address'], h['driver_globals_bytes']) != OEM:
        raise ValueError('RAM end or OEM globals differ from %s: other pool placement' % LABEL)
    held = [dll for dll in DLLS if dll in rom.modules]
    manatee = name in MANATEE_NAMES
    if manatee:
        if 'dsound.dll' in held or not {'coredll.dll', 'wsegacd.dll'} <= set(held):
            raise ValueError('Not a kernel of a game without DirectSound: it holds ' + ', '.join(held))
    elif not older and len(held) != len(DLLS) or older and not {'coredll.dll', 'wsegacd.dll'} <= set(held):
        raise ValueError('The kernel ROM holds only %s: no DirectSound to bind' % ', '.join(held))
    dlls = {}
    for dll in held:
        build, moved, label = reference, shift, LABEL
        other = (OLDER_KERNELS[name] if older and dll == 'coredll.dll' else OLDER if older else
                 name if own else OWN_SOUND.get(name) if dll == 'dsound.dll' else None)
        if other:
            if other not in (references or {}):
                raise ValueError("%s's %s needs the kernel of %s" % (name, dll, other))
            build, label = references[other], (OLDER if older else other) + "'s"
            moved = compare_nk(build, rom, label)['shift']
        dlls[dll] = compare_dll(build, rom, dll, moved, label, allow_stamps=dll == 'coredll.dll')
    return dict(
        kernel_bytes=len(raw), prefix_crc=crc32(raw[:PREFIX_BYTES]), body_crc=crc32(raw[PREFIX_BYTES:]),
        data_shift=shift, nk_words_differing=nk['differing'], nk_words_moved=nk['moved'],
        romhdr=rom.header_address, romhdr_crc=crc32(rom.address_read(rom.header_address, 84)),
        ram_start=h['ram_start'], ram_free=h['ram_free'], ram_end=h['ram_end'],
        **{dll[:-4] + '_toc': dlls[dll]['toc'] if dll in dlls and not (manatee and dll == 'sndcore.dll') else 0
           for dll in ('coredll.dll', 'sndcore.dll', 'dsound.dll')},
        **({'mapledev_toc': game_module(rom)} if manatee else {}),
        coredll_debug_stamps=dlls['coredll.dll']['stamps'],
        dll_bases={dll: dlls[dll]['base'] for dll in held},
        dll_words_compared={dll: dlls[dll]['words_compared'] for dll in held},
        dll_words_straddled={dll: dlls[dll]['straddled'] for dll in held},
        **({'sound': OWN_SOUND[name]} if name in OWN_SOUND else {}),
        **({'sound': name, 'core': name, 'nk_functions_common': nk['functions'],
            'nk_functions_own': len(OWN_BUILDS[name]['functions'])} if own else {}),
        **({'sound': OLDER, 'core': OLDER_KERNELS[name], 'nk_words_moved_text': nk['moved_text'],
            'nk_link_metadata_words': nk['metadata']} if older else {}))


BUILD_KEYS = ('sound', 'core')  # in the records of OLDER_KERNELS, OWN_SOUND and OWN_BUILDS only


def emit(name, values):
    """The header block of one kernel."""
    sha = bytes.fromhex(values['kernel_sha256'])
    lines = ['#elif KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_' + name]
    for key in HEADER_KEYS:
        value = values[key]
        text = (str(value) if key == 'kernel_bytes' else
                '(-0x%x)' % -value if value < 0 else '0x%x' % value)
        lines.append('#define KUI_WINCE_CDDA_WORMS_%s %s' % (key.upper(), text))
        if key == 'dsound_toc' and 'mapledev_toc' in values:
            lines.append('#define KUI_WINCE_CDDA_WORMS_MAPLEDEV_TOC 0x%x' % values['mapledev_toc'])
    for key in BUILD_KEYS:
        if key in values:
            lines.append('#define KUI_WINCE_CDDA_WORMS_{0} KUI_WINCE_CDDA_WORMS_{0}_{1}'.format(key.upper(), values[key]))
    lines.append('#define KUI_WINCE_CDDA_WORMS_SHA256_BYTES \\')
    lines.append('    ' + ','.join('0x%02x' % b for b in sha[:16]) + ', \\')
    lines.append('    ' + ','.join('0x%02x' % b for b in sha[16:]))
    return '\n'.join(lines) + '\n'


def header_values(text=None):
    """The values the header records for each kernel it names."""
    text = text if text is not None else HEADER.read_text()
    out = {}
    for name in re.findall(r'^#define KUI_WINCE_CDDA_WORMS_KERNEL_([A-Z][A-Z0-9_]*) \d{1,2}$', text, re.M):
        match = re.search(r'#(?:el)?if KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_' + name +
                          r'\n(.*?)(?=\n#(?:elif|else|endif))', text, re.S)
        if not match:
            raise ValueError('Header has no block for ' + name)
        block = match.group(1) + '\n'
        values = {key.lower(): int(value, 0) for key, value in re.findall(
            r'#define KUI_WINCE_CDDA_WORMS_(\w+) \(?(-?(?:0x[0-9a-f]+|\d+))\)?\n', block)}
        sha = re.search(r'#define KUI_WINCE_CDDA_WORMS_SHA256_BYTES \\\n(.*?)(?:\n(?!\s)|\Z)', block, re.S)
        if not sha or set(values) != set(HEADER_KEYS) | ({'mapledev_toc'} if name in MANATEE_NAMES else set()):
            raise ValueError('Header block for %s is incomplete' % name)
        values.update((key.lower(), build) for key, build in re.findall(
            r'#define KUI_WINCE_CDDA_WORMS_(SOUND|CORE) KUI_WINCE_CDDA_WORMS_\1_(\w+)\n', block))
        values['kernel_sha256'] = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', sha.group(1))).hex()
        out[name] = values
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--reference', type=Path, required=True, help='Worms Armageddon US 0WINCEOS.BIN')
    parser.add_argument('kernels', nargs='*', help='NAME=PATH, NAME one of ' + ', '.join(CANDIDATES))
    parser.add_argument('--disc-dlls', type=Path, help="directory with the older build's DSOUND.DLL and SNDCORE.DLL")
    parser.add_argument('--own-disc-dlls', action='append', default=[], metavar='NAME=DIRECTORY',
                        help='the same of a kernel with its own builds')
    parser.add_argument('--emit', action='store_true', help="print each kernel's header block")
    parser.add_argument('--output', type=Path)
    parser.add_argument('--check-header', action='store_true')
    args = parser.parse_args()
    known = dict(CANDIDATES, **{REFERENCE_NAME: REFERENCE_SHA256})
    report = {'schema': 'kui.wince.cdda-worms-kernels.v1', 'reference': REFERENCE_NAME,
              'reference_sha256': REFERENCE_SHA256, 'kernels': {}}
    disc = {dll: disc_dll(args.disc_dlls, dll) for dll in SOUND_DLLS} if args.disc_dlls else {}
    own_disc = {name: {dll: disc_dll(path, dll, OWN_BUILDS[name]['disc_dlls']) for dll in SOUND_DLLS}
                for name, path in (i.split('=', 1) for i in args.own_disc_dlls)}
    roms = {}
    for name, path in [(REFERENCE_NAME, args.reference)] + [tuple(i.split('=', 1)) for i in args.kernels]:
        raw = Path(path).read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        if known.get(name) != digest:
            parser.error('%s is not the recorded kernel of %s' % (path, name))
        roms[name] = (inventory(path, raw), raw, digest)
    reference = roms[REFERENCE_NAME][0]
    for name, (rom, raw, digest) in roms.items():
        needed = needed_kernels(name)
        if needed - set(roms):
            parser.error('%s needs the kernel of %s' % (name, ', '.join(sorted(needed - set(roms)))))
        values = dict(derive(reference, rom, raw, name, {key: roms[key][0] for key in needed}), kernel_sha256=digest)
        places = contract(*(values.get(key, REFERENCE_NAME) for key in BUILD_KEYS))
        critical = check_core(reference, rom, places)
        manatee = name in MANATEE_NAMES
        sources = [('kernel', {dll: rom_dll(rom, dll) for dll in SOUND_DLLS})] if values['dsound_toc'] else []
        if name in OLDER_KERNELS and disc:
            sources.append(('disc', disc))
        if name in own_disc:
            sources.append(('disc', own_disc[name]))
        if not sources and not manatee:
            parser.error("%s's kernel holds no sound DLL: give the disc's with --disc-dlls" % name)
        for _, dlls in sources:
            check_sound(dlls['dsound.dll'], dlls['sndcore.dll'], places, critical)
        values['dll_values_checked'] = ['coredll.dll'] + ["%s's sound DLLs" % where for where, _ in sources]
        if any(where == 'disc' for where, _ in sources):
            values['disc_dll_sha256'] = OWN_BUILDS[name]['disc_dlls'] if name in own_disc else DISC_DLLS
        report['kernels'][name] = values
        print('%-20s %s shift %+#8x  ROMHDR %08x crc %08x  TOCs %08x %08x %08x  nk.exe words moved %d of %d'
              % (name, digest[:12], values['data_shift'], values['romhdr'], values['romhdr_crc'],
                 values['coredll_toc'], values['sndcore_toc'], values['dsound_toc'],
                 values['nk_words_moved'], values['nk_words_differing']))
        if name in OLDER_KERNELS:
            print('  older nk.exe: %d more words moved with its text, %d of link metadata; sound DLLs read from: %s'
                  % (values['nk_words_moved_text'], values['nk_link_metadata_words'], ', '.join(w for w, _ in sources)))
        if name in OWN_BUILDS:
            print('  own nk.exe: %d functions as in Worms Armageddon, %d reviewed ones; sound DLLs read from: %s'
                  % (values['nk_functions_common'], values['nk_functions_own'], ', '.join(w for w, _ in sources)))
        # A 64 KiB move also explains a word that differs by one in its low
        # byte, so a nonzero count here needs a look at those words.
        if any(values['dll_words_straddled'].values()):
            print('  words explained only at an odd offset: %s' % values['dll_words_straddled'])
        if args.emit:
            print(emit(name, values), end='')
    if args.check_header:
        recorded = header_values()
        for name, values in report['kernels'].items():
            want = {key: values[key] for key in HEADER_KEYS + BUILD_KEYS + ('mapledev_toc', 'kernel_sha256')
                    if key in values}
            if recorded.get(name) != want:
                raise SystemExit('Header values for %s differ: %s against %s' % (name, recorded.get(name), want))
        print('Header agrees with the kernels')
    if args.output:
        args.output.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
