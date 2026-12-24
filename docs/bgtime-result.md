<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Read timer pair on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReadTimer-DOA2-21DEC2026-1217CST-1c42658ecc3f.zip` ([record](bgtime-test.md)). The owner ran one launch on
each module (three Arcade fights each) and sent a photo of each return page: control 12:37 CST, run
reader 12:42 CST.

## The pages [console]

| Row | Control (`BUILD F3CD81FDBD05`) | Run reader (`BUILD 1C42658ECC3F`) |
|---|---|---|
| SD DMA PIO CMD KEEP | `0001881B 00000085 00000412 000000D3` | `00018709 0000002E 000009E1 000000A4` |
| SD OVR CRC TOK FOR | `0000035C 00000001 00000000 00000000` | `00000428 00000000 00000000 00000000` |
| RUN ARM SHORT BLK SKIP | | `000006A3 0000010E 00012B09 00000000` |
| TM SECT WAIT CALL TCR | `00005568 01CA304B 0117AE16 00000002` | `0000551A 01BCBEB7 012D9209 00000002` |

In decimal:

| | Control | Run reader |
|---|---|---|
| Sectors (`SECT`) | 21,864 | 21,786 |
| Blocks by DMA / PIO | 100,379 / 133 | 100,105 / 46 |
| CMD18 starts | 1,042 | 2,529 |
| Overruns | 860 | 1,064 |
| CRC / token / channel errors | **1** / 0 / 0 | 0 / 0 / 0 |
| Runs: armed, short, blocks, skipped | | 1,699, 270, 76,553 (76% of blocks, 45 a run), 0 |
| `WAIT` ticks (seconds) | 30,027,851 (38.44 s) | 29,146,807 (37.31 s) |
| `CALL` ticks (seconds) | 18,329,110 (23.46 s) | 19,763,721 (25.30 s) |
| `TCR` | 2 (1.28 µs a tick) | 2 |

## Against the pass rule [console; arithmetic]

| | Control | Run reader | Change |
|---|---|---|---|
| Wait per sector | 1,757.9 µs | 1,712.5 µs | **−2.6%** |
| Share of the wire (1024 × SECT / WAIT) | 74.6% | 76.5% | +1.9 points |
| Time inside calls per sector | 1,073.1 µs | 1,161.2 µs | **+8.2%** |

- **Result: NO GAIN.** The run reader's wait per sector is 2.6% lower, inside the 10% band. Over the
  three fights the game waited 1.1 s less for reads, out of about 38 s.
- Time inside the game's calls per sector is 8.2% higher on the run reader: under the 10% line, but
  the wrong way.
- Validity: both pages have `TCR` 2 and over 5,000 sectors. The control's page has **one CRC error**,
  and the rule asked for 0 on both. That block was caught by its check and read again. It cannot
  account for a 10% difference: at most the time of a few blocks, about 2 ms, against 38 s of waiting.
  So the reading stands, with that exception noted.

## What the numbers say [inference]

- Both readers already deliver the game's data at about 75% of the wire's speed, while they are being
  waited on. No reader can pass about 87% from 2352-byte sectors (record, "What the timer measures"). So
  the most any faster card path could take off this wait is about 14%, and runs took 2.6%.
- `CALL` is 61% (control) and 68% (run reader) of `WAIT`. That is how much of the waiting the reader
  spends inside the game's calls.
- The first result's 4-second gap from the video does not show here. That fits the owner's point that
  button presses set it.

Not measured: the time inside the reader's interrupt (record, "Not checked"). This is one launch per
reader, so how much a reader varies between launches is unknown.
