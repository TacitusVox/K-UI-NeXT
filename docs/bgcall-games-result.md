<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Call rule on Star Wars Demolition and Vigilante 8: console result (22 December 2026, CST)

Package `KUI-CallRule-Games-21DEC2026-2129CST-8ba142e721b5.zip` ([bgcall-games-test.md](bgcall-games-test.md)).
The owner sent, at 07:21 CST: two return pages of the call-rule module (`BUILD 8BA142E721B5`, CD music Off), one clip
(`20261222_071745288.mp4`, 24 s), and: "I can confidently say the input lag is a separate problem than what we fixed
with DOA2. I mean this doesn't make things worse at least but the input lag is still real. I don't see a need to
upload more videos."

The baseline launches were run earlier with CD music On, on the CD music reader `78b9fec622e6`, not on this package's
baseline ([bgcall-games-test.md](bgcall-games-test.md), first attempt). So there is **no baseline page or clip with CD
music Off** for either game.

Which page is which [inference]: the clip (filmed 07:17 CST) is Star Wars Demolition (Tatooine); the page photographed
at 07:18:27 follows it and is Star Wars'; the page at 07:21:17 is Vigilante 8: Second Offense's.

## The pages [console]

| Row | Star Wars Demolition (07:18) | Vigilante 8: Second Offense (07:21) |
|---|---|---|
| SD DMA PIO CMD KEEP | `0000CEB9 00000170 00000B62 000000C8` | `0000ED3B 00000003 00000927 000000BA` |
| SD OVR CRC TOK FOR | `0000084D 00000000 00000000 00000000` | `00000459 00000000 00000001 00000000` |
| RUN ARM SHORT BLK SKIP | `000005B5 00000336 00005793 00000000` | `0000067D 00000190 0000AE1E 00000000` |
| TM SECT WAIT CALL TCR MAXC | `00002D4E 0117077F 006FD9E7 00000002 00001678` | `000033A1 0130380D 004B953E 00000002 0000172E` |

In decimal:

| | Star Wars | Vigilante 8 |
|---|---|---|
| Sectors (`SECT`) | 11,598 | 13,217 |
| Blocks by DMA / PIO | 52,921 / 368 | 60,731 / 3 |
| CMD18 starts, overruns | 2,914, 2,125 | 2,343, 1,113 |
| CRC / token errors | 0 / 0 | 0 / 1 |
| Runs: armed, short, blocks (share of DMA, a run) | 1,461, 822, 22,419 (42%, 15.3) | 1,661, 400, 44,574 (73%, 26.8) |
| `WAIT` (s), per sector | 23.41 s, 1,576.7 ticks (2,018 µs) | 25.52 s, 1,508.5 ticks (1,931 µs) |
| `CALL` (s), per sector | 9.38 s, 632.0 ticks (809 µs) | 6.34 s, 374.8 ticks (480 µs) |
| `MAXC` | **5,752 ticks (7.36 ms)** | **5,934 ticks (7.60 ms)** |

## Against the rule written before the run

| Part | Star Wars | Vigilante 8 |
|---|---|---|
| Valid: `TCR` 2, `SECT` ≥ 5,000, `CRC` + `TOK` ≤ 2 | yes | yes (1) |
| Gate, calls: `MAXC` ≤ 6,250 | **holds** | **holds** |
| Gate, clip: held run ≤ the baseline's | not scored: no baseline clip | not scored: no clip |
| Read line: wait per sector ≤ 1.10 × the baseline's | not scored: no baseline page | not scored |
| `RUN BLK` ≥ 20% of `SD DMA` (the rule had reads to act on) | 42% | 73% |

**Result: the calls half of the gate holds on both games; the clip half and the read line are not scored.** No call
went over 8 ms on either game with the call rule. Without a baseline with CD music Off, the test cannot say how much
the rule changed these games' calls or read time. The owner's account: no worse; the input lag is unchanged.

## Reading [inference]

- The owner's input lag (most of a second from stick to movement in Vigilante 8, less in Star Wars, the same with CD
  music On and Off) is not the stutter the call rule fixed on DOA2. With the rule, Vigilante 8 spends 6.34 s of a
  session inside reader calls, none longer than 7.6 ms; a delay of most of a second is not made of reader calls.
  Its cause is not measured here.
- Star Wars reads in shorter pieces (runs of 15 blocks, 42% of blocks by runs) than DOA2 or Vigilante 8.

## Not checked

- Baselines with CD music Off; any clip comparison on these games.
- The input lag's cause (separate problem, by the owner's account).
- The CD music readers: the rule does not reach them (no runs, old SCI driver).
