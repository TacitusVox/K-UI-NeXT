<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Read-pattern diagnostic on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReadPattern-DOA2-21DEC2026-1302CST-d6f257fab025.zip` ([record and rules](bgdiag-test.md)). The
owner ran one launch (three Arcade fights) and sent a photo of the return page at 13:18 CST.

## The page [console]

`BUILD D6F257FAB025`, label `RET`.

| Row | Words |
|---|---|
| SD DMA PIO CMD KEEP | `0001A3B2 000000A2 000004F4 000000DC` |
| SD OVR CRC TOK FOR | `00000431 00000000 00000000 00000000` |
| TM SECT WAIT CALL TCR | `00005B6E 01EE9DCD 01297135 00000002` |
| RD READ SEQ SEQSECT MAXSECT | `00000321 0000025E 00003C60 000001CE` |
| RD BUSY LAG HIDE HIDE16 | `01F07ED4 000009EC 00468E5B 004241C8` |
| IRQ TICK N MAX NOSTAMP | `0032BBFC 00008ABF 00000413 00000000` |

In decimal (ticks are 1.28 µs):

| | Value |
|---|---|
| Sectors (`SECT`) | 23,406 |
| Blocks by DMA / PIO; CMD18 starts; overruns | 107,442 / 162; 1,268; 1,073 |
| CRC / token / channel errors | 0 / 0 / 0 |
| `WAIT` | 32,415,181 (41.49 s) |
| `CALL` | 19,493,173 (24.95 s) |
| `TCR` | 2 |
| Reads; sequential; their sectors; largest | 801; 606 (76%); 15,456 (66% of `SECT`); 462 |
| `BUSY` | 32,538,324 (41.65 s) |
| `LAG` | 2,540 (3.3 ms) |
| `HIDE` / `HIDE16` | 4,623,963 (5.92 s) / 4,342,216 (5.56 s) |
| Interrupt `TICK` / `N` / `MAX` | 3,324,924 (4.26 s) / 35,519 / 1,043 (1.34 ms) |
| `NOSTAMP` | 0 |

## Against the rules [console; arithmetic]

Validity: `TCR` 2, `SECT` 23,406 (≥ 5,000), CRC + TOK 0, `SEQ` ≤ `READ`, `HIDE16` ≤ `HIDE` ≤ `BUSY`,
`LAG` < `WAIT`, `NOSTAMP` 0 (≤ 8). **The page counts.** Wait per sector is 1,772.7 µs, 0.8% above the
timer pair's control (1,757.9 µs), inside the ±10% band: the counters did not change the timing much.

| Question | Raw numbers | Answer |
|---|---|---|
| 1. Can read-ahead cut the wait? | `HIDE` / `WAIT` = 14.3%; `HIDE16` / `WAIT` = 13.4%; `HIDE` × 5 < `WAIT` | **NO** |
| 2. Are the reads near the wire? | `BUSY` × 1.28 / `SECT` = 1,779.4 µs a sector, against the 1,731 line and the 1,505 floor | **TIME LOST BETWEEN BLOCKS** (18% over the floor) |
| 3. Does the game's checking set the wait? | `LAG` / `WAIT` = 0.008% | **No**: the game looks promptly |
| 4. The interrupt | 181.8 µs a sector (10.3% of `WAIT`), 119.8 µs each on average; `MAX` 1.34 ms | Under one frame: **not flagged** |

Shown as measured: average read 29.2 sectors; 66% of sectors in sequential reads; largest read 462
sectors.

## What the numbers say [inference]

- Even a perfect read-ahead, guessing right every time and costing nothing, could take at most 14.3%
  off this game's wait. That is about the same as the about 14% a perfect card path could. Read-ahead
  has real costs (its interrupts and copies, and a buffer the resident has no room for), so it fails
  the rule and is not worth designing for DOA2.
- `BUSY` is 100.4% of `WAIT`, and `LAG` is near zero. The game is waiting on the reader for the whole
  read, not on its own polling.
- The reads run at 1,779 µs a sector against 1,505 µs of wire time: about 274 µs a sector (about 60 µs
  a block) is not data on the wire. The rules name this as the next question: where that time goes.
  The interrupt's 182 µs a sector is processor time, but whether it holds up the wire or runs beside
  it is not shown by this page.
- One launch on the control; the run reader's pattern was not measured.

Next step: the owner's call. Nothing further was started.
