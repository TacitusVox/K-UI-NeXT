#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter RET study: in the low resident of the RAM-map build
51494846b661 (rebuilt by reader_check.sh), which code can put up the
page titled RET, and what the BIOS menu hook answers.

usage: python3 -I reader_ret_sites.py <resident-sci.elf> <sh-elf-objdump>
           [<resident-sci.bin> <retail-native-standalone.kui>]
With the last two, it also says where the resident's bytes sit in the
module and lists every NUL-delimited "RET" string in the whole module.
"""
import struct
import subprocess
import sys


def elf(path):
    b = open(path, 'rb').read()
    assert b[:4] == b'\x7fELF' and b[4] == 1 and b[5] == 1, 'a 32-bit little-endian ELF'
    shoff, = struct.unpack_from('<I', b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', b, 0x2E)
    secs = []
    for i in range(shnum):
        name, typ, flags, addr, off, size, link, info, align, entsize = \
            struct.unpack_from('<IIIIIIIIII', b, shoff + i * shentsize)
        secs.append(dict(name=name, type=typ, flags=flags, addr=addr, off=off, size=size, link=link))
    strtab = secs[shstrndx]
    for s in secs:
        o = strtab['off'] + s['name']
        s['name'] = b[o:b.index(b'\0', o)].decode()
    syms = []
    for s in secs:
        if s['type'] == 2:  # SYMTAB
            st = secs[s['link']]
            for o in range(s['off'], s['off'] + s['size'], 16):
                nm, val, size, info, other, shndx = struct.unpack_from('<IIIBBH', b, o)
                n = b[st['off'] + nm:b.index(b'\0', st['off'] + nm)].decode()
                # Skip the assembler's local labels (".L..", and "L0^A" for "1:").
                if n and n.isprintable() and not n.startswith('.L') and info & 0xF in (0, 1, 2):
                    syms.append((val, size, n, info & 0xF))
    return b, secs, syms


def main():
    path, objdump = sys.argv[1], sys.argv[2]
    b, secs, syms = elf(path)
    loaded = [s for s in secs if s['flags'] & 2 and s['type'] == 1]   # ALLOC, PROGBITS
    code = [s for s in loaded if s['flags'] & 4]                      # EXECINSTR
    # Code symbols: C functions, and assembly labels (NOTYPE, size 0), which
    # run to the next code symbol.
    inx = lambda a: any(s['addr'] <= a < s['addr'] + s['size'] for s in code)
    marks = sorted({(v, z, n) for v, z, n, t in syms if t in (0, 2) and inx(v)})
    funcs = []
    for i, (v, z, n) in enumerate(marks):
        nxt = next((w for w, _, _ in marks[i + 1:] if w > v), v + max(z, 2))
        funcs.append((v, z if z else nxt - v, n))

    def where(a):
        for v, z, n in funcs:
            if v <= a < v + z:
                return '%s+0x%x' % (n, a - v)
        return '?'

    def sym(name):
        return next(v for v, z, n, t in syms if n == name)

    def word(a):
        for s in loaded:
            if s['addr'] <= a < s['addr'] + s['size'] - 3:
                return struct.unpack_from('<I', b, s['off'] + a - s['addr'])[0]
        return None

    def refs(value):
        """Instructions that load `value` from a literal pool, or branch to it."""
        out = []
        for s in code:
            for o in range(0, s['size'] - 1, 2):
                pc = s['addr'] + o
                op = b[s['off'] + o] | b[s['off'] + o + 1] << 8
                if op & 0xF000 == 0xD000 and word((pc & ~3) + 4 + (op & 0xFF) * 4) == value:
                    out.append((pc, 'loads it'))
                elif op & 0xE000 == 0xA000:                       # bra, bsr
                    d = op & 0xFFF
                    if pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d) == value:
                        out.append((pc, 'bsr' if op & 0x1000 else 'bra'))
        # A pointer stored in data (a table of functions).
        for s in loaded:
            if s in code:
                continue
            for o in range(0, s['size'] - 3, 4):
                if struct.unpack_from('<I', b, s['off'] + o)[0] == value:
                    out.append((s['addr'] + o, 'data word in ' + s['name']))
        return out

    rodata = next(s for s in loaded if s['name'] == '.rodata')
    raw = b[rodata['off']:rodata['off'] + rodata['size']]
    titles = {}
    for t in (b'RET', b'GD STOP'):
        i = -1
        while True:
            i = raw.find(t + b'\0', i + 1)
            if i < 0:
                break
            if i == 0 or raw[i - 1] == 0:
                titles.setdefault(t.decode(), []).append(rodata['addr'] + i)
    print('build string:', [raw[i:raw.index(b'\0', i)].decode() for i in range(len(raw))
                            if raw[i:i + 6] == b'BUILD ' and (i == 0 or raw[i - 1] == 0)])
    for t, addrs in titles.items():
        for a in addrs:
            print('page title %-8r at %08X, used by: %s' % (t, a, [('%08X' % pc, how, where(pc)) for pc, how in refs(a)]))
    # SH ELF symbols carry a leading underscore.
    for name in ('_kui_retail_menu_return', '_kui_retail_menu_hook', '_native_reader_report'):
        a = sym(name)
        print('%-24s at %08X, referenced by: %s' % (name, a, [('%08X' % pc, how, where(pc)) for pc, how in refs(a)]))
    print('menu hook listing (objdump):')
    v, z = next((v, z) for v, z, n in funcs if n == '_kui_retail_menu_hook')
    dis = subprocess.run([objdump, '-d', '--start-address=0x%x' % v, '--stop-address=0x%x' % (v + z), path],
                         capture_output=True, text=True, check=True).stdout
    for line in dis.splitlines():
        if line.strip().startswith(('8c', '8C')) and ':' in line:
            print('  ' + line.strip())
    print('original firmware entry cell: _kui_retail_original_menu at %08X' % sym('_kui_retail_original_menu'))
    if len(sys.argv) > 4:
        res, kui = open(sys.argv[3], 'rb').read(), open(sys.argv[4], 'rb').read()
        at = kui.find(res)
        print('module: %d bytes; the resident image (%d bytes) found once at module offset %s: %s'
              % (len(kui), len(res), hex(at), at >= 0 and kui.find(res, at + 1) < 0))
        rets = [i + 1 for i in range(len(kui) - 4) if kui[i:i + 5] == b'\0RET\0']
        print('NUL-delimited "RET" strings in the whole module: %s; inside the resident image: %s'
              % ([hex(i) for i in rets], [at <= i < at + len(res) for i in rets]))


if __name__ == '__main__':
    main()
