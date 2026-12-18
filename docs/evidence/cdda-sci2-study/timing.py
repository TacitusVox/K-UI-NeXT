#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CD music study of SCI2 (docs/cdda-sci2-study.md): the timing and memory figures the study derives.
Each input is named with its source; every output is arithmetic on them, and the ones marked [estimate]
rest on the assumption printed beside them. With slots.tsv, also the run-end estimate for the slots of the
current rule (fixed wait for every audio stream) that lose 10 or more bytes a second.
usage: python3 -I timing.py [slots.tsv]"""
import csv
import sys

BYTE_US = 8 / 12.5       # SCI clocked mode at BRR 0, 50 MHz / 4 = 12.5 MHz: both drivers (sci_sd_bus.c, sh4.c)
BLOCK_WIRE = 516         # start token, 512 data, 2 CRC, 1 fill byte (docs/cdda-dry-rings-study.md)
AUDIO = 44100 * 4        # CD audio, bytes a second
HEARTBEAT = 60           # the audio's visits a second
RUN = 8192               # KUI_WIRE_SEGMENT_MAX: the old stream's longest run (toy_wire_stream.h)
POLL_BYTES = 327680      # SCI2's bound on a token wait, in bytes clocked (card.c)
CARD_WORK_MS = 0.974     # the audio's card work a heartbeat today (summary.txt, era C) [count]
PER_OVERRUN = 0.1329     # re-reads one overrun brings (summary.txt, era C fit) [count]
WAIT_ALL = {'f44a296bc308', '2e92c839c1aa', '99d6c6eb6b93', '5e4a7842d3c6', '87b0cf7e4123', 'be05b52800ec',
            '372697beaff9', '36dda6dc085a', '005d600b1889', 'ccc4bb8af0f3', '76ed0379abc9', '9d30e9155a1e',
            '40a75f064390', '84b6a23bde6c', '713ffc33dbcf', '75805fbde542'}


def capture(n):          # SCI2_CAPTURE_BYTES (reader.h)
    return (n * 518 + 63) & ~31


def main():
    block_ms = BLOCK_WIRE * BYTE_US / 1000
    blocks_s = AUDIO / 512
    per_hb = blocks_s / HEARTBEAT
    share = blocks_s * block_ms / 1000
    print('a byte %.2f us; a block on the wire %.3f ms' % (BYTE_US, block_ms))
    print('the wire: %.1f KiB/s raw, %.1f KiB/s of block data' % (1e6 / BYTE_US / 1024,
                                                                 1e6 / BYTE_US / 1024 * 512 / BLOCK_WIRE))
    print('CD audio: %.1f blocks a second, %.2f a heartbeat; %.1f%% of the wire; %.3f ms of wire a heartbeat'
          % (blocks_s, per_hb, 100 * share, per_hb * block_ms))
    print('a receive in the foreground (SCI2\'s way), the wire time alone: %.2f ms a heartbeat against %.2f ms of '
          'card work today, +%.1f%% of a %.1f ms heartbeat at least [estimate: no command, token or decode time]'
          % (per_hb * block_ms, CARD_WORK_MS, 100 * (per_hb * block_ms - CARD_WORK_MS) * HEARTBEAT / 1000,
             1000 / HEARTBEAT))
    print('SCI2\'s token wait bound: %d bytes, %.1f ms, %.1f heartbeats' %
          (POLL_BYTES, POLL_BYTES * BYTE_US / 1000, POLL_BYTES * BYTE_US / 1000 * HEARTBEAT / 1000))
    for n in (6, 16, 64):
        print('SCI2 slots for %2d-block bursts: %6d bytes (two slots of %d)' % (n, 2 * capture(n), capture(n)))
    for g in (1, 7):
        b = 514 + 5 * (515 + g)
        print('SCI2 exact capture of 6 blocks, fill %d: %d bytes, %.2f ms' % (g, b, b * BYTE_US / 1000))
    holes = blocks_s * BLOCK_WIRE / (RUN + 2)
    print('the old stream\'s run ends: one lost byte every %d bytes; %.1f a second; %.2f%% of blocks carry one'
          % (RUN + 2, holes, 100 * BLOCK_WIRE / (RUN + 2)))
    print('  of them on a CRC byte or the start token: %.3f a second [estimate: uniform place in the block; the '
          'dry-rings study\'s model gives 0.18]' % (holes * 3 / BLOCK_WIRE))
    lo = holes * BLOCK_WIRE / 2 * BYTE_US / 1e6 / share
    hi = BLOCK_WIRE / (RUN + 2)
    print('  an overrun falling in a block a run end already holed: %.1f%% to %.1f%% of overruns [estimate: overruns '
          'uniform over the receiving time; low, only the rest of the block after the run end is exposed; high, the '
          'whole block]' % (100 * lo, 100 * hi))
    print('  so of the %.4f re-reads one overrun brings, %.0f%% to %.0f%% [estimate]' %
          (PER_OVERRUN, 100 * lo / PER_OVERRUN, 100 * hi / PER_OVERRUN))
    if len(sys.argv) > 1:
        rows = list(csv.DictReader(open(sys.argv[1]), delimiter='\t'))
        seen = set()
        print('run ends kept off the block [estimate], slots of the current rule with 10 or more overruns a second; '
              '* where the slot\'s own re-reads per overrun are below the even spread\'s low end, so that the even '
              'spread cannot hold there:')
        for x in sorted(rows, key=lambda x: -float(x['overruns_per_s'] or 0) if not x['overruns_per_s'].startswith('>')
                        else 0):
            if x['build'] not in WAIT_ALL or not x['overruns_per_s'] or float(x['music_s']) <= 0:
                continue
            key = (x['title'], x['music_s'], x['blocks'], x['hb'])
            o = float(x['overruns_per_s'])
            if key in seen or o < 10:
                continue
            seen.add(key)
            r = float(x['rereads_per_s'])
            print('  %-34s %-11s %5.1f s: dry %2s, re-reads %.2f/s, overruns %6.2f/s, %.3f re-reads an overrun; '
                  'fewer re-reads %.2f to %.2f/s%s' % (x['title'][:34], x['product'], float(x['music_s']), x['dry'],
                                                     r, o, r / o, o * lo, o * hi, ' *' if r / o < lo else ''))


if __name__ == '__main__':
    main()
