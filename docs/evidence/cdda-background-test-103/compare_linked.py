#!/usr/bin/env python3
"""Compare two linked SH-4 images (built with --emit-relocs) function by function.

usage: compare_linked.py A.elf B.elf [--tools DIR]

A 32-bit word with an address relocation counts as equal when it names the same
symbol and offset in both files (or the same bytes of constants), whatever its
address. A branch that leaves its function counts as equal when it lands on the
same symbol and offset. Everything else is compared byte for byte. Prints the
functions and data objects that are only in one file, and those that differ.
"""
import subprocess, sys, struct, bisect, hashlib, os

def run(*a):
    return subprocess.check_output(a, text=True)

class Image:
    def __init__(self, path, tools):
        self.path = path
        t = lambda n: os.path.join(tools, n) if tools else n
        self.sections = {}
        for line in run(t('sh-elf-readelf'), '-S', '-W', path).splitlines():
            line = line.replace('[ ', '[')
            f = line.split()
            if len(f) > 6 and f[0].startswith('[') and f[0].endswith(']') and f[2] in ('PROGBITS', 'NOBITS'):
                self.sections[f[1]] = dict(addr=int(f[3], 16), off=int(f[4], 16), size=int(f[5], 16), kind=f[2])
        self.raw = open(path, 'rb').read()
        self.symbols = []            # (addr, size, name, type)
        for line in run(t('sh-elf-nm'), '-n', '-S', path).splitlines():
            f = line.split()
            if len(f) == 4:
                self.symbols.append((int(f[0], 16), int(f[1], 16), f[3], f[2]))
        self.symbols.sort()
        self.starts = [s[0] for s in self.symbols]
        self.values = {}
        for line in run(t('sh-elf-nm'), path).splitlines():
            f = line.split()
            if len(f) == 3:
                self.values[f[2]] = int(f[0], 16)
        self.relocs = {}             # address of the word -> target address
        current = None
        for line in run(t('sh-elf-readelf'), '-r', '-W', path).splitlines():
            if line.startswith('Relocation section'):
                current = line.split("'")[1]
                continue
            f = line.split()
            if current and not current.startswith('.rela.debug') and len(f) >= 5 and f[2].startswith('R_SH_'):
                if f[2] == 'R_SH_DIR32':
                    # The linked word itself is the target: this toolchain keeps
                    # the addend in place and prints the section's start here.
                    self.relocs[int(f[0], 16)] = 'word'
                elif f[2] not in ('R_SH_NONE',):
                    self.relocs.setdefault(int(f[0], 16), ('other', f[2]))
    def bytes_at(self, addr, size):
        for s in self.sections.values():
            if s['addr'] <= addr and addr + size <= s['addr'] + s['size']:
                if s['kind'] == 'NOBITS':
                    return None
                o = s['off'] + addr - s['addr']
                return self.raw[o:o + size]
        return None
    def section_of(self, addr):
        for name, s in self.sections.items():
            if s['addr'] <= addr < s['addr'] + s['size']:
                return name
        for name, s in self.sections.items():
            if addr == s['addr'] + s['size']:
                return name + '(end)'
        return None
    def name(self, addr):
        """A position-independent name for an address."""
        for alias in (addr, addr ^ 0x20000000):
            i = bisect.bisect_right(self.starts, alias) - 1
            while i >= 0 and self.symbols[i][0] == self.symbols[max(i - 1, 0)][0] and i > 0 and self.symbols[i - 1][1] >= self.symbols[i][1]:
                i -= 1
            if i >= 0:
                a, size, name, kind = self.symbols[i]
                if a <= alias < a + max(size, 1):
                    if name.startswith('_CSWTCH.'):
                        # A switch table the compiler numbers: named by its bytes.
                        name = 'CSWTCH:' + (self.bytes_at(a, size) or b'').hex()
                    return '%s+0x%x%s' % (name, alias - a, '' if alias == addr else '^alias')
        sec = self.section_of(addr)
        if sec and sec.startswith('.rodata'):
            data = self.bytes_at(addr, 16) or b''
            return 'rodata:' + data.hex()
        for n, v in self.values.items():
            if v == addr and n.startswith('__'):
                return n
        return '%s@unnamed' % sec

def function_tokens(img, addr, size):
    data = img.bytes_at(addr, size)
    out, at = [], 0
    while at < size:
        here = addr + at
        if here in img.relocs and at + 4 <= size:
            target = img.relocs[here]
            out.append(('reloc', img.name(struct.unpack_from('<I', data, at)[0]) if target == 'word' else str(target)))
            at += 4
            continue
        if at + 2 > size:
            out.append(('byte', data[at:at + 1])); at += 1; continue
        word = struct.unpack_from('<H', data, at)[0]
        top = word >> 12
        if top in (0xA, 0xB) and not (here & 1):
            disp = word & 0xFFF
            if disp & 0x800: disp -= 0x1000
            target = here + 4 + disp * 2
            if not (addr <= target < addr + size):
                out.append(('far', word, img.name(target))); at += 2; continue
        out.append(('word', word)); at += 2
    return out

def same_unit(x, y):
    # A word that reads as a branch out of its function may be a constant
    # (0xA05F... is a register address): the same bytes are the same constant.
    if x == y: return True
    if x[0] == 'far' and y[0] == 'far': return x[1] == y[1]
    if {x[0], y[0]} == {'far', 'word'}: return x[1] == y[1]
    return False

def same_units(ta, tb):
    return len(ta) == len(tb) and all(same_unit(x, y) for x, y in zip(ta, tb))

def show(u):
    return '0x%04x' % u[1] if u[0] == 'word' else '%s 0x%04x to %s' % (u[0], u[1], u[2]) if u[0] == 'far' else '%s %s' % u

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    tools = None
    if '--tools' in sys.argv: tools = sys.argv[sys.argv.index('--tools') + 1]; args.remove(tools)
    A, B = Image(args[0], tools), Image(args[1], tools)
    def objects(img, kinds):
        seen = {}
        for a, size, name, kind in img.symbols:
            if kind in kinds and size: seen.setdefault(name, (a, size))
        return seen
    fa, fb = objects(A, 'tT'), objects(B, 'tT')
    print('functions: %d and %d' % (len(fa), len(fb)))
    for n in sorted(set(fa) - set(fb)): print('only in the first:  %s (%d bytes)' % (n, fa[n][1]))
    for n in sorted(set(fb) - set(fa)): print('only in the second: %s (%d bytes)' % (n, fb[n][1]))
    same = moved = 0
    for n in sorted(set(fa) & set(fb)):
        ta, tb = function_tokens(A, *fa[n]), function_tokens(B, *fb[n])
        if same_units(ta, tb):
            same += 1; moved += fa[n][0] != fb[n][0]
            continue
        firsts = [i for i, (x, y) in enumerate(zip(ta, tb)) if not same_unit(x, y)]
        print('DIFFERS: %s, %d and %d bytes, %d of %d units differ' % (n, fa[n][1], fb[n][1], len(firsts), min(len(ta), len(tb))))
        if fa[n][1] == fb[n][1]:
            for i in firsts[:12]: print('    unit %d: %s  ->  %s' % (i, show(ta[i]), show(tb[i])))
    print('equal functions: %d (%d of them at another address)' % (same, moved))
    da, db = objects(A, 'dDrRbB'), objects(B, 'dDrRbB')
    for d, img in ((da, A), (db, B)):
        for n in [n for n in d if n.startswith('_CSWTCH.')]:
            place = d.pop(n)
            d['CSWTCH:' + (img.bytes_at(*place) or b'').hex()[:24]] = place
    for n in sorted(set(da) - set(db)): print('data only in the first:  %s (%d bytes)' % (n, da[n][1]))
    for n in sorted(set(db) - set(da)): print('data only in the second: %s (%d bytes)' % (n, db[n][1]))
    for n in sorted(set(da) & set(db)):
        if da[n][1] != db[n][1]:
            print('data size differs: %s, %d and %d bytes' % (n, da[n][1], db[n][1]))
        else:
            xa, xb = A.bytes_at(*da[n]), B.bytes_at(*db[n])
            if xa is not None and xb is not None and xa != xb:
                ta, tb = function_tokens(A, *da[n]), function_tokens(B, *db[n])
                if not same_units(ta, tb): print('data bytes differ: %s' % n)
    for sec in ('.rodata', '.data', '.vmu_native_worker_exports', '.exports', '.context'):
        if sec in A.sections and sec in B.sections:
            sa, sb = A.sections[sec], B.sections[sec]
            ta, tb = function_tokens(A, sa['addr'], sa['size']), function_tokens(B, sb['addr'], sb['size'])
            bad = [i for i, (x, y) in enumerate(zip(ta, tb)) if not same_unit(x, y)]
            print('section %s: %d and %d bytes, %s' % (sec, sa['size'], sb['size'], 'equal' if same_units(ta, tb) else 'DIFFERS in %d units' % len(bad)))
            if len(ta) == len(tb):
                for i in bad[:12]: print('    unit %d: %s  ->  %s' % (i, show(ta[i]), show(tb[i])))
    for sec in ('.text', '.bss', '.stack'):
        if sec in A.sections and sec in B.sections:
            print('section %s: %d and %d bytes' % (sec, A.sections[sec]['size'], B.sections[sec]['size']))

main()
