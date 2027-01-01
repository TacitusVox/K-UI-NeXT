<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE measuring run (29 December 2026)

**Status: console-run on 29 December ([results](evidence/wince-measuring-run/console-results.md)). A test build, never a candidate for acceptance.** Step D9 of the
[roadmap](wince-roadmap.md); why it exists: [the performance study, section 5](wince-performance-study.md#5-the-measuring-run).
Built on [the data probe](wince-data-probe.md), whose claimed slots, card safety and save it keeps.

`ce-boot.kui` with `KUI_WCE_PROBE=3`. It reads exactly as the accepted recipe does (slow window 16 to 64, video memory by DMA,
SCI3) and keeps a record of what the game's time goes to. Reader: `src/loader/wce_probe_measure.inc`. Format:
`struct kui_wce_measure` in `include/kui/wce_probe.h`. Decoder: `tools/wce_measure.py`.

## What it records

| What | How | Kept |
|---|---|---|
| Where the program is | the CPU's watchdog as an interval timer interrupts every 5.2 ms; the interrupted address, the process, whether a disc read is open | the last 24,576: 129 s |
| Pictures | at each of those, whether the address of the picture shown changed | the same |
| Lost bytes | at each SCI interrupt that found one: the interrupted address, bytes left, graphics DMA state, clock | the last 3,072 |
| Disc reads | time, size, result, calls, the reader's own time in it, bytes lost, blocks at half speed | the last 768 |
| Totals | the reader's time in calls and interrupts, blocks, bytes lost, the time the samples took | the whole game |

Time is Windows CE's own free-running timer (TMU2, 80 ns), which is only read.

**What it cannot show:** code that runs with interrupts off is counted at the address where they come on again. A game that draws into
the picture on show has no new pictures to count. Which addresses are the idle loop is read from the list of busiest addresses.

## How it fits

- **Memory.** The record is 256 KiB at the top of Windows CE's RAM, taken by the stage as for the read-ahead trial of 21 November. The three games had 11
  to 12 MB free then. A kernel without the known header (KISS Psycho Circus) gives none: the game starts and nothing is measured.
  The 16 Japanese discs with the play-history bootstrap write there first; the loader would refuse them. None is in this round.
- **The watchdog** is never put in its reset mode. It starts only once the reader answers through Windows CE's interrupt table and the
  entry for this interrupt still holds a handler of Windows CE's own. It has the lowest interrupt level and is off before the save.
- **The save:** the kernel's low 3 MiB, for names behind the addresses, and the record. Not all 16 MiB.
- **The end:** blue while saving, green when saved, red when a write failed, yellow when there is nothing to save. The colour stays until
  **Start** is let go of and pressed, which resets the Dreamcast. A kernel that gave no memory still ends green: its low 3 MiB are saved.

## For reading the numbers

- The graphics DMA state at a loss is weak evidence: its end flag stays set until the next one starts, and Windows CE may have
  answered its interrupt before the reader's.
- The tool warns when the timer or the sampling was not what it assumes. Losses and reads can reach back past the 343 s in which the
  clock goes round; it adds the rounds, which is right unless nothing was lost or read for that long.
- The samples take time of their own. The report gives it, and the losses within 40 us of a sample.

## Recipe

    make -f Makefile.dc build/retail-ce/entry.elf BUILD_ID=... KUI_RETAIL_CE_ASYNC_SLOTS=96 KUI_RETAIL_CE_MAP_RECORD=1 \
      KUI_CE_VRAM_DMA=1 KUI_CE_VRAM_READ=1 KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2 KUI_CE_READAHEAD=0 KUI_CE_SCI3=1 \
      KUI_WCE_PROBE=3 KUI_CE_POOL_KIB=256

## Found on the way

With SCI3 the ordinary Windows CE reader linked an empty card table: any probe build would have hung at its save. The stack check
stopped the build on it. `sci3.c` now links the byte table for probe builds only. No probe build with SCI3 was ever delivered.
