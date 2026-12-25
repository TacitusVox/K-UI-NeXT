# SPDX-License-Identifier: GPL-3.0-only
"""The freeze rows of a trial build, run as linked. toy_freeze_take and the report writer of the build's worker run in
tests/sh4_mini.py (with STC VBR added) on a stack made the way each game makes it: the game's own interrupt entry is
decoded in place, and every push in it is done in its order with values of the test's. The cases for each program: a main
program stopped in a loop, with the controller DMA's interrupt over it; the same with a V-blank handler's interrupt under
that one; an old interrupt's words left in the main program's own frame, above the real ones; an interrupt on the way back from
a disc call, where the reader has just let interrupts in again (its low part, 8C00, or its worker in the lease); and a completion
that ran from the main program itself. Then the four rows as the report writes them. Prints addresses and answers, no program bytes.
usage: B2_CORPUS=DIR python3 -I -B freeze_rows.py TREE BUILD_DIR SH_ELF_NM"""
import os
import re
import struct
import sys
from pathlib import Path

TREE, BUILD, NM = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3]
sys.path.insert(0, str(TREE / 'tests'))
from sh4_mini import Machine, Fault  # noqa: E402

GAMES = Path(os.environ['B2_CORPUS']) / 'games'
ENTRY = {'1230-6107181-STAR-GLADIATOR-2': 0x8C8E4728, '1231-T1204M-STAR-GLADIATOR-2': 0x8C8E4828,
         '891-T1207N-PLASMA-SWORD': 0x8C8E4848, '890-T7005D-50-PLASMA-SWORD': 0x8C8E5B28}
# A place inside the loop of the wait for a free, ready drive (facts.py).
WAIT = {'1230-6107181-STAR-GLADIATOR-2': 0x8C806AD0, '1231-T1204M-STAR-GLADIATOR-2': 0x8C806AD0,
        '891-T1207N-PLASMA-SWORD': 0x8C806AB0, '890-T7005D-50-PLASMA-SWORD': 0x8C807190}
VBR, LEASE, FRAME, REGION = 0x8C00F400, 0x8C923F80, 0x8C00E000, 0xAC940000
ELF = BUILD / 'native-worker.elf'


class Sh4(Machine):
    vbr = VBR

    def _execute(self, op, in_slot):
        if op & 0xF0FF == 0x0022:       # stc vbr,Rn
            self.r[op >> 8 & 15] = self.vbr
            self.pc += 2
            self._count('stc vbr')
            return
        super()._execute(op, in_slot)


def image(name):
    return (GAMES / name / '1ST_READ.BIN').read_bytes()


def half(data, address):
    return struct.unpack_from('<H', data, address - 0x8C010000)[0]


def pushes(data, entry):
    """The interrupt entry's pushes up to its first STC SR,R0, in its order, as names."""
    names, at = [], entry + 2           # the first instruction takes back the R1 of the short stub before it
    single = {0x4F33: 'ssr', 0x4F43: 'spc', 0x4F22: 'pr', 0x4F13: 'gbr', 0x4F23: 'vbr', 0x4F02: 'mach', 0x4F12: 'macl',
              0x4F03: 'sr', 0x4F52: 'fpul', 0x4F62: 'fpscr'}
    while (op := half(data, at)) != 0x0002:
        if op in single:
            names.append(single[op])
        elif op & 0xFF0F == 0x2F06:
            names.append(f'r{op >> 4 & 15}')
        elif op & 0xFF0F == 0xFF0B:
            names.append('fr')
        at += 2
        assert at < entry + 0x100
    return names


class Stack:
    def __init__(self, machine, top):
        self.m, self.sp = machine, top

    def push(self, value):
        self.sp -= 4
        self.m.write(self.sp, value & 0xFFFFFFFF, 4)

    def interrupt(self, names, pc, pr, sr):
        """The game's entry on this stack; the address of the first word above its store is the interrupted SP."""
        sp, known = self.sp, dict(ssr=sr, spc=pc, pr=pr, vbr=VBR, gbr=0x8C7A0000)
        for i, name in enumerate(names):
            self.push(known.get(name, 0x3F800000 + i))
        return sp


def call_sites(data, count, start=0x8C861000):
    """COUNT return addresses in the program: words after a JSR and its delay slot."""
    found, at = [], start
    while len(found) < count:
        if half(data, at) & 0xF0FF == 0x400B:
            found.append(at + 4)
        at += 2
    return found


def literal(data, function):
    """The first PC-relative longword load of a function in the ELF's own text, and its value."""
    for at in range(function, function + 64, 2):
        op = data.read_code(at)
        if op >> 12 == 0xD:
            return data.read(((at + 4) & ~3) + 4 * (op & 255), 4)
    raise SystemExit('no literal')


symbols = Machine.symbols(str(ELF), NM)
state, take = symbols['_state'], symbols['_toy_freeze_take']
writer = symbols['_toy_report_wire.isra.0']
bad = 0
for name, entry in ENTRY.items():
    data = image(name)
    names = pushes(data, entry)
    assert names[:7] == ['ssr', 'spc', 'pr', 'gbr', 'vbr', 'mach', 'macl'], names[:7]
    print(f'{name}: entry {entry:08X}, {len(names)} pushes')
    calls = call_sites(data, 5)
    wait = WAIT[name]

    def machine():
        m = Sh4()
        m.load_elf(ELF)
        m.map(0x0C000000, bytes(0x10000))
        m.map(0x0C010000, data)
        m.map(LEASE & 0x1FFFFFFF, bytes(0x60000))
        m.map(0x0CFF0000, bytes(0x4000))
        return m

    def main_program(m, stale=False):
        """A main program five calls deep with 40 words of locals each; STALE leaves an old store in one of them."""
        s = Stack(m, VBR)
        for i, address in enumerate(calls):
            s.push(address)
            if stale and i == 2:
                s.interrupt(names, 0x8C865432, 0x8C865400, 0x40008000)
            for k in range(40):
                s.push(k)
        return s

    def heartbeat(m, s, sr):
        """The controller server's nine pushes and this worker's frame below them; its three words in the state."""
        for k in range(9):
            s.push(0x8C8B6590 if not k else k)
        s.sp -= 80
        for offset, value in ((24, s.sp), (28, 0x8C8B65FA), (32, sr)):
            m.write(state + 0x40 + offset, value, 4)
        return s

    def answer(m):
        out = 0x8CFF0000
        m.call(take, out, stack=0x8CFF3F00)
        return [m.read(out + 4 * i, 4) for i in range(6)]
    results = {}
    back = {'on the way back from a disc call': 0x8C007018, 'the same, in the worker': 0xAC930000}
    for case in ('interrupt over the main program', 'nested interrupts', 'an old store above', *back, 'the main program itself'):
        m = machine()
        # frame_address, frame_pr and frame_sr: the routine reads them at its first literal + 24, 28 and 32.
        base = literal(m, take)
        assert base == state + 0x40, hex(base)
        s = main_program(m, case == 'an old store above')
        pr = calls[0]
        if case == 'the main program itself':
            sp = heartbeat(m, s, 0x40008001).sp + 80
            want = [0x8C8B65FA, 0, 0x40008001, sp]
        else:
            at = back.get(case, wait)
            sp = s.interrupt(names, at, pr, 0x40008001)
            if case == 'nested interrupts':
                for k in range(20):
                    s.push(k)
                s.interrupt(names, 0x8C8C4100, 0x8C8C40F0, 0x40008041)
            for k in range(12):
                s.push(k)
            heartbeat(m, s, 0x400080F1)
            want = [at, pr, 0x40008001, sp]
        got = answer(m)[:4]
        ok = got == want
        bad += not ok
        print(f'  {case}: PC {got[0]:08X} PR {got[1]:08X} SR {got[2]:08X} SP {got[3]:08X}: {"as made" if ok else "WRONG"}')
        results[case] = m
    # The rows, by the linked report writer, with a disc service of the test's values.
    m = results['interrupt over the main program']
    first = symbols['_toy_freeze_first']
    region_word, lease_word = literal(m, symbols['_reader_capture_region']) + 32, literal(m, writer) + 32
    m.write(region_word, REGION, 4)
    m.write(lease_word, LEASE, 4)
    m.call(take, first, stack=0x8CFF3F00)
    m.write(state + 12, 0x1234, 4)
    at, text, ra = 0x8CFF1000, 0x8CFF1100, 0x8CFF2000
    m.write(at, text, 4)
    m.call(writer, at, text + 1012, ra, stack=0x8CFF3F00)
    out = m.bytes_at(text, m.read(at, 4) - text).decode('ascii')
    rows = re.findall(r'^(A PC .*|B PC .*|S C .*|Q F .*)\n(.*)\n', out, re.M)
    for label, values in rows:
        print(f'  {label}: {values}')
    listed = [int(v, 16) for v in dict((r[0][:1], r[1]) for r in rows)['S'].split()]
    ok = listed == calls[::-1]
    bad += not ok or len(rows) != 4
    print(f'  S row lists the five return addresses, the nearest first: {"yes" if ok else "NO"}; '
          f'{sum(len(a) + len(b) + 2 for a, b in rows)} bytes for the four rows')
print('all as made' if not bad else f'{bad} WRONG')
sys.exit(bad != 0)
