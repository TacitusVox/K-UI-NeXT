<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music by runs (step 2 of the new reader)

24 December 2026 (CST). Step 2 of [the review's order](wince-reader-review.md#6-recommended-design-design), approved by
the owner the same day. It builds on [step 1, SCI3](wince-sci3.md). **Host checked. Not run on a console.**

`KUI_CE_CDDA_RUNS=1` ([Makefile.armada-stream](../Makefile.armada-stream), 0 by default) needs `KUI_CE_SCI3=1`. The build
directory gets the suffix `-sci3-runs`.

## What a run is

One SCI3 reception of a whole music job's blocks, up to 60 KiB, into the pool's work bank (`+0x70000..+0x7f000`): the
gaps, tokens and CRCs come in as they are on the wire. The bank had no other user, so no RAM is added. The combined
Armada VMU module keeps its spill there, and its build stops if runs are asked for.

- **Start.** Only the source worker starts a run, and only while the game is not reading and four blocks or more are left.
- **Interrupt.** It only ends the run. One interrupt replaces one per block.
- **Sorting.** The worker finds each token, checks each block's CRC and copies up to 32 blocks a visit, with interrupts
  enabled. It may sort whole cache lines behind the channel while the run goes on.
- **Game reads.** A game read ends the run at once. What it brought is kept and sorted later. Against a game read the music
  keeps its single-block receptions and quotas from step 1.
- **Errors.** A run without a block, or a block with a bad CRC, sends that block to its own reception, whose retries are
  counted and bounded as before. After two short runs in a row the next run is at 6.25 MHz. A run that stops moving is ended
  after 64 identical looks.

## Counts

| Armada | Step 1 | Step 2 |
|---|---|---|
| Resident reader, bytes | 15,578 | 16,090 |
| Room below the hook stack, bytes | 1,120 | 608 |
| Resident worst stack, of 2,000 | 488 | 516 |

World Party: 16,122 bytes, worst stack 520.

## Host checks

- `tests/run_sci3_ce.sh` runs `tests/test_wince_music_runs.c`, the music transport and SCI3 as built on the SCI, DMA and
  card model:
  - 50 jobs on a clean card: 50 runs, 50 interrupts, no single-block reception.
  - 600 seeded lives with overruns, bad blocks, cancels and game reads: 7,200 jobs, 18,794 runs, 3,978 game reads. Every
    finished job's audio and every block the game read matched the card. 254,969,411 checks.
- Step 1's engine comparison and the CE suites in the same script still pass, and so does `tests/run_bgrun.sh`.
- Armada, World Party, Worms Armageddon, Bust-A-Move 4, Virtua Cop 2 and Railroad Tycoon II build with runs and pass the
  linked checks. The longer stream bus and the changed bodies have reviewed pins of their own, used only when the build
  records `RUNS=1`.
- With the switches off, 24 of 24 shipped Windows CE modules rebuild to their shipped payloads (at `f7383679`).
- With `KUI_CE_SCI3=1` alone, step 1's two delivered modules rebuild byte for byte.
- K-UI's launch preparation takes both test modules: World Party with its real kernel, Armada with an authored one.

## Test build `f7383679069f`

`KUI-WinCE-Music-Runs-24DEC2026-1604-CST-f7383679069f.zip`
(SHA-256 `b8b3f6e3bac76769316da8d3da32c4c9cebc40f9db542e289904ae9f5e0e2f17`), with the shipped `1ba2fa7e7040` files in
`IF-NEEDED/`.

| Module | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-armada.kui` | 136,580 | `ECC34AC2` | `f9034d814e9be095...` |
| `ce-cdda-wwp.kui` | 137,204 | `6EBB2A37` | `fffa2cbad5665a46...` |

One launch of each, after step 1's. **Pass:** boots, music without a gap, click or repeat, no new lag, and on the report no
reserve below the 566 ms of 21 November and less interrupt time than that run's 6.7% of play.

## Not known

- Anything on a console. The model's timing is seeded, not measured.
- How often a real game leaves the card free long enough for a run. The run counters stay in memory and no page shows them;
  the report's interrupt time is the measure for now.
- How often a 60 KiB reception overruns on the console while the game is drawing.
