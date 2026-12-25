#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Derive the placement of each kernel of Worms Armageddon's CD music group from the kernel itself.

Worms Armageddon's group is the Windows CE 2 kernels that carry the reviewed
Worms Armageddon US kernel's nk.exe build and its coredll.dll, sndcore.dll and
wsegacd.dll with its RAM end, and its dsound.dll or another reviewed build of
it (SOUND_BUILDS). The method is World Party's group's
(tools/wince_cdda_wwp_kernels.py), the sound contract of
include/kui/wince_cdda_worms_sound.h included, with three differences of CE 2:

- these kernels have no ECEC marker, so the ROM header is found by its
  structure (find_header: the rule of docs/evidence/wince-kernel-ram-layouts-
  2026-11-21.json), which must match at exactly one address;
- the RAM end is 0x8cef0000 with 0x110000 bytes of OEM globals above it, so
  the stream pool is Worms Armageddon's, 0x8ce70000;
- the Win32 record and the callback sentinel are at the CE 2 addresses.

A record goes into include/kui/wince_cdda_worms_kernels.h only from this
tool's --emit output. Kernels are private inputs: only their SHA-256 and the
derived values are written. Usage:
  wince_cdda_worms_kernels.py --reference WORMS.BIN NAME=KERNEL.BIN ...
      [--emit] [--output JSON] [--check-header]
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import armada_ce_rom_audit  # noqa: E402
from wince_cdda_wwp_kernels import (DLLS, HEADER_KEYS, check_sound, compare_dll, compare_nk, crc32,  # noqa: E402
                                    sound_contract)

HEADER = ROOT / 'include/kui/wince_cdda_worms_kernels.h'
SOUND_HEADER = ROOT / 'include/kui/wince_cdda_worms_sound.h'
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
    'QUARTERBACK_CLUB_2000': '3bc1b35610c9a5f8d7bf8fca79832a8f8158c9a9d97ac3e2171843f2961adfdc',
}
# The dsound.dll builds other than Worms Armageddon's: the reviewed kernel whose
# DLL defines each, and the kernels that carry it. That kernel must be among the
# kernels given. sndcore.dll and wsegacd.dll are always compared with the reference's.
SOUND_BUILDS = {'QUARTERBACK_CLUB_2000': ('QUARTERBACK_CLUB_2000',)}
SOUND_PLACES = dict(dsound=((0x9000, 0x400), 0xa000), sndcore=((0x5000, 0x1184), 0x7000),
                    device={4: 0x18dc, 8: 0x18e4, 24: 0x1b08})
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


def sound_build(name):
    return next((build for build, kernels in SOUND_BUILDS.items() if name in kernels), REFERENCE_NAME)


def derive(reference, rom, raw, name=REFERENCE_NAME, sound_reference=None):
    nk = compare_nk(reference, rom, LABEL)
    shift = nk['shift']
    for address, count in ((WIN32_RECORD, 3), (CALLBACK_SENTINEL, 1)):
        if rom.address_read(address, 4 * count) != reference.address_read(address, 4 * count):
            raise ValueError('The Win32 record or callback sentinel differs from ' + LABEL)
    h = rom.header
    if h['ram_end'] != RAM_END or (h['driver_globals_address'], h['driver_globals_bytes']) != OEM:
        raise ValueError('RAM end or OEM globals differ from %s: other pool placement' % LABEL)
    for dll in ('sndcore.dll', 'dsound.dll'):
        if dll not in rom.modules:
            raise ValueError(dll + ' is not in the kernel ROM: no DirectSound to bind')
    build = sound_build(name)
    own_sound = build != REFERENCE_NAME
    dlls = {dll: compare_dll(reference, rom, dll, shift, LABEL, allow_stamps=dll == 'coredll.dll')
            for dll in DLLS if dll != 'dsound.dll' or not own_sound}
    if own_sound:
        if sound_reference is None:
            raise ValueError("%s's dsound.dll build needs the kernel of %s" % (name, build))
        label = build + "'s"
        dlls['dsound.dll'] = compare_dll(sound_reference, rom, 'dsound.dll',
                                         compare_nk(sound_reference, rom, label)['shift'], label)
    check_sound(rom, sound_contract(build, SOUND_HEADER.read_text(), 'WORMS'), SOUND_PLACES)
    return dict(
        kernel_bytes=len(raw), prefix_crc=crc32(raw[:PREFIX_BYTES]), body_crc=crc32(raw[PREFIX_BYTES:]),
        data_shift=shift, nk_words_differing=nk['differing'], nk_words_moved=nk['moved'],
        romhdr=rom.header_address, romhdr_crc=crc32(rom.address_read(rom.header_address, 84)),
        ram_start=h['ram_start'], ram_free=h['ram_free'], ram_end=h['ram_end'],
        coredll_toc=dlls['coredll.dll']['toc'], sndcore_toc=dlls['sndcore.dll']['toc'],
        dsound_toc=dlls['dsound.dll']['toc'],
        coredll_debug_stamps=dlls['coredll.dll']['stamps'],
        dll_bases={name: dlls[name]['base'] for name in DLLS},
        dll_words_compared={name: dlls[name]['words_compared'] for name in DLLS},
        dll_words_straddled={name: dlls[name]['straddled'] for name in DLLS},
        **({'sound': build} if own_sound else {}))


def emit(name, values):
    """The header block of one kernel."""
    sha = bytes.fromhex(values['kernel_sha256'])
    lines = ['#elif KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_' + name]
    if 'sound' in values:
        lines.append('#define KUI_WINCE_CDDA_WORMS_SOUND KUI_WINCE_CDDA_WORMS_SOUND_' + values['sound'])
    for key in HEADER_KEYS:
        value = values[key]
        text = (str(value) if key == 'kernel_bytes' else
                '(-0x%x)' % -value if value < 0 else '0x%x' % value)
        lines.append('#define KUI_WINCE_CDDA_WORMS_%s %s' % (key.upper(), text))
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
        if not sha or set(values) != set(HEADER_KEYS):
            raise ValueError('Header block for %s is incomplete' % name)
        sound = re.search(r'#define KUI_WINCE_CDDA_WORMS_SOUND KUI_WINCE_CDDA_WORMS_SOUND_(\w+)\n', block)
        if sound:
            values['sound'] = sound.group(1)
        values['kernel_sha256'] = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', sha.group(1))).hex()
        out[name] = values
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--reference', type=Path, required=True, help='Worms Armageddon US 0WINCEOS.BIN')
    parser.add_argument('kernels', nargs='*', help='NAME=PATH, NAME one of ' + ', '.join(CANDIDATES))
    parser.add_argument('--emit', action='store_true', help="print each kernel's header block")
    parser.add_argument('--output', type=Path)
    parser.add_argument('--check-header', action='store_true')
    args = parser.parse_args()
    known = dict(CANDIDATES, **{REFERENCE_NAME: REFERENCE_SHA256})
    report = {'schema': 'kui.wince.cdda-worms-kernels.v1', 'reference': REFERENCE_NAME,
              'reference_sha256': REFERENCE_SHA256, 'kernels': {}}
    loaded = {}
    for name, path in [(REFERENCE_NAME, args.reference)] + [tuple(i.split('=', 1)) for i in args.kernels]:
        raw = Path(path).read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        if known.get(name) != digest:
            parser.error('%s is not the recorded kernel of %s' % (path, name))
        loaded[name] = (inventory(path, raw), raw, digest)
    reference = loaded[REFERENCE_NAME][0]
    for name, (rom, raw, digest) in loaded.items():
        sound_reference = loaded.get(sound_build(name), (None,))[0]
        values = dict(derive(reference, rom, raw, name, sound_reference), kernel_sha256=digest)
        report['kernels'][name] = values
        print('%-20s %s shift %+#8x  ROMHDR %08x crc %08x  TOCs %08x %08x %08x  nk.exe words moved %d of %d'
              % (name, digest[:12], values['data_shift'], values['romhdr'], values['romhdr_crc'],
                 values['coredll_toc'], values['sndcore_toc'], values['dsound_toc'],
                 values['nk_words_moved'], values['nk_words_differing']))
        # A 64 KiB move also explains a word that differs by one in its low
        # byte, so a nonzero count here needs a look at those words.
        if any(values['dll_words_straddled'].values()):
            print('  words explained only at an odd offset: %s' % values['dll_words_straddled'])
        if args.emit:
            print(emit(name, values), end='')
    if args.check_header:
        recorded = header_values()
        for name, values in report['kernels'].items():
            want = {key: values[key] for key in HEADER_KEYS + ('kernel_sha256',) + (('sound',) if 'sound' in values else ())}
            if recorded.get(name) != want:
                raise SystemExit('Header values for %s differ: %s against %s' % (name, recorded.get(name), want))
        print('Header agrees with the kernels')
    if args.output:
        args.output.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
