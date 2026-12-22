#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The run reader's speed estimate (docs/run-reader-spec.md section 4).

Arithmetic on records and on the host model's counts (counts.txt beside this
file). Nothing here is measured on a run reader: none exists. Run it with no
arguments.

The wire. The card sends a block as a token, 512 data bytes and two CRC
bytes, and one fill byte before the next token when it is clocked without a
stop: 516 bytes at 0.640 us [console, 2 October, sci-async-speed-cmd18].

Today's stream takes each block in a reception of its own: 513 bytes by the
channel, then the reader's turn (the end of the reception, the port's reset,
the token's wait, the channel's start) in place of the three bytes the wire
would need. One block all in: 377.9 us [console, 2 October, K-UI's own test
of the stream on a quiet bus, sci-async-cmd18-stream].

A run's reception of n blocks takes 513 + (n - 1) * 516 bytes by the channel
and then the same turn once [design], with two things added to it: the walk
over what arrived and the purge of a longer span [estimate, EXTRA_US].
"""
from pathlib import Path

BYTE_US = 0.640               # [console, 2 Oct]
BLOCK_BYTES = 516             # token, data, CRC16, one fill byte [console, 2 Oct]
TODAY_US = 377.9              # one block all in, today's stream [console, 2 Oct]
EXTRA_US = (4.0, 8.0, 16.0)   # the walk and the longer purge, per reception: low, taken, high [estimate]
RESTART_US = 2000.0 + 150.0   # the card's wait to its first block [console, Test 76] and the commands [estimate]
LOST = (("stage 1's launch", 764, 90925), ("the first probe's launch", 397, 66165),
        ("the second probe's launch", 438, 66171))   # blocks that lost a byte, of blocks by the channel [console]

WIRE_US = BLOCK_BYTES * BYTE_US
TURN_US = TODAY_US - 513 * BYTE_US           # between one block's last stored byte and the next block's first
OVER_US = TURN_US - 3 * BYTE_US              # what a reception's end costs beyond the wire's own three bytes


def per_block(blocks, ends, extra):
    """Microseconds per block where `ends` receptions brought `blocks` blocks."""
    return WIRE_US + ends * (OVER_US + extra) / blocks


def percent(us):
    return 100.0 * WIRE_US / us


def main():
    print("The wire's limit: %d bytes, %.2f us a block, %.0f KiB/s." % (BLOCK_BYTES, WIRE_US, 0.5e6 / WIRE_US))
    print("Today's stream: %.1f us a block, %.1f%% of the limit; its turn between two blocks %.1f us," %
          (TODAY_US, percent(TODAY_US), TURN_US))
    print("%.1f us more than the three bytes the wire needs there." % OVER_US)
    print()
    print("Receptions of n blocks without an end (extra per reception %.0f / %.0f / %.0f us):" % EXTRA_US)
    for n in (2, 3, 4, 6, 8, 12, 16):
        us = [per_block(n, 1, x) for x in EXTRA_US]
        print("  n = %2d: %.1f us a block, %.1f%% of the limit (%.1f%% to %.1f%%)" %
              (n, us[1], percent(us[1]), percent(us[2]), percent(us[0])))
    print()
    print("Whole reads on the host model (counts.txt): what the design did with each, and what")
    print("that would take on the wire. Blocks: those that came over the wire for the read.")
    kinds = ("2048-byte image", "2352-byte image, 2048 bytes of each sector delivered",
             "2352-byte image, whole sectors delivered")
    seen = set()
    for line in (Path(__file__).with_name("counts.txt")).read_text().splitlines():
        w = line.split()
        f = dict(zip(w[1::2], w[2::2]))
        kind, cold, sectors = int(f["kind"]), int(f["cold"]), int(f["sectors"])
        if (kind, cold, sectors) in seen:
            continue        # both ways of driving the reader give the same counts
        if not any(k == kind for k, _, _ in seen):
            print("  " + kinds[kind] + ":")
        seen.add((kind, cold, sectors))
        alone, receptions, lifted = int(f["alone"]), int(f["receptions"]), int(f["lifted"])
        blocks, ends = alone + lifted, alone + receptions
        us = per_block(blocks, ends, EXTRA_US[1])
        print("    %3d sectors%s: %4d blocks in %3d receptions and %d alone: %.1f us a block, %.1f%%" %
              (sectors, " from a card start" if cold else "", blocks, receptions, alone, us, percent(us)))
    print()
    print("Lost bytes on Dead or Alive 2 with today's kind of reception [console], each costing a")
    print("restart of %.2f ms and half a block:" % (RESTART_US / 1000.0))
    for name, lost, blocks in LOST:
        rate = lost / blocks
        cost = rate * (RESTART_US + WIRE_US / 2.0)
        print("  %s: %d of %d blocks, %.2f%%: %.1f us a block on average" % (name, lost, blocks, 100.0 * rate, cost))
        print("    today %.1f us a block (%.1f%%); with receptions of 8 and the same count of lost bytes"
              " per block %.1f us (%.1f%%)" %
              (TODAY_US + cost, percent(TODAY_US + cost), per_block(8, 1, EXTRA_US[1]) + cost,
               percent(per_block(8, 1, EXTRA_US[1]) + cost)))
    print()
    print("Interrupt entries the stream needs while nothing else attends it: one a block today,")
    print("every %.2f ms; one a reception of 8, every %.2f ms." %
          (TODAY_US / 1000.0, 8 * per_block(8, 1, EXTRA_US[1]) / 1000.0))


if __name__ == "__main__":
    main()
