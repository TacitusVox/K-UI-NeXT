#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How many of a run's blocks the reader's interrupt sorts under the call rule.

A reading of the desk model beside it (bg_call_model.py), for
docs/background-call-spec.md sections 5.4 and 6: the share of run blocks that
the interrupt sorts at runs' ends, which is what the page word RUN IRQ would
show against RUN BLK. A model on stated inputs, not a measurement.
usage: python3 bg_call_irqshare.py
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bg_call_model as m  # noqa: E402


def main():
    random.seed(7)
    mixed = [random.randint(40, 234) for _ in range(60)]
    original = m.Reader.irq
    total = {"n": 0}

    def irq(self, t):
        before = self.run_blocks
        end = original(self, t)
        total["n"] += self.run_blocks - before
        return end

    m.Reader.irq = irq
    print("Call rule, sixty reads of 40 to 234 blocks: run blocks sorted by the reader's interrupt")
    for label, mode, options in (
            ("one pass a frame, handler's own work 1 ms", "paced", dict(handler=1000.0)),
            ("one pass a frame, handler's own work 2 ms", "paced", dict(handler=2000.0)),
            ("one pass a frame, main thread asks for the next read", "paced", dict(handler=1000.0, chain="main")),
            ("calling without pause", "spin", {})):
        total["n"] = 0
        x = m.play("runcall", mode, mixed, **options)
        print(f"  {label:54} {total['n']:5} of {x.run_blocks:5} ({100 * total['n'] / x.run_blocks:4.1f}%)   "
              f"read {x.read_time / x.reads / 1000:5.1f} ms")
    m.Reader.irq = original


if __name__ == "__main__":
    main()
