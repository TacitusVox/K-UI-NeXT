#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Does a program ever ask the drive to play a CD track, and from where?

usage: python3 -I play_callers.py [--base 8C010000] <program> [<program> ...]

For programs built with Sega's gdFs library, which plays CD tracks for a
game. The way from the game to the drive has four steps. The script walks
them backwards:

  1. the drive's request call (BIOS vector 8C0000BC, function 0);
  2. the driver routines that send command 20 (play by track), 21 (play
     by sector), 22 (pause) and 23 (carry on), and the driver table that
     names them;
  3. the library routines that call through that table, and the interface
     table that names them;
  4. the public entry points, which jump through the interface table, and
     every place in the program that names an entry point.

A place that names an address is a relative branch (BSR, BRA) or an
aligned word that holds the address: the literal a load uses, or an entry
of a data table. A routine that nothing names is never run, unless its
address is computed; the script therefore also lists the BSRF and BRAF
instructions whose register is loaded with an offset that lands on a play
routine (none in any program of this study). Two lines are controls: how
many of the library's other entry points the program uses, and where it
loads the table's cell outside an entry point (the library's own start and
finish, which write it).

Prints addresses, commands and counts only.
"""
import struct
import sys

VECTOR = 0x8C0000BC
NAMES = {20: 'play by track', 21: 'play by sector', 22: 'pause',
         23: 'carry on'}
SLOT = {20: 10, 21: 11, 22: 12, 23: 13}


class Program:
    def __init__(self, path, base=0x8C010000):
        self.data = open(path, 'rb').read()
        self.base = base
        self.size = len(self.data)
        n = self.size // 2
        self.code = struct.unpack('<%dH' % n, self.data[:n * 2])
        self.word = struct.unpack('<%dI' % (self.size // 4),
                                  self.data[:self.size // 4 * 4])
        self.branches = {}   # target -> [pc] of BSR and BRA
        self.literal = {}    # value  -> [(pc, register)] of loads
        self.words = {}      # value  -> [address] of aligned words
        for i, op in enumerate(self.code):
            top = op & 0xF000
            if top == 0xD000:
                k = (((i * 2 + base) & ~3) + 4 + (op & 0xFF) * 4 - base) // 4
                if k < len(self.word):
                    self.literal.setdefault(self.word[k], []).append(
                        (base + i * 2, (op >> 8) & 15))
            elif top in (0xA000, 0xB000):
                d = op & 0xFFF
                if d & 0x800:
                    d -= 0x1000
                self.branches.setdefault(base + i * 2 + 4 + d * 2, []).append(
                    base + i * 2)
        for i, v in enumerate(self.word):
            if base <= v < base + self.size:
                self.words.setdefault(v, []).append(base + i * 4)

    def inside(self, a, n=1):
        return self.base <= a and a + n <= self.base + self.size

    def h(self, a):
        return self.code[(a - self.base) // 2] if self.inside(a, 2) else None

    def w(self, a):
        return self.word[(a - self.base) // 4] if self.inside(a, 4) else None

    def named(self, target):
        return self.branches.get(target, []), self.words.get(target, [])

    def users(self, target):
        """Where the program names target: branches, then the loads that
        use a word holding it, then words no load uses."""
        branches, words = self.named(target)
        loads = self.literal.get(target, [])
        used = {(pc & ~3) + 4 + (self.h(pc) & 0xFF) * 4 for pc, _ in loads}
        return branches + [pc for pc, _ in loads] + [
            a for a in words if a not in used]


def request_wrappers(p):
    """Entries of the wrappers for function 0 of the drive's file calls:
    r7 = 0 (the function), r6 = 0 (the drive group), jump through the cell."""
    out = set()
    for pc, reg in p.literal.get(VECTOR, []):
        r7 = r6 = None
        entry = pc
        for a in range(pc - 6, pc + 10, 2):
            op = p.h(a)
            if op is None:
                continue
            if op & 0xF0FF == 0x402B:  # the jump ends the wrapper
                op = p.h(a + 2) or 0
                if op & 0xFF00 == 0xE700 and r7 is None:
                    r7 = op & 0xFF
                if op & 0xFF00 == 0xE600 and r6 is None:
                    r6 = op & 0xFF
                break
            if op & 0xFF00 == 0xE700 and r7 is None:
                r7 = op & 0xFF
                entry = min(entry, a)
            elif op & 0xFF00 == 0xD700 and r7 is None:
                r7 = p.w((a & ~3) + 4 + (op & 0xFF) * 4)
                entry = min(entry, a)
            elif op & 0xFF00 == 0xE600 and r6 is None:
                r6 = op & 0xFF
                entry = min(entry, a)
        if r7 == 0 and r6 == 0:
            out.add(entry)
    return out


def sets_r4(op):
    """An instruction that puts something other than a constant in r4."""
    return op & 0x0F00 == 0x0400 and (
        op & 0xF000 in (0x3000, 0x5000, 0x6000, 0x7000, 0x9000, 0xD000))


def command_at(p, pc, reg):
    """The command number (r4) of the request call whose address the load
    at pc puts in reg, or None if it is not a constant set close by."""
    r4 = None
    for a in range(pc - 2, pc - 14, -2):
        op = p.h(a)
        if op is None or op == 0x000B or op & 0xF0FF == 0x400B or sets_r4(op):
            break
        if op & 0xFF00 == 0xE400:
            r4 = op & 0xFF
            break
    for a in range(pc + 2, pc + 24, 2):
        op = p.h(a)
        if op is None:
            break
        jump = op in (0x400B | reg << 8, 0x402B | reg << 8)
        if jump:                      # the slot after the jump runs first
            op = p.h(a + 2) or 0
        if op & 0xFF00 == 0xE400:
            r4 = op & 0xFF
        elif sets_r4(op):
            r4 = None
        if jump:
            break
    return r4


def command_routines(p, wrappers):
    """command -> [address of the load that names the request wrapper];
    None collects the loads whose command is not a constant."""
    out = {}
    for w in wrappers:
        for pc, reg in p.literal.get(w, []):
            out.setdefault(command_at(p, pc, reg), []).append(pc)
    return out


def entry_word(p, pc, reach):
    """The nearest routine at or before pc that a word names."""
    for a in range(pc, pc - reach, -2):
        words = p.named(a)[1]
        if words:
            return a, words
    return None, []


def slot_calls(p, slot):
    """Calls of the form driver->table[slot]: load +12, load slot, jsr."""
    out = set()
    for i, op in enumerate(p.code):
        if op & 0xF00F != 0x5003:
            continue
        rb = (op >> 8) & 15
        for k in range(i + 1, min(len(p.code), i + 6)):
            o = p.code[k]
            if o & 0xF00F == 0x5000 | slot and (o >> 4) & 15 == rb:
                rc = (o >> 8) & 15
                for j in range(k + 1, min(len(p.code), k + 8)):
                    if p.code[j] in (0x400B | rc << 8, 0x402B | rc << 8):
                        out.add(p.base + j * 2)
                        break
                break
    return sorted(out)


def entry_points(p):
    """cell -> {offset: [entry]}: routines that load a cell's address and
    the cell, then jump through the word at an offset from it."""
    out = {}
    for i, op in enumerate(p.code[:-2]):
        if op & 0xFF00 == 0xE000 and not op & 0x83:  # mov #offset,r0
            o = p.code[i + 1]                        # mov.l @(r0,rA),rB
            if o & 0xF00F != 0x000E:
                continue
            offset, rb, after = op & 0xFF, (o >> 8) & 15, i + 2
        elif op & 0xF000 == 0x5000:                  # mov.l @(offset,rA),rB
            offset, rb, after = (op & 15) * 4, (op >> 8) & 15, i + 1
        else:
            continue
        if not any(q in (0x402B | rb << 8, 0x400B | rb << 8)
                   for q in p.code[after:after + 4]):
            continue
        for k in range(i - 1, max(-1, i - 12), -1):
            if p.code[k] == 0x000B:                  # another routine's end
                break
            if p.code[k] & 0xF000 == 0xD000:
                pc = p.base + k * 2
                cell = p.w((pc & ~3) + 4 + (p.code[k] & 0xFF) * 4)
                # Libraries up to 1.07 save R14 before the load: the
                # routine then starts one instruction earlier.
                if k and p.code[k - 1] == 0x2FE6:
                    pc -= 2
                if cell is not None and 0x8C000000 <= cell < 0x8D000000:
                    out.setdefault(cell, {}).setdefault(offset,
                                                        []).append(pc)
                break
    return out


def is_interface(p, base, cell, offsets):
    """Is base the table whose address the library keeps in cell? Either
    both addresses are loaded within 32 bytes of each other (the library's
    start routine), or a word names base and every entry point of the cell
    (20 or more offsets) finds a routine's address in the table."""
    if any(abs(a - b) <= 32 for a, _ in p.literal.get(base, [])
           for b, _ in p.literal.get(cell, [])):
        return True
    return (base in p.words and len(offsets) >= 20 and
            all(p.inside(p.w(base + x) or 0) for x in offsets))


def study(p):
    """The whole walk. Returns a dictionary of what each step found."""
    r = {'wrappers': sorted(request_wrappers(p)), 'driver': {}, 'library': {},
         'entries': {}, 'interface': []}
    r['commands'] = command_routines(p, r['wrappers'])
    for c in NAMES:
        if c in r['commands']:
            r['driver'][c] = [entry_word(p, pc, 32) + (pc,)
                              for pc in r['commands'][c]]
    for c in sorted(r['driver']):
        for site in slot_calls(p, SLOT[c]):
            entry, words = entry_word(p, site, 0x180)
            if entry is not None:
                r['library'].setdefault(c, []).append((site, entry, words))
    # The interface table names a routine for each of the four commands.
    tables = r['tables'] = entry_points(p)
    for cell, offsets in sorted(tables.items()):
        bases = None
        for c in (20, 21, 22, 23):
            found = {w - offset for site, entry, words in r['library'].get(c, [])
                     for w in words for offset in offsets}
            bases = found if bases is None else bases & found
        for base in sorted(bases):
            if is_interface(p, base, cell, offsets):
                r['interface'].append((cell, base))
                for c, rows in r['library'].items():
                    for site, entry, words in rows:
                        for w in words:
                            for pc in offsets.get(w - base, []):
                                r['entries'].setdefault(c, {})[pc] = (
                                    w - base, p.users(pc))
    return r


def computed(p, targets):
    """BSRF and BRAF whose register was just loaded with an offset that
    lands within 16 bytes of one of targets."""
    out = []
    for i, op in enumerate(p.code):
        if op & 0xF0FF not in (0x0003, 0x0023):
            continue
        reg, pc = (op >> 8) & 15, p.base + i * 2
        for k in range(i - 1, max(-1, i - 8), -1):
            o = p.code[k]
            if o & 0xFF00 == 0xD000 | reg << 8:
                a = p.base + k * 2
                v = p.w((a & ~3) + 4 + (o & 0xFF) * 4)
                if v is not None:
                    to = (pc + 4 + v) & 0xFFFFFFFF
                    if any(abs(to - t) < 16 for t in targets):
                        out.append((pc, to))
                break
    return out


def play_uses(r):
    """Where the program asks for a CD track, or None if the walk did not
    reach the entry points. The carry-on routine sends command 20 or 21
    too, to repeat a play that was asked for before: it is left out."""
    if not r['interface']:
        return None
    again = {pc for pc in r['entries'].get(23, {})}
    out = {}
    for c in (20, 21, 22):
        out[c] = sorted({u for pc, (offset, users) in
                         r['entries'].get(c, {}).items() if pc not in again
                         for u in users})
    out[23] = sorted({u for pc in again for u in r['entries'][23][pc][1]})
    return out


def show(numbers):
    return ' '.join('%08X' % n for n in numbers) or 'none'


def report(path, base):
    p = Program(path, base)
    r = study(p)
    print('program of %d bytes at %08X' % (p.size, base))
    print('  1. request call: %s, with commands %s; with a command that is '
          'not a constant: %d place(s)' % (
              show(r['wrappers']),
              ' '.join(str(c) for c in sorted(r['commands'], key=lambda c: c or 0)
                       if c is not None), len(r['commands'].get(None, []))))
    for c in (20, 21, 22, 23):
        for a, words, pc in r['driver'].get(c, []):
            print('  2. command %d, %s: driver routine %s, named at %s' % (
                c, NAMES[c], '%08X' % a if a else '?', show(words)))
    for c in (20, 21, 22, 23):
        for site, entry, words in r['library'].get(c, []):
            print('  3. command %d is sent at %08X in library routine %08X, '
                  'named at %s' % (c, site, entry, show(words)))
    for cell, table in r['interface']:
        print('  4. interface table %08X, held in cell %08X' % (table, cell))
    targets = set()
    for c in (20, 21, 22, 23):
        for pc, (offset, users) in sorted(r['entries'].get(c, {}).items()):
            targets.add(pc)
            print('     offset +%02X (command %d), entry point %08X: used at %s'
                  % (offset, c, pc, show(users)))
    for cell, table in r['interface']:
        offsets = r['tables'][cell]
        play = {o for rows in r['entries'].values() for o, _ in rows.values()}
        other = [sum(len(p.users(pc)) for pc in pcs)
                 for o, pcs in offsets.items() if o not in play]
        print('     control: %d other entry points go through the same table; '
              '%d of them are used, at %d places' % (
                  len(other), sum(1 for n in other if n), sum(other)))
        known = {pc for pcs in offsets.values() for pc in pcs}
        print('     the cell is loaded outside the entry points at: %s' % show(
            a for a, _ in p.literal.get(cell, [])
            if a not in known and a - 2 not in known))
    for rows in r['library'].values():
        targets.update(e for s, e, w in rows)
    print('  computed jumps that land on one of these routines: %d' % len(
        computed(p, targets)))
    uses = play_uses(r)
    if uses is None:
        print('  RESULT: the walk did not reach the entry points')
    else:
        print('  RESULT: places that start a CD track: by track %d, by sector '
              '%d; that pause one: %d; that carry on: %d' % (
                  len(uses[20]), len(uses[21]), len(uses[22]), len(uses[23])))


def main():
    args = sys.argv[1:]
    base = 0x8C010000
    if args and args[0] == '--base':
        base = int(args[1], 16)
        args = args[2:]
    if not args:
        sys.exit(__doc__)
    for a in args:
        report(a, base)


if __name__ == '__main__':
    main()
