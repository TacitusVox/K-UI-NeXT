<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Runs for the games' own reads on Windows CE: the spec stage's finding (29 December 2026)

**Status: nothing built. The spec stage says: shorten the half-clock window first; runs add little after that.** The owner
asked for step 4 of [the reader plan](wince-reader-review.md#6-recommended-design-design), runs for the games' own reads.

Tags: [console], [code], [estimate], as in that review.

## Why not runs first

1. **The time is lost at the half clock, not at the receptions.** After a lost byte the reader takes 16 to 64 blocks at
   6.25 MHz, 0.33 ms more each. That was 86% of the lost time in [timing session 1](wince-timing-session-1.md) [console],
   with a window of 64. A lost byte itself costs 1.1 to 1.4 ms. The plan's estimate for runs left the window out of their
   side of the comparison, so most of the gain it gave to runs comes from dropping the window.
2. **The games' reads are filled by interrupts.** Greatest Arcade Hits 2, CD music Off, 28 December: 60,759 blocks by
   interrupt, 1,163 in the game's calls [console]. A run gives one interrupt, at its end. All its blocks are then checked and copied
   there, at 42 to 83 us each [estimate]: 0.7 to 1.3 ms for 16 blocks, 5 to 10 ms for 119. The music's runs do not have
   this problem, because the music has a worker thread. A game's read has none, and `ce-boot.kui` never has one.
3. **A run cannot be cut into quiet slices.** At the end of each reception the port loses one byte [code], so the next one
   needs a new card command, 0.74 ms. Short runs pay that again and again; long runs end in the long interrupt of point 2.
4. **Room.** The low reader has 448 bytes free, 64 in Nightmare Creatures II, and `ce-boot.kui` would need a pool.

## The numbers

[`estimate.py`](evidence/wince-loading-runs/estimate.py) solves each game's loss rate at both clocks from the recorded
sessions with a window of 64 and of 16. Checked on the third session, which it did not see (today's 16 to 64): 68, 83
and 73 ms against 64.8, 81.7 and 72.9 measured. ms for a 64 KiB read, 52.3 without a loss:

| Game | Today [console] | Fixed 16 [console] | 4 blocks [estimate] | 2 blocks [estimate] | Runs of 16 [estimate] | Runs of 119 [estimate] |
|---|---|---|---|---|---|---|
| Super Producers | 64.8 | 64.8 | 61 | 59 | 59 | 53 |
| Maximum Pool | 81.7 | 76.8 | 70 | 66 | 62 | 56 |
| Resident Evil 2 | 72.9 | 74.4 | 66 | 63 | 60 | 55 |
| Super Runabout | 97.2 | 72.4 | 66 | 63 | 60 | 54 |

Super Runabout has two sessions only, so its fit has no check. Below 16 blocks nothing has been measured: lost bytes come
in clusters, and the gain is smaller where they do.

## Proposed step

`KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`: 2 blocks at the half clock after a loss, doubled to 4, 8 and at most 16 while
losses follow within 8 blocks. Today it is `16` and `2`: 16, 32, 64.

- **Bounds.** The longest new window is the shortest of today. A block that lost a byte is still read again at the half
  clock first, then by programmed transfers. Every CRC check stays.
- **Size.** Two constants of an existing switch; no new code, no pool. It fits all 49 CD music modules and `ce-boot.kui`,
  so games with CD music Off gain too.
- **Risk.** More losses, each a restart of about 1.25 ms with interrupts held off. The music shares the port: its
  single-block receptions use the same window, its runs do not.
- **Checks.** Adaptive-window suites at the new shape; SCI3's Windows CE suites; both sizes built for the 50 files with all
  linked checks; the 24 accepted recipes unchanged; launch preparation; one independent read.
- **Console.** One launch each: Maximum Pool (its opening is limited by reading) and Super Runabout (most losses, music on).
  Control: Worms World Party. Pass: nothing slower, no gap in the music.

Runs stay possible afterwards. By the same estimate they would then add 0 to 5% at 16 blocks.

## PAL discs of KISS and Nightmare Creatures II

The owner's startup files are the two unsupported kernels: KISS `f75dcac5de8c`, Nightmare Creatures II `1955aeed9d30`. A reader's
placement is derived by comparing a kernel with its reviewed relatives, and those are not in this container: World Party US
for both, Urban Chaos US for Nightmare Creatures II, KISS US for KISS (`tools/wince_cdda_wwp_kernels.py`). Whether the
two pass that comparison is not known yet.
