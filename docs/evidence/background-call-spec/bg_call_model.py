#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A timing model of the Background reader's call rule (docs/background-call-spec.md).

A model on a desk, not a console result. It plays one processor (the game's
main thread, its vertical-blank handler, the reader's interrupt and the game's
GD calls) against the SD wire, for four readers:

  single    today's single-block stream with the 20-block floor (the control)
  wide      the same with the wide tail rule (KUI_BG_TAIL_WIDE)
  runfloor  the run reader as built on 21 December (runs, the floor kept on them)
  runcall   the run reader with the spec's call rule (a call never waits on a run)

and two ways a game can call: "paced" (EXEC and CHECK from the vertical-blank
handler once a frame, the main thread drawing) and "spin" (the main thread
calling without pause, as at a loading screen). Each REQUEST is followed by an
EXEC at once, as the scheduler's own note says Katana does. Times are
microseconds. What the game does (the handler's own work, the work a frame
needs, who asks for the next read) is not measured on the console: those are
parameters, and the tables show how the result moves with them.

The frame figures answer one question: of the vertical blanks that passed
while the reads ran, at how many had the main thread finished a new frame, and
what was the longest stretch without one.

usage: bg_call_model.py [--seed N]
"""
import argparse
import random
import sys

VB = 16683.0          # one vertical blank, us (59.94 Hz)
WIRE = 330.2          # one 516-byte wire block at 12.5 Mbit/s
PRE = 17.2            # end of a reception to the next block's start (cycle 347.4 [console])
POST = 83.0           # check and copy of one block (TAKE 72.4 + FEED 10.7 [console])
IRQ_LAT = 20.8        # interrupt latency [console]
IRQ_OVER = 26.0       # interrupt entry and exit beside PRE + POST (126 us a block [console])
RESTART = 744.0       # CMD12, CMD18 and the token wait, masked [console]
CALL_IN, CALL_OUT = 8.0, 4.0   # a GD call's own entry and exit [estimate]
TARGET = 20
TAIL_EXTRA = 10
HARVEST = 55.0        # sort and copy of one block of a run [estimate: 42 to 70]
RUN_CMD = 150.0       # CMD12 + CMD18 by programmed bytes, masked [estimate, run spec 3.7]
RUN_WAIT = 600.0      # the card's wait before its first token, on the wire [estimate]
RUN_MAX_BYTES, RUN_MIN_BYTES = 65536, 4096
OUT_PER_BLOCK = 446   # 2048 of 2352 bytes a sector: output bytes a card block


class Reader:
    """The reader's state for one read at a time."""

    def __init__(self, kind, cap=64):
        self.kind = kind
        self.cap = cap
        self.n = 0            # blocks of the read
        self.dl = 0           # blocks delivered
        self.since = 0
        self.ready_at = None  # single-block stream: when the block in flight is ready
        self.pending = False  # the service's read is pending (not reported done)
        self.run = None       # (t0, length, harvested): blocks ready at t0 + k * WIRE
        # counts
        self.irq_blocks = self.call_blocks = self.run_blocks = 0
        self.restarts = self.runs = 0

    # ---- a read begins (REQUEST's after) ----
    def begin(self, t, blocks):
        self.n, self.dl, self.pending = blocks, 0, True
        self.ready_at, self.run = None, None
        return self.deliver(t, 0, False)

    def active(self):
        return self.pending and self.dl < self.n

    # ---- single-block stream ----
    def serve(self, t):
        t += PRE
        self.ready_at = t + WIRE if self.dl + 1 < self.n else None
        t += POST
        self.dl += 1
        self.since += 1
        return t

    # ---- runs ----
    def run_len(self):
        left = self.n - self.dl
        region = left * OUT_PER_BLOCK - 512
        if self.kind not in ("runfloor", "runcall") or region < RUN_MIN_BYTES:
            return 0
        return max(0, int((min(region, RUN_MAX_BYTES) - RUN_WAIT / 0.64) // 516))

    def run_arrived(self, t):
        t0, length, _ = self.run
        return max(0, min(length, int((t - t0 + 1e-3) // WIRE)))

    def run_end_time(self):
        t0, length, _ = self.run
        return t0 + length * WIRE

    # ---- one delivery visit: a GD call (irq False) or the interrupt ----
    def deliver(self, t, wait, irq):
        delivered = harvested = 0
        while True:
            if not self.active():
                return t
            if self.run is None and self.ready_at is None:
                length = self.run_len()
                if length >= 1:
                    t += RUN_CMD
                    self.run = (t + RUN_WAIT, length, 0)
                    self.runs += 1
                    self.restarts += 1
                    continue
                t += RESTART if self.kind in ("runfloor", "runcall") or self.dl == 0 else 0.0
                self.restarts += 1
                self.ready_at = t + WIRE
            if self.run is not None:
                t0, length, taken = self.run
                if taken < self.run_arrived(t):
                    if harvested >= self.cap:
                        return t
                    t += HARVEST
                    self.run = (t0, length, taken + 1)
                    self.dl += 1
                    self.since += 1
                    delivered += 1
                    harvested += 1
                    self.run_blocks += 1
                    continue
                if taken >= length:      # the run is used up: the next loop arms or fetches
                    self.run = None
                    continue
                # the run still brings the next block
                if irq or self.kind == "runcall" or delivered >= wait:
                    return t
                t = max(t, t0 + (taken + 1) * WIRE)     # the run reader as built: wait on the run
                continue
            if delivered - harvested >= (8 if irq else max(wait, TARGET) if self.kind == "wide" else TARGET):
                return t
            if self.ready_at > t:
                if delivered >= wait:
                    return t
                t = self.ready_at
            t = self.serve(t)
            delivered += 1
            if irq:
                self.irq_blocks += 1
            else:
                self.call_blocks += 1

    # ---- a GD call ----
    def call(self, t, function):
        """Returns (end time, COMPLETED seen by this CHECK)."""
        t += CALL_IN
        wait = 0
        if self.active() and function in ("EXEC", "CHECK"):
            if self.since < TARGET:
                wait = TARGET - self.since
            if self.kind == "wide":
                left = self.n - self.dl
                if 0 <= left - wait - 1 < TAIL_EXTRA:
                    wait = left
        t = self.deliver(t, wait, False)
        completed = False
        if self.pending and self.dl >= self.n and self.n:
            self.pending = False            # report(): only a GD call reports a read done
            self.done_at = t
        if function == "CHECK" and not self.pending and self.n:
            completed = True
        if function in ("EXEC", "CHECK"):
            self.since = 0
        return t + CALL_OUT, completed

    # ---- the interrupt ----
    def irq_time(self):
        """When the reader's interrupt is next raised, or None."""
        if not self.active():
            return None
        if self.run is not None:
            return self.run_end_time()
        return self.ready_at

    def irq(self, t):
        t += IRQ_LAT
        t = self.deliver(t, 0, True)
        return t + IRQ_OVER


class Result:
    pass


def play(kind, mode, reads, work=6000.0, handler=1000.0, chain="handler", gap=6.0,
         think=0.0, cap=64, irq=True, pair=True, kick=True):
    """Play `reads` (a list of block counts) one after another.

    mode "paced": the vertical-blank handler calls EXEC and CHECK while a read
    is out; the main thread needs `work` us of processor for a frame, then waits
    for the next blank. chain "handler": the handler asks for the next read as
    soon as its CHECK sees the last one done; "main": the main thread does, at
    its next turn. think: processor time the main thread needs between two reads.
    mode "spin": the main thread calls EXEC, CHECK without pause (`gap` us
    between calls); the handler only costs `handler`.
    irq False: the reader's interrupt never runs (a game that keeps interrupts
    masked, or one whose SDK table the reader could not adopt).
    pair False: the handler makes one topping call a frame, not two.
    kick: the game's library follows each REQUEST with an EXEC at once (the
    scheduler's own note: "Katana submits REQUEST and its first EXEC with
    IMASK15"); False leaves the first EXEC to the next blank.
    """
    r = Reader(kind, cap)
    res = Result()
    t = 0.0
    next_vb = VB
    queue = list(reads)
    out = False                 # a read is out (asked for, completion not yet seen)
    want = True                 # the game wants the next read asked for
    think_left = 0.0
    frame_left = work
    flag = True                 # the handler ran since the frame was drawn
    frames = []                 # times at which the main thread finished a frame
    calls = []                  # (start, end, function, in handler)
    read_start = None
    read_times = []
    in_calls = 0.0
    in_irq = 0.0
    spin_next = "EXEC"

    def do_call(t, function, where):
        nonlocal in_calls
        end, completed = r.call(t, function)
        calls.append((t, end, function, where))
        in_calls += end - t
        return end, completed

    def ask(t, where):
        nonlocal out, want, read_start, in_calls
        blocks = queue.pop(0)
        t0 = t
        t += CALL_IN
        t = r.begin(t, blocks) + CALL_OUT
        calls.append((t0, t, "REQUEST", where))
        in_calls += t - t0
        read_start = t0
        out, want = True, False
        if kick:
            t, _ = do_call(t, "EXEC", where)
        return t

    def seen_done(t):
        nonlocal out, want, think_left
        out = False
        read_times.append((read_start, t, r.n))
        if queue:
            want = True
            think_left = think

    while (queue or out) and t < 60e6:
        if t >= next_vb:                                   # the vertical-blank handler
            late = t - next_vb
            next_vb += VB
            while next_vb + VB <= t:
                next_vb += VB                              # blanks missed altogether
            t += handler * 0.5
            if mode == "paced" and out:
                if pair:
                    t, _ = do_call(t, "EXEC", "H")
                t, completed = do_call(t, "CHECK", "H")
                if completed:
                    seen_done(t)
                    if chain == "handler" and want and think_left <= 0 and queue:
                        t = ask(t, "H")
            t += handler * 0.5
            flag = True
            continue
        when = r.irq_time() if irq else None
        if when is not None and when <= t:                 # the reader's interrupt
            t0 = t
            t = r.irq(t)
            in_irq += t - t0
            continue
        # the main thread runs to the next event
        horizon = next_vb if when is None else min(next_vb, when)
        if mode == "spin":
            if want and queue:
                t = ask(t, "M")
            elif out:
                t, completed = do_call(t, spin_next, "M")
                if spin_next == "CHECK" and completed:
                    seen_done(t)
                spin_next = "CHECK" if spin_next == "EXEC" else "EXEC"
                t += gap
            else:
                t = horizon
            continue
        if want and queue and think_left <= 0 and (chain == "main" or not read_times):
            t = ask(t, "M")
            continue
        span = horizon - t
        if think_left > 0:                                 # work between two reads comes first
            used = min(span, think_left)
            think_left -= used
            t += used
            continue
        if not flag:                                       # frame drawn: idle until the handler ran
            t = horizon
            continue
        used = min(span, frame_left)
        frame_left -= used
        t += used
        if frame_left <= 0:
            frames.append(t)
            frame_left = work
            flag = False
    res.time = t
    res.read_time = sum(e - s for s, e, _ in read_times)
    res.blocks = sum(n for _, _, n in read_times)
    res.reads = len(read_times)
    res.in_calls = in_calls
    res.in_irq = in_irq
    res.irq_blocks, res.call_blocks, res.run_blocks = r.irq_blocks, r.call_blocks, r.run_blocks
    durations = [e - s for s, e, _, _ in calls]
    res.calls = len(calls)
    res.over4 = sum(d > 4000 for d in durations)
    res.over8 = sum(d > 8000 for d in durations)
    res.maxc = max(durations) if durations else 0.0
    # Frames: the stretch from the last drawn frame to the end counts too, or a
    # freeze that lasts to the end of the reads would not show.
    marks = [0.0] + frames + [t]
    gaps = [b - a for a, b in zip(marks, marks[1:])]
    res.frames = len(frames)
    res.blanks = int(t // VB)
    res.longest = max(gaps) if mode == "paced" else 0.0
    res.frame_times = frames
    res.call_list = calls
    return res


def row(label, x):
    per = x.read_time / max(1, x.reads)
    text = (f"{label:<10} read {per / 1000:6.1f} ms  in calls {100 * x.in_calls / x.read_time:5.1f}%  "
            f"interrupt {100 * x.in_irq / x.read_time:4.1f}%  single blocks by interrupt {100 * x.irq_blocks / x.blocks:4.1f}%  "
            f"calls/read {x.calls / x.reads:7.1f}  over 4 ms {x.over4 / x.reads:4.2f}  over 8 ms {x.over8 / x.reads:4.2f}  "
            f"longest call {x.maxc / 1000:5.2f} ms")
    if x.longest:
        text += f"  frames drawn {x.frames:3d} of {x.blanks:3d}  longest without a new frame {x.longest / 1000:6.1f} ms"
    return text


KINDS = ("single", "wide", "runfloor", "runcall")


def table(title, mode, reads, kinds=KINDS, **options):
    print(title)
    for kind in kinds:
        print("  " + row(kind, play(kind, mode, reads, **options)))
    print()


def main():
    global HARVEST
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--seed", type=int, default=7, help="seed for the mixed read sizes (default 7)")
    args = parser.parse_args()
    random.seed(args.seed)
    mixed = [random.randint(40, 234) for _ in range(60)]      # 137 blocks on average, as DOA2's reads
    small = [random.randint(21, 30) for _ in range(120)]
    print(f"60 reads of 40 to 234 blocks ({sum(mixed)} blocks), one after another; frame work 6 ms\n")
    for handler in (1000.0, 2000.0, 3000.0):
        table(f"1. paced, the handler asks for the next read; the handler's own work {handler / 1000:.0f} ms",
              "paced", mixed, handler=handler)
    for handler in (1000.0, 2000.0, 3000.0):
        table(f"2. paced, the main thread asks for the next read; the handler's own work {handler / 1000:.0f} ms",
              "paced", mixed, handler=handler, chain="main")
    table("3. paced as 1 (handler 1 ms), but the first EXEC does not follow REQUEST at once",
          "paced", mixed, handler=1000.0, kick=False)
    table("4. paced as 1 (handler 1 ms), the reader's interrupt never let in",
          "paced", mixed, handler=1000.0, irq=False)
    table("5. spin: the main thread calls EXEC and CHECK without pause", "spin", mixed)
    table("6. the main thread calls every 1.5 ms, the reader's interrupt never let in (a boot)",
          "spin", mixed, gap=1500.0, irq=False)
    table("7. one read of 2,122 blocks (DOA2's largest), paced, handler 1 ms", "paced", [2122], handler=1000.0)
    table("8. 120 reads of 21 to 30 blocks, paced, handler 1 ms", "paced", small, handler=1000.0)
    print("9. the new rule against the cost of sorting one block of a run (paced as 1, handler 1 ms)")
    for cost in (42.0, 55.0, 70.0, 83.0):
        HARVEST = cost
        print(f"  {cost:.0f} us  " + row("runcall", play("runcall", "paced", mixed, handler=1000.0)))
    HARVEST = 55.0


if __name__ == "__main__":
    sys.exit(main())
