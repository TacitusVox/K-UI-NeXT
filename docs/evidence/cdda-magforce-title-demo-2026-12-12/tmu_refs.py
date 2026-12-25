#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce title study: who names the SH-4 timer unit (TMU) registers, and how.

usage: python3 -I -B tmu_refs.py FILE [FILE...]

FILE is a K-UI module (KUIRUN1: the K-UI runtime or a reader module), a game's
1ST_READ.BIN (loaded at 8C010000) or a game's IP.BIN (loaded at 8C008000).
Game files are only read; nothing from them is written anywhere. The output is
addresses, register names and values.

For each file the script lists every aligned word that names a TMU register
(or IPRA, which holds the TMU interrupt levels), every PC-relative long load of
such a word, and what the next straight-line instructions do through the
loaded register: read or write, width, register, and the value written when a
constant is visible in the same window. It also counts the words at unaligned
offsets and the `mov #-40,Rn; shll16 Rn` sequences that build FFD80000 without
a literal. The follow-up is a reading aid over straight-line code (24
instructions, a call drops r0-r7): it can miss an access, it does not invent
one; each line can be checked against the disassembly at its address."""
import hashlib
import os
import struct
import sys
import zlib

sys.dont_write_bytecode = True

REGS = {
    0xFFD80000: 'TOCR', 0xFFD80004: 'TSTR', 0xFFD80008: 'TCOR0', 0xFFD8000C: 'TCNT0',
    0xFFD80010: 'TCR0', 0xFFD80014: 'TCOR1', 0xFFD80018: 'TCNT1', 0xFFD8001C: 'TCR1',
    0xFFD80020: 'TCOR2', 0xFFD80024: 'TCNT2', 0xFFD80028: 'TCR2', 0xFFD8002C: 'TCPR2',
    0xFFD00004: 'IPRA',
}
M32 = 0xFFFFFFFF


def s8(v):
    return v - 0x100 if v & 0x80 else v


def s12(v):
    return v - 0x1000 if v & 0x800 else v


def load(path):
    data = open(path, 'rb').read()
    info = {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}
    if data[:8] == b'KUIRUN1\0':
        header, size, base = struct.unpack_from('<III', data, 12)
        payload = data[header:header + size]
        info['label'] = data[40:52].rstrip(b'\0').decode('ascii', 'replace')
        info['crc'] = '%08X' % zlib.crc32(payload)
        info['kind'] = 'KUIRUN1 module, payload %d bytes at %08X' % (size, base)
        return payload, base, info
    if os.path.basename(path).upper() == 'IP.BIN':
        info['kind'] = 'IP.BIN, at 8C008000'
        return data, 0x8C008000, info
    info['kind'] = 'program, at 8C010000'
    info['crc'] = '%08X' % zlib.crc32(data)
    return data, 0x8C010000, info


class Image:
    def __init__(self, data, base):
        self.data, self.base = data, base

    def h(self, at):
        off = at - self.base
        if off < 0 or off + 2 > len(self.data):
            return None
        return struct.unpack_from('<H', self.data, off)[0]

    def w(self, at):
        off = at - self.base
        if off < 0 or off + 4 > len(self.data):
            return None
        return struct.unpack_from('<I', self.data, off)[0]


def follow(img, start, tracked):
    """Walk straight-line code from `start` with `tracked` = {reg: address}.
    Returns a list of (pc, 'read'/'write', width, address or None, value or None)."""
    const = {}
    out = []
    pc = start
    steps = 0
    pending_stop = False
    while tracked and steps < 24:
        op = img.h(pc)
        if op is None:
            break
        steps += 1
        n, m, top, low = op >> 8 & 15, op >> 4 & 15, op >> 12, op & 15

        def write_reg(r, value=None):
            tracked.pop(r, None)
            if value is None:
                const.pop(r, None)
            else:
                const[r] = value & M32

        # accesses through a tracked base
        if top == 0x2 and low in (0, 1, 2) and n in tracked:
            out.append((pc, 'write', (1, 2, 4)[low], tracked[n], const.get(m)))
        elif top == 0x6 and low in (0, 1, 2, 4, 5, 6) and m in tracked:
            out.append((pc, 'read', (1, 2, 4)[low % 4], tracked[m], None))
            if low >= 4 and m != n:
                tracked[m] = (tracked[m] + (1, 2, 4)[low % 4]) & M32
        elif top == 0x1 and n in tracked:
            out.append((pc, 'write', 4, (tracked[n] + 4 * low) & M32, const.get(m)))
        elif top == 0x5 and m in tracked:
            out.append((pc, 'read', 4, (tracked[m] + 4 * low) & M32, None))
        elif op >> 8 in (0x80, 0x81) and m in tracked:
            width = 1 if op >> 8 == 0x80 else 2
            out.append((pc, 'write', width, (tracked[m] + width * low) & M32, const.get(0)))
        elif op >> 8 in (0x84, 0x85) and m in tracked:
            width = 1 if op >> 8 == 0x84 else 2
            out.append((pc, 'read', width, (tracked[m] + width * low) & M32, None))
        elif top == 0x0 and low in (4, 5, 6) and n in tracked:
            out.append((pc, 'write', (1, 2, 4)[low - 4], None, const.get(m)))
        elif top == 0x0 and low in (0xC, 0xD, 0xE) and m in tracked:
            out.append((pc, 'read', (1, 2, 4)[low - 0xC], None, None))

        # register updates
        if top == 0x7:
            if n in tracked:
                tracked[n] = (tracked[n] + s8(op & 0xFF)) & M32
            if n in const:
                const[n] = (const[n] + s8(op & 0xFF)) & M32
        elif top == 0xE:
            write_reg(n, s8(op & 0xFF))
        elif top == 0xD:
            write_reg(n, img.w(((pc + 4) & ~3) + 4 * (op & 0xFF)))
        elif top == 0x9:
            v = img.h(pc + 4 + 2 * (op & 0xFF))
            write_reg(n, None if v is None else (v - 0x10000 if v & 0x8000 else v))
        elif top == 0x6 and low == 3:
            if m in tracked:
                tracked[n] = tracked[m]
                const.pop(n, None)
            else:
                write_reg(n, const.get(m))
        elif top == 0x6 and low == 0xB:  # neg
            write_reg(n, None if m not in const else -const[m])
        elif top == 0x6 or top == 0x5 or (top == 0x0 and low in (0xC, 0xD, 0xE)):
            write_reg(n)
        elif top == 0x3 and low not in (0, 2, 3, 6, 7):
            write_reg(n)
        elif top == 0x2 and low in (9, 0xA, 0xB, 0xD):
            write_reg(n)
        elif top == 0x2 and low in (4, 5, 6):
            if n in tracked:
                tracked[n] = (tracked[n] - (1, 2, 4)[low - 4]) & M32
        elif top == 0x4:
            sub = op & 0xFF
            if sub in (0x0B, 0x2B):  # jsr / jmp
                pass
            elif sub in (0x11, 0x15, 0x1B) or low in (0xA, 0xE):
                pass  # cmp/pz, cmp/pl, tas.b, lds, ldc: Rn unchanged
            elif low in (0x2, 0x3):  # sts.l / stc.l: Rn -= 4
                if n in tracked:
                    tracked[n] = (tracked[n] - 4) & M32
            elif low in (0x6, 0x7):  # lds.l / ldc.l: Rn += 4
                if n in tracked:
                    tracked[n] = (tracked[n] + 4) & M32
            else:
                write_reg(n)
        elif top == 0x0 and low in (0x2, 0xA) or op & 0xF0FF == 0x0029:
            write_reg(n)
        elif op >> 8 in (0x84, 0x85, 0x86, 0xC4, 0xC5, 0xC6, 0xC7, 0xC9, 0xCA, 0xCB):
            write_reg(0)
        elif top == 0xF:
            # FPU moves that step an integer register
            if low in (0x9, 0xB):
                tracked.pop(m if low == 0x9 else n, None)

        if pending_stop:
            break
        # control flow
        if op in (0x000B, 0x002B) or top in (0xA,) or (top == 0x4 and op & 0xFF == 0x2B) \
                or (top == 0x0 and op & 0xFF in (0x23,)):
            pending_stop = True  # run the delay slot, then stop
        elif top == 0xB or (top == 0x4 and op & 0xFF == 0x0B) or (top == 0x0 and op & 0xFF == 0x03):
            slot = img.h(pc + 2)
            pc += 2
            if slot is not None:
                # the delay slot runs before the call; a store there is still seen
                sn, sm, stop_, slow = slot >> 8 & 15, slot >> 4 & 15, slot >> 12, slot & 15
                if stop_ == 0x2 and slow in (0, 1, 2) and sn in tracked:
                    out.append((pc, 'write', (1, 2, 4)[slow], tracked[sn], const.get(sm)))
            for r in range(8):
                tracked.pop(r, None)
                const.pop(r, None)
        pc += 2
    return out


def scan(path):
    data, base, info = load(path)
    img = Image(data, base)
    print('== %s' % os.path.join(os.path.basename(os.path.dirname(os.path.abspath(path))), os.path.basename(path)))
    line = '%s: %s bytes, SHA-256 %s' % (info['kind'], format(info['bytes'], ','), info['sha256'])
    if 'label' in info:
        line += ', label %s' % info['label']
    if 'crc' in info:
        line += ', CRC32 %s' % info['crc']
    print(line)
    lits = {}
    for off in range(0, len(data) - 3, 4):
        w = struct.unpack_from('<I', data, off)[0]
        if w in REGS:
            lits[base + off] = w
    unaligned = 0
    for off in range(len(data) - 3):
        if off % 4 and struct.unpack_from('<I', data, off)[0] in REGS:
            unaligned += 1
    built = []
    for off in range(0, len(data) - 1, 2):
        op = struct.unpack_from('<H', data, off)[0]
        if op & 0xF0FF == 0xE0D8:
            r = op >> 8 & 15
            for k in range(1, 5):
                nxt = img.h(base + off + 2 * k)
                if nxt == (0x4028 | r << 8):
                    built.append(base + off)
                    break
    if 'label' in info:
        # kui_retail_bootstrap_enter's last 18 instructions (src/loader/retail_stage.S): r0-r13 = 0,
        # clrmac, clrt, jmp @r14, r14 = 0. Found once means the stage is stored unpacked in this file,
        # so the scan below covers the code that runs up to the game's bootstrap 2.
        tail = b''.join(struct.pack('<H', h) for h in [0xE000 | r << 8 for r in range(14)] + [0x0028, 0x0008, 0x4E2B, 0xEE00])
        hits, at = [], data.find(tail)
        while at >= 0:
            hits.append(base + at)
            at = data.find(tail, at + 1)
        print('the stage\'s jump into bootstrap 2 (end of kui_retail_bootstrap_enter): %s' % (
            ' '.join('%08X' % a for a in hits) if hits else 'not in this file'))
    print('aligned words naming a TMU register or IPRA: %d; at unaligned offsets: %d; '
          '`mov #-40,Rn; shll16 Rn` sequences: %d%s' % (
              len(lits), unaligned, len(built), (' at ' + ' '.join('%08X' % a for a in built)) if built else ''))
    loads = []
    for off in range(0, len(data) - 1, 2):
        op = struct.unpack_from('<H', data, off)[0]
        if op >> 12 == 0xD:
            pc = base + off
            at = ((pc + 4) & ~3) + 4 * (op & 0xFF)
            if at in lits:
                loads.append((pc, op >> 8 & 15, lits[at], at))
    loaded = {at for _, _, _, at in loads}
    for at in sorted(lits):
        if at not in loaded:
            print('  word %08X = %08X (%s): no PC-relative long load reads it' % (at, lits[at], REGS[lits[at]]))
    summary = {}
    for pc, reg, value, at in loads:
        accesses = follow(img, pc + 2, {reg: value})
        if not accesses:
            print('  %08X loads %s (%08X) into r%d: no access through it in the next straight-line instructions'
                  % (pc, REGS[value], value, reg))
            continue
        parts = []
        for apc, kind, width, address, written in accesses:
            name = REGS.get(address, '?' if address is None else '%08X' % address)
            text = '%s %s.%s at %08X' % (kind, name, {1: 'b', 2: 'w', 4: 'l'}[width], apc)
            if kind == 'write' and written is not None:
                text += ' <- %0*X' % (2 * width, written & ((1 << 8 * width) - 1))
            parts.append(text)
            summary.setdefault(name, {'read': 0, 'write': 0})[kind] += 1
        print('  %08X loads %s (%08X) into r%d: %s' % (pc, REGS[value], value, reg, '; '.join(parts)))
    print('  accesses seen, by register: ' + (', '.join(
        '%s %d read %d write' % (k, v['read'], v['write']) for k, v in sorted(summary.items())) or 'none'))
    return summary


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    for path in argv:
        scan(path)
        print()
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
