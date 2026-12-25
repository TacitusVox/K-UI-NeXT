# SPDX-License-Identifier: GPL-3.0-only
"""The pack-disc hand-over on the host: a reader's disc entry in Python, and
the prepared sector in the small SH-4 interpreter.

The entry follows the foreground reader's rules (docs/pack-hook-proof-spec.md,
2.3 and 2.4): INIT clears an owned command; a request made while one is owned
returns 0 and shows no page; a refused request shows the page with the three
values it was given; the bytes arrive during EXEC and CHECK; CHECK writes four
status words and gives the command back when it is complete or failed. It
also takes 36 bytes of the caller's stack and leaves junk in r1 to r7.

It checks the stub's code as assembled. It does not check the Dreamcast.
"""
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sh4_mini import Fault, M32, Machine

VECTOR, ENTRY = 0x8C0000BC, 0x8C004100
AREA = 0x8C010000
BORDER, VIDEO = 0xA05F8040, 0xA05F80E8
RAM, RAM_BYTES = 0x8C000000, 0x1000000
READER_STACK = 36
STEP = 0x9E3779B1


class Page(Exception):
    """The reader's stop page: (function, command, LBA, COUNT, DEST)."""

    def __init__(self, *values):
        super().__init__(' '.join('%08X' % v for v in values))
        self.values = values


class Stuck(Exception):
    """The machine reached a branch to itself."""


def pattern(seed, first_word, words):
    return b''.join(struct.pack('<I', (seed + w * STEP) & M32) for w in range(first_word, first_word + words))


class Reader:
    """Mode-1 sectors by FAD, served as the foreground reader serves them."""

    def __init__(self, machine, sectors, per_exec=20 * 512, junk=1):
        self.m, self.sectors, self.per_exec = machine, sectors, per_exec
        self.calls, self.token, self.command = [], 40, None
        self.lowest_stack = M32
        self.random = random.Random(junk)
        self.refuse_silently = {}      # request number -> result, with no page
        self.fail_read = {}            # request number -> error word
        self.no_page = False
        self.requests = 0

    def word(self, address):
        return self.m.read(address, 4)

    def serve(self):
        m = self.m
        function, r4, r5, r6 = m.r[7], m.r[4], m.r[5], m.r[6]
        if r6:
            raise Fault('r6 is %#x at the disc entry, not 0' % r6)
        if m.sr & 0xF0 != 0xF0:
            raise Fault('the disc entry was called with interrupts open')
        self.lowest_stack = min(self.lowest_stack, m.r[15] - READER_STACK)
        for at in range(4, READER_STACK + 4, 4):
            m.write(m.r[15] - at, self.random.getrandbits(32), 4)
        kept = m.r[8:16]
        result = {3: self.init, 0: self.request, 2: self.execute, 1: self.check}[function](r4, r5)
        for i in range(1, 8):
            m.r[i] = self.random.getrandbits(32)
        m.t = self.random.getrandbits(1)
        assert m.r[8:16] == kept
        m.r[0] = result & M32
        m.pc = m.pr

    def init(self, r4, r5):
        self.calls.append(('INIT', r4, r5))
        self.command = None
        return 0

    def request(self, command, address):
        if self.command:
            self.calls.append(('REQUEST while owned',))
            return 0
        p = [self.word(address + 4 * i) for i in range(4)]
        self.calls.append(('REQUEST', command, *p))
        self.requests += 1
        fad, count, destination, flags = p
        refused = (command != 17 or flags or not count or destination & 31 or
                   not 0x8C008000 <= destination <= 0x8D000000 - 2048 * count or
                   any(fad + i not in self.sectors for i in range(count)))
        if refused:
            if self.no_page:
                return 0
            raise Page(0, command, (fad - 150) & M32, count, destination)
        if self.requests in self.refuse_silently:
            return self.refuse_silently[self.requests]
        self.token += 1
        self.command = dict(fad=fad, bytes=count * 2048, to=destination, done=0, error=0)
        return self.token

    def execute(self, r4, r5):
        self.calls.append(('EXEC', r4, r5))
        c = self.command
        if not c or c['done'] == c['bytes'] or c['error']:
            return 0
        if self.requests in self.fail_read:
            c['error'] = self.fail_read[self.requests]
            return 0
        for _ in range(min(self.per_exec, c['bytes'] - c['done']) // 4):
            sector = self.sectors[c['fad'] + c['done'] // 2048]
            self.m.write(c['to'] + c['done'], int.from_bytes(sector[c['done'] % 2048:][:4], 'little'), 4)
            c['done'] += 4
        return 0

    def check(self, token, status):
        self.calls.append(('CHECK', token, status))
        c = self.command
        if not c or token != self.token:
            for i, v in enumerate((5 if token else 0, 0, 0, 0)):
                self.m.write(status + 4 * i, v, 4)
            return -1 if token else 0
        pending = not c['error'] and c['done'] < c['bytes']
        for i, v in enumerate((int(bool(c['error'])), c['error'], c['done'], 4 if pending else 0)):
            self.m.write(status + 4 * i, v, 4)
        if pending:
            return 1
        self.command = None
        return -1 if c['error'] else 2


def machine(base, sector, header, border=0x00123456, video=0x00160000):
    """The state a launcher leaves: the transfer file staged with its sector
    at `base`, junk registers, the disc entry's address in its place."""
    m = Machine()
    ram = m.map(RAM, bytes(RAM_BYTES))
    filler = random.Random(7)
    ram[0x8000:] = filler.randbytes(RAM_BYTES - 0x8000)
    struct.pack_into('<I', ram, VECTOR - RAM, ENTRY)
    at = base - 0x2000 - RAM
    ram[at:at + 0x2000] = header.ljust(0x2000, b'\0')
    ram[base - RAM:base - RAM + 2048] = sector
    m.video = {BORDER: border, VIDEO: video}
    m.video_writes = []
    for register in (BORDER, VIDEO):
        def read(width, r=register):
            assert width == 4
            return m.video[r]

        def write(value, width, r=register):
            assert width == 4
            m.video[r] = value
            m.video_writes.append((r, value))
        m.devices[register] = (read, write)
    m.r = [filler.getrandbits(32) for _ in range(16)]
    m.r[15] = 0x8CFF8000
    m.pr = 0x8C0109AA
    m.pc = base
    m.ram = ram
    return m


def run(m, reader, until, limit=2_000_000):
    """Run until the machine stands at `until`."""
    for _ in range(limit):
        if m.pc == until:
            return
        if m.pc == ENTRY:
            reader.serve()
            continue
        if m.read_code(m.pc) == 0xAFFE:  # bra to itself; step() has no word for it
            raise Stuck()
        m.step()
    raise Fault('step limit reached')
