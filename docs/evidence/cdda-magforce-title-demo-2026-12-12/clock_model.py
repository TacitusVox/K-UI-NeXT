#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce title study: the game's own millisecond clock, run on a host model of TMU2.

usage: python3 -I -B clock_model.py E_FOLDER U_FOLDER

E_FOLDER and U_FOLDER hold the two programs' 1ST_READ.BIN (T40207D-50 and
T40208N). The files are only read; nothing from them is written anywhere.

The script maps each 1ST_READ.BIN at 8C010000 in the repository's SH-4
interpreter (tests/sh4_mini.py, used here unchanged; this script adds only the
DIV0U and DIV1 instructions the game's divide routines need, and checks them
against Python's division on the game's own routines first). It then:

1. runs the game's TMU2 set-up calls (the prescaler routine with r4 = 0, then
   the start routine) against logged timer registers, to show which registers
   they write;
2. runs the game's millisecond clock routine against a model of TMU2 counting
   down at Pck/4 (12,468,720 Hz, the rate src/dreamcast/sci_async_probe.c
   records) and reloading from TCOR2 on each underflow, and prints the clock
   across one underflow for two reload values: FFFFFFFF (the SH7750's reset
   value) and 00BE41F0 (the value K-UI's KallistiOS writes);
3. replays the title screen's rule on that clock, with no button pressed, at
   60 frames a second, and prints how long after entry the demo branch is
   taken.

The title rule replayed in step 3 is the program's, as title_facts.py checks it
at its addresses: state 0 leaves after 600 ms, state 1 takes the demo branch
when (now - start) > 60000 as a signed compare, state 2 fades for 600 ms. The
interpreter runs only the clock routine and the routines it calls; the title
loop's drawing and controller calls are not run."""
import os
import random
import struct
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', '..', '..', 'tests')))
import sh4_mini  # noqa: E402

BASE = 0x8C010000
HZ = 12_468_720          # TMU2 ticks per second at Pck/4
FRAME = HZ // 60         # ticks per 60 Hz frame
TSTR, TOCR, TCOR2, TCNT2, TCR2 = 0xFFD80004, 0xFFD80000, 0xFFD80020, 0xFFD80024, 0xFFD80028
KOS_RELOAD = 0x00BE41F0
PROGRAMS = {
    # clock routine, TMU2 prescaler routine, TMU2 start routine, unsigned divide, unsigned remainder
    'E': dict(clock=0x8C0171B4, prescaler=0x8C0788C0, start=0x8C0787F0, udiv=0x8C01650C, umod=0x8C016658),
    'U': dict(clock=0x8C0170E0, prescaler=0x8C07833C, start=0x8C07826C, udiv=0x8C01650C, umod=0x8C016658),
}


class Machine(sh4_mini.Machine):
    """sh4_mini plus DIV0U and DIV1 (SH-4 software manual semantics)."""

    def __init__(self):
        super().__init__()
        self.q = self.m = 0

    def _execute(self, op, in_slot):
        r = self.r
        if op == 0x0019:
            self._count('div0u')
            self.q = self.m = self.t = 0
            return
        if op & 0xF00F == 0x3004:
            self._count('div1')
            n, m = op >> 8 & 15, op >> 4 & 15
            old_q = self.q
            self.q = r[n] >> 31
            tmp2 = r[m]
            value = (r[n] << 1 | self.t) & sh4_mini.M32
            before = value
            if old_q == self.m:
                value = (value - tmp2) & sh4_mini.M32
                carry = value > before
            else:
                value = (value + tmp2) & sh4_mini.M32
                carry = value < before
            r[n] = value
            # the manual's case table reduces to: new Q = Q ^ M ^ (borrow or carry)
            self.q = self.q ^ self.m ^ int(carry)
            self.t = int(self.q == self.m)
            return
        super()._execute(op, in_slot)


class Tmu2:
    """TMU2 counting down from `count` at time 0, reloading from `reload` on underflow."""

    def __init__(self, reload, count):
        self.reload, self.count, self.t = reload, count, 0

    def tcnt(self):
        if self.t <= self.count:
            return self.count - self.t
        return self.reload - (self.t - self.count - 1) % (self.reload + 1)


def machine(program_path):
    data = open(program_path, 'rb').read()
    m = Machine()
    m.map(BASE, data)
    m.map(BASE + len(data), bytes(0x8C300000 - BASE - len(data)))  # the program's cleared sections
    m.map(0x8C700000, bytes(0x10000))                                # a stack for the model
    return m


def call(m, address, *args):
    return m.call(address, *args, stack=0x8C710000) & sh4_mini.M32


def check_divide(m, names):
    rng = random.Random(1)
    cases = [(0, 1), (1, 1), (12499, 12500), (12500, 12500), (0xFFFFFFFF, 12500), (4282498575, 12500)]
    cases += [(rng.getrandbits(32), rng.choice([12500, 1000, 600, rng.getrandbits(16) | 1])) for _ in range(300)]
    for a, b in cases:
        if call(m, names['udiv'], a, b) != a // b or call(m, names['umod'], a, b) != a % b:
            raise SystemExit('divide model check failed at %d / %d' % (a, b))
    return len(cases)


def setup_log(path, names):
    m = machine(path)
    regs = {TOCR: 0x00, TSTR: 0x00, TCR2: 0x0020, TCOR2: KOS_RELOAD, TCNT2: 0x00400000}
    log = []

    def dev(address):
        def rd(width):
            return regs[address]

        def wr(value, width):
            log.append((address, width, value))
            regs[address] = value
        return rd, wr
    for a in regs:
        m.devices[a] = dev(a)
    call(m, names['prescaler'], 0)
    call(m, names['start'])
    names_ = {TOCR: 'TOCR', TSTR: 'TSTR', TCR2: 'TCR2', TCOR2: 'TCOR2', TCNT2: 'TCNT2'}
    writes = ', '.join('%s.%s <- %0*X' % (names_[a], {1: 'b', 2: 'w', 4: 'l'}[w], 2 * w, v) for a, w, v in log)
    return writes, regs


def clock_run(path, names, reload, count, entry_ticks, report_jump=False):
    """Start TMU2 at tick 0, enter the title at entry_ticks, replay the title rule."""
    m = machine(path)
    tmu = Tmu2(reload, count)
    m.devices[TCNT2] = (lambda width: tmu.tcnt(), None)

    def clock(t):
        tmu.t = t
        return call(m, names['clock'])

    clock(0)  # the game's first call takes TMU2's reading as its origin
    jump = None
    if report_jump:
        # the first underflow comes when the counter passes 0 at tick count + 1
        before, after = clock(count - FRAME // 2), clock(count + 1 + FRAME // 2)
        jump = (after - before) & sh4_mini.M32
    t = entry_ticks
    start = clock(t)
    state = 0
    demo_at = None
    for frame in range(1, 60 * 75):
        t = entry_ticks + frame * FRAME
        now = clock(t)
        d = (now - start) & sh4_mini.M32
        d = d - (1 << 32) if d & 0x80000000 else d
        if state == 0:
            if not 600 > d:
                state = 1
        elif state == 1:
            if d > 60000:
                demo_at = t
                state = 2
                start = clock(t)
        elif state == 2:
            if not 600 > d:
                return demo_at, t, jump
    return demo_at, None, jump


def seconds(ticks):
    return '%.2f s' % (ticks / HZ)


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    print('TMU2 model: %d ticks a second (Pck/4); one 60 Hz frame = %d ticks' % (HZ, FRAME))
    for key, folder in zip(('E', 'U'), argv):
        names = PROGRAMS[key]
        path = os.path.join(folder, '1ST_READ.BIN')
        print('\n== %s %s' % (key, os.path.basename(os.path.normpath(folder))))
        m = machine(path)
        print('divide routines %08X and %08X checked against Python on %d cases: equal'
              % (names['udiv'], names['umod'], check_divide(m, names)))
        writes, regs = setup_log(path, names)
        print('TMU2 set-up as the program calls it (prescaler routine %08X with r4 = 0, then start routine %08X),'
              % (names['prescaler'], names['start']))
        print('  starting from TCR2 0020, TCOR2 %08X, TSTR 00: writes %s' % (KOS_RELOAD, writes))
        print('  after it: TCR2 %04X, TSTR %02X, TCOR2 %08X (TCOR2 and TCNT2 are not written)'
              % (regs[TCR2], regs[TSTR], regs[TCOR2]))
        cases = [
            ('reset values: TCOR2 FFFFFFFF, TCNT2 FFFFFFFF', 0xFFFFFFFF, 0xFFFFFFFF, [5 * HZ]),
            ('TCOR2 FFFFFFFF, TCNT2 left at 00400000', 0xFFFFFFFF, 0x00400000, [5 * HZ]),
            ('K-UI\'s values: TCOR2 00BE41F0, TCNT2 left at 00400000', KOS_RELOAD, 0x00400000,
             [0x00400000 + 1 + KOS_RELOAD + 1 - int(f * HZ) for f in (0.05, 0.3, 0.6, 0.9, 0.99)]),
        ]
        for label, reload, count, entries in cases:
            first = True
            for entry in entries:
                demo_at, faded, jump = clock_run(path, names, reload, count, entry, report_jump=first)
                if first:
                    print('%s:' % label)
                    print('  the clock across the first underflow (half a frame each side): +%d ms' % jump)
                    first = False
                gap = None
                if reload != 0xFFFFFFFF:
                    # time from title entry to the next underflow
                    nxt = count + 1
                    while nxt <= entry:
                        nxt += reload + 1
                    gap = nxt - entry
                if demo_at is None:
                    print('  title entered at %s: no demo branch within 75 s' % seconds(entry))
                else:
                    print('  title entered at %s%s: demo branch %s after entry; screen faded out %s after entry'
                          % (seconds(entry), '' if gap is None else ' (next underflow %s later)' % seconds(gap),
                             seconds(demo_at - entry), seconds(faded - entry)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
