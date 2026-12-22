<!-- SPDX-License-Identifier: GPL-3.0-only -->
# END split on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReadEnds-DOA2-21DEC2026-1433CST-fee62d97fd11.zip` ([record and rules](bgends-test.md)). The
owner ran one launch (three Arcade fights) and sent a photo of the return page at 15:56 CST.

## The page [console]

`BUILD FEE62D97FD11`, label `RET`.

| Row | Words |
|---|---|
| SD DMA PIO CMD KEEP | `0001B78A 000000B0 00000516 000000FF` |
| SD OVR CRC TOK FOR | `0000043A 00000000 00000000 00000000` |
| TM SECT WAIT CALL TCR | `00005FC2 020B7F89 013F774D 00000002` |
| RD N TOTAL DMA FETCH | `00000364 020D9FD5 01D0F93E 0012C0A3` |
| EN IRQN IRQT LEFT CALLS | `000001F1 00219586 00000D2B 00001B0F` |
| ID START OK OVR END | `000038B8 0007B371 00000A38 0021EF93` |

In decimal (ticks are 1.28 µs):
- `SD` rows: DMA blocks 112,522, PIO 176, CMD18 starts 1,302, overruns 1,082, CRC/TOK 0/0.
- `TM` row: `SECT` 24,514, `WAIT` 34,307,977 (43.91 s), `CALL` 20,936,525, `TCR` 2.
- `RD` row: reads followed 868, `TOTAL` 34,447,317, `DMA` 30,472,510, `FETCH` 1,228,963 (restarts included).
- `EN` row: `IRQN` 497, `IRQT` 2,200,966, `LEFT` 3,371, `CALLS` 6,927.
- `ID` row: `START` 14,520, `OK` 504,689, `OVR` 2,616, `END` 2,224,019.

## Against the rules [console; arithmetic]

**Validity:** every check holds.
- `TCR` 2; `SECT` 24,514; CRC + TOK 0.
- The six states sum to 34,447,317 = `TOTAL` exactly; `TOTAL` / `WAIT` = 1.004.
- `RD N` 868; `IRQN` 497 ≤ 868; `IRQT` 2,200,966 ≤ `END` 2,224,019.

**S = `IRQT` / `END` = 99.0%: at least 75%.** END is reads the interrupt finished, waiting for the game's
next GD call.

| | Reads | END ticks | Per read |
|---|---|---|---|
| Last block taken by the interrupt | 497 (57%) | 2,200,966 (2.82 s) | **4,429 ticks (5.67 ms)** |
| Last block taken in a GD call | 371 | 23,053 | 62 ticks (80 µs, the check and copy) |

- `LEFT` / `IRQN` = 6.8: on average the interrupt took the read's last 6.8 blocks (about 2.3 ms on the wire)
  after the game's last GD call before the report.
- `TOTAL` / `CALLS` = 4,973 ticks (6.37 ms) between GD call ends during reads, 8.0 calls a read.
- END per read is 2,562 ticks this run (2,332 and 2,341 before). END is 40.2% of the non-data wait O
  (5,529,163 ticks, 7.08 s).
- Wait per sector is 1,791.4 µs (earlier runs 1,765.0 to 1,781.5).

## What it says [inference]

- The cause inferred from the boundary run holds in shape: the interrupt delivers a read's last blocks,
  and the read stays pending until the game's next call, 5.67 ms on average.
- The tail trial missed it because it looked only at calls that *start* with at most four sectors (about
  18 blocks) left. The last call before such a read's end typically starts with about 27 blocks left
  (its own 20-block wait plus the 6.8 the interrupt then takes), waits its 20, and returns.
- A call that waits for the whole rest when the rest is at most its wait plus about 10 blocks would catch
  most of these reads. The call would then wait up to 30 blocks (about 10 ms) instead of 20 (6.6 ms). At
  most 2.82 s of this run's 43.91 s wait (6.4%) is in reach. A longer call could cost a frame in a game
  that streams during play.

Next step: the owner's call. Nothing further was started.
