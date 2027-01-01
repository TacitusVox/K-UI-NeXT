#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What the saved console counters of Championship Surfer say about its movies, and what a shorter slowdown would do.

Counters [console]: docs/wince-handoff/surfer-counters.json on codex/wince-reader-handoff, slots 19 (Surfer 3) and 20 (Surfer 4).
Costs [console]: docs/evidence/wince-measuring-run/console-results.md, 29 December 2026. Everything printed is [computed]
from those two, except the last table: the reader's own rule run with chance losses [estimate]. No game data is needed."""
import random

BLOCK, SLOW, LOSS = .352, .33, 1.05     # ms of card time: a clean block, more for one at half speed, more for a lost byte
READ = 32 * 2352 / 512                  # card blocks in a 64 KiB read (raw 2,352-byte sectors)

# movie: sectors, bytes/s of the stream, lost bytes, half-speed blocks, first to last request (s), shortfalls
MOVIES = {'Mattel': (3284, 647750, 1024, 8512, 10.725, 43),
          'Krome': (2349, 648900, 507, 5015, 7.400, 7),
          'Live intro': (27135, 624600, 5172, 58413, 89.450, 212)}
# whole session: blocks, lost bytes, half-speed blocks, lost bytes at half speed
RUNS = {'Surfer 3': (159572, 5661, 69714, 1998), 'Surfer 4': (166004, 6818, 73673, 2694)}

print('Surfer 4, by movie. Card time = blocks x %.0f us + half-speed blocks x %.2f ms + lost bytes x %.2f ms\n' % (BLOCK * 1000, SLOW, LOSS))
print('%-11s %7s %7s %6s | %6s %6s %6s %6s %6s | %7s %7s %6s | %5s' % (
    'movie', 'blocks', 'lost/k', 'slow%', 'clean', 'slow', 'lost', 'sum s', 'span s', 'ms/read', 'needed', 'gap ms', 'short'))
for name, (sectors, rate, lost, slow, span, short) in MOVIES.items():
    blocks = sectors * 2352 / 512
    part = blocks * BLOCK / 1000, slow * SLOW / 1000, lost * LOSS / 1000
    reads = blocks / READ
    print('%-11s %7d %7.1f %6.1f | %6.2f %6.2f %6.2f %6.2f %6.2f | %7.1f %7.1f %6.1f | %5d' % (
        name, blocks, 1000 * lost / blocks, 100 * slow / blocks, *part, sum(part), span,
        1000 * span / reads, 65536000 / rate, 1000 * (span - sum(part)) / reads, short))
print('\nms/read: first to last request, divided by the 64 KiB reads. needed: how often the movie uses up 64 KiB.')
print('gap: what is left between two reads once the card time is taken off.')


def rates(blocks, lost, slow, slowlost):
    return (lost - slowlost) / (blocks - slow), slowlost / slow


print('\nLost bytes per 1,000 blocks at each speed, whole session')
for name, r in RUNS.items():
    fast, half = rates(*r)
    print('  %s: %.1f at full speed, %.1f at half speed; %.1f%% of the blocks at half speed' % (name, 1000 * fast, 1000 * half, 100 * r[2] / r[0]))


def fixed(fast, half, window):
    """ms a read when every loss at full speed is followed by so many half-speed blocks"""
    run = 1 / fast
    return READ * (run * BLOCK + LOSS + window * (BLOCK + SLOW + half * LOSS)) / (run + window)


def reader(fast, half, window, doublings, blocks=400000, seed=1):
    """the rule of sci3.c: slow_overrun(), slow_done(), QUICK = 8. Returns ms a read, half-speed share, lost per 1,000"""
    rnd = random.Random(seed).random
    left = level = 0
    since = 15
    ms = slow = lost = done = 0
    while done < blocks:
        half_speed = left > 0
        if rnd() < (half if half_speed else fast):
            lost += 1
            ms += LOSS
            if half_speed:
                left = 0
            else:
                level = min(level + 1, doublings) if since < 8 else max(level - 1, 0)
                since, left = 0, window << level
            continue
        done += 1
        ms += BLOCK + SLOW * half_speed
        if half_speed:
            slow += 1
            left -= 1
        elif since < 15:
            since += 1
    return READ * ms / blocks, 100 * slow / blocks, 1000 * lost / blocks


print('\nCard time of a 64 KiB read, ms, if the losses came by chance at those two rates (clean read %.1f)' % (READ * BLOCK))
print('%-10s %9s | fixed window of %-27s | the rule, 16 to 64      | the rule, 2 to 16' % ('', 'now', '16     8     4     2     1'))
for name, r in RUNS.items():
    f, h = rates(*r)
    now = READ * (BLOCK + SLOW * r[2] / r[0] + LOSS * r[1] / r[0])
    print('%-10s %9.1f | %s | %5.1f ms, %4.1f%% slow | %5.1f ms, %4.1f%% slow, %.1f lost/k' % (
        name, now, ' '.join('%13.1f' % fixed(f, h, 16) if w == 16 else '%5.1f' % fixed(f, h, w) for w in (16, 8, 4, 2, 1)),
        *reader(f, h, 16, 2)[:2], *reader(f, h, 2, 3)))
print('\nA shorter window is the faster one as long as full speed loses fewer than %.0f bytes per 1,000 blocks more than half speed does.'
      % (1000 * SLOW / LOSS))
