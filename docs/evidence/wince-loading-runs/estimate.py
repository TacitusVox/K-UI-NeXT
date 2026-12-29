#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What a 64 KiB Windows CE read would take with a shorter half-clock window, and with runs.

Inputs [console]: docs/wince-slow-window-test.md and docs/wince-adaptive-window-test.md (median ms, counted overruns per 1,000
blocks, share of blocks at 6.25 MHz), docs/wince-timing-session-1.md (0.33 ms for a slow block, 1.1 to 1.4 for an overrun).
The model: bytes are lost at one rate a millisecond at 12.5 MHz and another at 6.25 MHz. Both are solved from two windows of
the same game; a third window the fit did not see checks it. An estimate: nothing here ran with these settings."""
BLOCKS, FAST, SLOW, LOSS = 147, 52.3 / 147, 52.3 / 147 + .33, 1.25
WIRE, RESTART = .3302, .744   # a block inside a run; CMD12, CMD18 and the token (docs/wince-reader-review.md, estimate.py)
# game: (ms, overruns per 1,000 blocks, slow share) at a fixed 64, a fixed 16 and today's 16 to 64 blocks
GAMES = {'Super Producers': ((74.1, 13.0, .41), (64.8, 22.3, .21), (64.8, 19.7, .25)),
         'Maximum Pool': ((91.3, 32.5, .65), (76.8, 41.2, .38), (81.7, 37.6, .49)),
         'Resident Evil 2': ((89.6, 30.8, .61), (74.4, 36.0, .29), (72.9, 31.0, .30)),
         'Super Runabout': (None, (72.4, 44.4, .24), (97.2, 55.3, .66))}


def times(share):
    return BLOCKS * (1 - share) * FAST, BLOCKS * share * SLOW


def rates(a, b):
    (fa, sa), (fb, sb) = times(a[2]), times(b[2])
    la, lb = a[1] * BLOCKS / 1000, b[1] * BLOCKS / 1000
    det = fa * sb - fb * sa
    fast, slow = (la * sb - lb * sa) / det, (fa * lb - fb * la) / det
    return (fast, slow) if slow > 0 else ((la * fa + lb * fb) / (fa * fa + fb * fb), 0.)


def window(fast, slow, blocks):
    """ms a read when every loss at the fast clock is followed by so many slow blocks."""
    per = 1 / (fast * FAST)                          # fast blocks between two losses
    ms = per * FAST + LOSS + blocks * SLOW + blocks * SLOW * slow * LOSS
    return BLOCKS * ms / (per + blocks)


def runs(fast, longest):
    lost = fast * WIRE
    return BLOCKS * (WIRE + RESTART / longest + lost * (RESTART + WIRE / 2))


print('check: the window the fit did not see (losses a read, ms), model against console')
for game, (w64, w16, today) in GAMES.items():
    if not w64:
        continue
    fast, slow = rates(w64, w16)
    f, s = times(today[2])
    lost = f * fast + s * slow
    print('  %-16s losses %.1f / %.1f   ms %.0f / %.1f' % (game, lost, today[1] * BLOCKS / 1000, f + s + lost * LOSS, today[0]))
print('\nms per 64 KiB read      today | slow blocks after a loss: 8    4    2    1 | runs of 16  runs of 119 (clean read 52.3)')
for game, (w64, w16, today) in GAMES.items():
    fast, slow = rates(w64 or today, w16)
    print('  %-16s %10.1f | %28.0f %4.0f %4.0f %4.0f | %10.0f %12.0f   losses/ms: fast %.3f slow %.3f' % (
        game, today[0], *[window(fast, slow, n) for n in (8, 4, 2, 1)], runs(fast, 16), runs(fast, 119), fast, slow))
