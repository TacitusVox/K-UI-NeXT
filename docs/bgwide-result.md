<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Wide tail trial on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReadWide-DOA2-21DEC2026-1602CST-bebd015399bc.zip` ([record and rules](bgwide-test.md)). The
owner ran one launch (three Arcade fights), sent a photo of the return page at 16:11 CST, and wrote:
"Yeah this was substantially worse".

## The page [console]

`BUILD BEBD015399BC`, label `RET`.

| Row | Words |
|---|---|
| SD DMA PIO CMD KEEP | `00018E7B 00000027 00000252 000000B5` |
| SD OVR CRC TOK FOR | `0000019C 00000000 00000000 00000000` |
| TM SECT WAIT CALL TCR | `000056B7 01ACDA20 015E1833 00000002` |
| RD N TOTAL DMA FETCH | `000002E4 01AEA028 019EDDDC 000B5AEF` |
| EN IRQN IRQT LEFT CALLS | `00000029 000156DF 00000288 0000155D` |
| ID START OK OVR END | `00002F5A 000237C1 00000405 0001FC3D` |

In decimal (ticks are 1.28 µs):
- `SD` rows: DMA blocks 102,011, PIO 39, CMD18 starts 594, overruns 412, CRC/TOK 0/0.
- `TM` row: `SECT` 22,199, `WAIT` 28,105,248 (35.97 s), `CALL` 22,943,795 (29.37 s), `TCR` 2.
- `RD` row: reads 740, `TOTAL` 28,221,480, `DMA` 27,188,700, `FETCH` 744,175.
- `EN` row: `IRQN` 41, `IRQT` 87,775, `LEFT` 648, `CALLS` 5,469.
- `ID` row: `START` 12,122, `OK` 145,345, `OVR` 1,029, `END` 130,109.

## Against the rules [console; arithmetic]

**Validity:** every check holds. The six states sum to `TOTAL` exactly; `TOTAL` / `WAIT` = 1.004.

| Measure | Baseline (`fee62d97`) | Trial | Rule |
|---|---|---|---|
| `END` / `RD N` | 2,562 ticks | **176 ticks** | ≤ 1,281: met |
| `WAIT` / `SECT` | 1,399.5 ticks (1,791.4 µs) | **1,266.1 ticks (1,620.6 µs)** | ≤ 1,357: met |
| `IRQN` / `RD N` | 57.3% | 5.5% | reported |
| `CALL` / `SECT` | 854.1 ticks | **1,033.6 ticks (+21%)** | reported |
| `CALL` / `WAIT` | 61% | **82%** | reported |
| overruns per 1,000 blocks | 9.6 | 4.0 | reported |
| non-data wait O | 7.08 s (62.9 µs a block) | 2.57 s (25.2 µs a block) | reported |

**By the page's rule: CONFIRMED.** Reads are reported done 9.5% sooner per sector, the lowest of six runs
(1,765.0 to 1,791.4 µs before).

**By the owner's eye: substantially worse.** The rules did not cover what the owner saw, and the page does
not measure it.

## What it says [inference]

- The page measures how long each read is pending. It does not measure the game's frames or its
  wall-clock loading time.
- The game now spends 82% of its waiting inside GD calls, against 61%, and a call can hold it for up to
  about 10 ms. A game that does one step of its loading, or its drawing and sound, once a frame can miss
  a frame when a call runs past the vertical blank. Then it loses 16.7 ms to save 5.67 ms. That would make
  loading look slower or choppier even though every read finishes sooner.
- Which one the owner saw (longer loads, stutter, sound) is not recorded yet.

## The owner's account [console, by eye]

- "What is worse to me is there's WAY more lag at the starts and ends of fights."
- "Lag was worse and there was also lag at the title screen where there wasn't before."

The owner filmed this build (`20261221_161706110.mp4` in the project files, 146.7 s at 24 fps). A 24 fps
phone video of the screen cannot count dropped frames at 60 Hz. A rough still-frame scan finds pauses of
125 ms or more near the title (0 to 7 s) and around fight transitions (88 to 90 s, 139 to 142 s). There is
no baseline video of the same build and fights to compare, so the video is not scored.

**Outcome: the wide tail is rejected.** The reader can only shorten END by holding the game inside its
calls, and the owner saw that cost as lag. Any later change that alters how long a call holds the game is
judged by a page row of frame cost (calls that crossed a vertical blank, the longest call, calls over 8 ms)
and a video on the change and on its baseline, as well as by read time.

The change stays a test build. Nothing further was started.
