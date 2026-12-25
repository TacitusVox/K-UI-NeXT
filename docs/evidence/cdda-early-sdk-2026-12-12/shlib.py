# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study (docs/cdda-early-sdk-study.md): small helpers shared by the study's scripts.
Reads the owner's programs in place. Never writes program bytes anywhere. The fingerprints are read from the
repository's own sources, so no program bytes are stored in these scripts either."""
import hashlib, json, os, re, struct, subprocess

LOAD = 0x8c010000
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))


def u16(b, a):
    return struct.unpack_from('<H', b, a)[0]


def u32(b, a):
    return struct.unpack_from('<I', b, a)[0]


def phys(a):
    return a & 0x1fffffff


def normalized(b, at, n, holes):
    """SHA-256 of b[at:at+n] with each 4-byte hole zeroed, as native_sdk_sci_family.inc's normalized()."""
    o = bytearray(b[at:at + n])
    for h in holes:
        o[h:h + 4] = b'\0\0\0\0'
    return hashlib.sha256(bytes(o)).digest()


def fingerprints(path='src/core/native_sdk_sci_family.inc'):
    src = open(os.path.join(REPO, path)).read()
    out = {}
    for m in re.finditer(r'static const uint8_t (\w+)\[32\]=\{(.*?)\};', src, re.S):
        out[m.group(1)] = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', m.group(2)))
    return out


def pc_long(b, at, load=LOAD):
    """MOV.L @(disp,PC),Rn at offset at: (register, literal offset) or None."""
    op = u16(b, at)
    if (op & 0xf000) != 0xd000:
        return None
    lit = ((load + at + 4) & ~3) + 4 * (op & 255) - load
    return (op >> 8) & 15, lit


def pc_word(b, at):
    op = u16(b, at)
    if (op & 0xf000) != 0x9000:
        return None
    return (op >> 8) & 15, at + 4 + 2 * (op & 255)


def word_refs(b, value_set):
    """4-aligned words of b whose value is in value_set (an address in any of its U0/P1/P2 forms)."""
    return [at for at in range(0, len(b) - 3, 4) if u32(b, at) in value_set]


def forms(address):
    p = phys(address)
    return {p, p | 0x80000000, p | 0xa0000000}


def loads_of(b, lit):
    """Every MOV.L @(disp,PC),Rn whose literal is the word at offset lit."""
    out = []
    for at in range(max(0, lit - 1024), lit, 2):
        d = pc_long(b, at)
        if d and d[1] == lit:
            out.append((at, d[0]))
    return out


def corpus(games_dir):
    """{id: path of the boot program} for the 426, from the repository's corpus list."""
    games = json.load(open(os.path.join(REPO, 'docs/evidence/cd-audio-corpus-2026-11-20/games.json')))
    return {g['id']: os.path.join(games_dir, g['id'], g['boot']) for g in games}, {g['id']: g for g in games}


def disasm(path, lo, hi, objdump=None):
    """Disassembly lines of [lo, hi) of a program read in place. For scratch output only, never the repository."""
    objdump = objdump or os.path.join(REPO, '.deps/sh-elf/bin/sh-elf-objdump')
    r = subprocess.run([objdump, '-D', '-EL', '-b', 'binary', '-m', 'sh4', '--adjust-vma=0x%x' % LOAD,
                        '--start-address=0x%x' % lo, '--stop-address=0x%x' % hi, path],
                       capture_output=True, text=True)
    out = []
    for line in r.stdout.splitlines():
        s = line.strip()
        if s[:2] == '8c' and ':' in s[:10]:
            parts = s.split('\t')
            out.append(parts[0].rstrip(':') + '  ' + ' '.join(parts[2:]) if len(parts) > 2 else s)
    return out
