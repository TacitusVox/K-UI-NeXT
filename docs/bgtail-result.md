<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Call-finishes-tail trial on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReadTail-DOA2-21DEC2026-1407CST-f8f5f7ff62ad.zip` ([record and rules](bgtail-test.md)). The
owner ran one launch (three Arcade fights) and sent a photo of the return page at 14:25 CST.

## The page [console]

`BUILD F8F5F7FF62AD`, label `RET`.

| Row | Words |
|---|---|
| SD DMA PIO CMD KEEP | `0001B742 000000A6 000005C6 000000E3` |
| SD OVR CRC TOK FOR | `000004F4 00000000 00000000 00000000` |
| TM SECT WAIT CALL TCR | `00005FB0 020718D3 013E0FE9 00000002` |
| RD N TOTAL DMA FETCH | `0000032B 02092217 01D07AFF 0007605B` |
| RS N TICK OVRN LOST | `000005C6 000CD6DC 000004F4 0006F1BD` |
| ID START OK OVR END | `000035A0 0007377D 00000BC8 001CF6FC` |

In decimal (ticks are 1.28 µs): DMA blocks 112,450, PIO 166, CMD18 starts 1,478, overruns 1,268, CRC/TOK
0/0; `SECT` 24,496, `WAIT` 34,019,539 (43.55 s), `CALL` 20,844,521, `TCR` 2; reads followed 811, `TOTAL`
34,152,983, `DMA` 30,440,191, `FETCH` 483,419; restarts 1,478, their ticks 841,436, lost blocks 1,268,
their DMA ticks 455,101; `START` 13,728, `OK` 472,957, `OVR` 3,016, `END` 1,898,236.

## Against the rules [console; arithmetic]

**Validity:** every check holds. `TCR` 2; `SECT` 24,496; CRC + TOK 0; the seven states sum to 34,152,983
= `TOTAL` exactly; `TOTAL` / `WAIT` = 1.004; `RD N` 811.

| Measure | Baseline (`a5d7b904`) | Trial | Rule | |
|---|---|---|---|---|
| `END` / `RD N` | 2,332 ticks (2,985 µs) | **2,341 ticks (2,996 µs)** | ≤ 1,748 | not met |
| `WAIT` / `SECT` | 1,378.9 ticks (1,765.0 µs) | 1,388.8 ticks (1,777.6 µs) | ≤ 1,357 | not met |
| `CALL` / `SECT` | 837.2 ticks | 850.9 ticks | reported | +1.6% |

**REFUTED.** END per read did not move (+0.4%). Wait per sector is within the spread of the earlier runs
(1,765.0 to 1,781.5 µs).

Overhead O = 34,152,983 − 257 × 112,450 = 5,253,333 ticks (6.72 s, 59.8 µs a block, baseline 57.0):

| Part | Share of O | Per block, trial | Per block, baseline |
|---|---|---|---|
| END | 36.1% (target) | 21.6 µs | 21.8 µs |
| LOSS | 24.7% | 14.8 µs | 12.3 µs |
| NOTICE | 20.7% | 12.4 µs | 12.2 µs |
| FETCH | 9.2% | 5.5 µs | 5.5 µs |
| OK | 9.0% | 5.4 µs | 5.1 µs |
| START | 0.3% | 0.2 µs | 0.2 µs |

Overruns were 11.3 per 1,000 blocks (baseline 8.8, phase run 9.6). This run read 11% more sectors (24,496
against 21,964) and 811 reads against 736.

## What it says [inference]

- The tail rule acts only when a call *starts* with at most four sectors left. END did not change at all,
  so either calls almost never start in that window, or END is not the gap to the game's next call.
- One shape that fits: a call starts with more than four sectors left, waits its 20 blocks and returns
  with a few blocks still to come; the interrupt finishes them, and the read waits for the next call. The
  rule never sees that read. Catching it means a call that waits past its 20-block target, which is a
  longer call than any today.
- The page cannot tell these apart. It does not show where each read's last block was taken (call or
  interrupt), how often the rule fired, or the gap from the last block to the next GD call.

The higher overrun rate is not explained by this page. Three runs now give 8.8, 9.6 and 11.3 per 1,000
blocks, so it may be spread between launches.

Next step: the owner's call. Nothing further was started.
