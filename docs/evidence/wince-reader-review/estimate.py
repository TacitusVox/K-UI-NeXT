#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Estimate a 64 KiB Windows CE read with runs, from the console rings of 21 Nov 2026.

Inputs: docs/wince-adaptive-window-test.md (median ms, overruns per 1,000 blocks, share of blocks at
6.25 MHz) and docs/wince-timing-session-1.md (clean read, cost of a slow block and of an overrun).
The run figures come from docs/bgphase and the second run probe on Dead or Alive 2 (a native game).
An estimate only: nothing here ran on a console with runs."""
BLOCKS = 147            # card blocks in 32 raw sectors
CLEAN = 52.3 / BLOCKS   # ms a block, today's reader without an overrun
SLOW, OVERRUN = 0.33, 1.25
WIRE = 0.3302           # ms a block inside a run
RESTART, EARLY = 0.744, 0.29  # CMD12+CMD18+token; share of runs that lose a byte at once
CUT_LOW = RESTART + WIRE / 2
CUT_HIGH = RESTART / (1 - EARLY) + WIRE / 2
GAMES = (("Super Producers", 64.8, 19.7, .25), ("Resident Evil 2", 72.9, 31.0, .30),
         ("Maximum Pool", 81.7, 37.6, .49), ("Armada intro", 89.7, 50.2, .60),
         ("Super Runabout", 97.2, 55.3, .66))
print("game              measured  model  runs: best  runs: worst   (ms per 64 KiB read)")
for name, measured, overruns, slow in GAMES:
    o = overruns / 1000
    model = BLOCKS * (CLEAN + slow * SLOW + o * OVERRUN)
    fast = o / (1 - slow)   # overruns per block at 12.5 MHz, all of them counted there
    best = BLOCKS * (WIRE + fast * CUT_LOW)
    worst = BLOCKS * (WIRE + 2 * fast * CUT_HIGH)  # twice the rate: overruns cluster
    print(f"{name:17} {measured:7.1f} {model:7.1f} {best:9.1f} {worst:12.1f}")
# Music, Armada gameplay, 244.5 s (docs/wince-cdda-chain-test.md, measured run)
play, irq, work, music, game = 244.5, 16.459, 4.394, 77088, 33146
game_irq = 3.203 / 33146  # the silent run's interrupt time a game block
music_irq = irq - game * game_irq
print(f"\nmusic interrupt {music_irq:.1f} s, {music_irq/music*1e6:.0f} us a block, {music_irq/play*100:.1f}% of play")
for sort, blocks in ((42e-6, 30), (83e-6, 10)):
    cost = music * sort + music / blocks * 250e-6
    print(f"with runs of {blocks}, {sort*1e6:.0f} us a block: {cost:.1f} s, {cost/play*100:.1f}% of play")
