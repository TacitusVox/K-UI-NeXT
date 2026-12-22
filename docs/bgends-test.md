<!-- SPDX-License-Identifier: GPL-3.0-only -->
# END split on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-ReadEnds-DOA2-21DEC2026-1433CST-fee62d97fd11.zip`, 92,195 bytes, sha256
`9016b6eab5464572f53ddfe336d66753c3b5ae71036c665367346c9779c8750c`. One console launch of Dead or Alive 2
on the read-boundary build, measuring only. Console: run once on 21 December 2026, result in
[bgends-result.md](bgends-result.md).

## Why

The tail trial ([bgtail-result.md](bgtail-result.md)) was refuted: END per read did not move (2,341 ticks,
against 2,332). The inferred cause, a read the interrupt finishes waiting for the game's next GD call, is
unproven, and the page could not show where each read's last block was taken. The owner chose to measure
what END is made of ("Measure what END is made of").

## What it measures [code; host]

`KUI_BG_ENDS` in `src/experimental/bgtime/bg_bound.c` (source `aee9170e`), on only in
`Makefile.native-standalone-bgends-test`. It is the read-boundary build (`a5d7b9047a5d`'s reader, *without*
the tail rule) with the RS row's four words reused:

| Word | Meaning |
|---|---|
| `IRQN` | followed reads whose last reception was ended by a poll in the interrupt (`kui_sci_stream_poll(true)`) |
| `IRQT` | those reads' END ticks |
| `LEFT` | for those reads, the receptions the interrupt ended after the last GD call before the report |
| `CALLS` | GD calls that ended while a read was followed |

- Restarts are counted as FETCH time. The six states (`DMA`, `FETCH`, `START`, `OK`, `OVR`, `END`) still sum
  to `TOTAL`.
- Lost blocks are no longer counted.
- The reader's behaviour is unchanged.
- The rows are `RD N TOTAL DMA FETCH`, `EN IRQN IRQT LEFT CALLS` and `ID START OK OVR END`.

- Source: `aee9170e` (the split, its row and recipe) and `fee62d97` (its host test and linked check). Built
  from a clean checkout of `fee62d97`:
  `make -f Makefile.native-standalone-bgends-test BUILD_ID=fee62d97fd11 bgends-gates`.
- Package evidence: [evidence/bgends-test/](evidence/bgends-test/).

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-ENDS` | `fee62d97fd11` | 74,340 | `03f5cbf0` | the read-boundary build with `KUI_BG_ENDS=1` |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

## How it fits [host]

- `__retail_resident_bss_end` `0x8c007e84` against `0x8c007ea0`.
- Stack: worst 240 of the 240 allowed (304 less the 64-byte margin), at the limit, and the gate passes.
- Off builds [host]: from the same clean checkout, all of these rebuild byte for byte:
  - the run reader pair (`553b2b0b…`, `943d3b5d…`);
  - the timer pair (`0698b83e…`, `ecfc49a2…`);
  - the read-pattern diagnostic (`c76fff80…`);
  - the phase breakdown (`7db2078c…`);
  - the read-boundary timeline (`51773d82…`);
  - the tail trial (`96757f0e…`).

## Checks [host]

- `tests/test_bg_ends.c` (ASan and UBSan) checks that the six states sum to `TOTAL` and how END is split. It
  covers:
  - a restart as FETCH;
  - a read finished by the interrupt after a GD call, reported 3,000 ticks later at the next call (`IRQT`
    = END, `LEFT` = 2);
  - a read finished in a call's wait (END not in `IRQT`);
  - a lost block (OVR, then a restart) with the read finished by the interrupt;
  - `CALLS` counting the calls that end while a read is followed.

  PASS.
- `tests/test_bg_bound.c` (the timeline without the split) PASS.
- `tools/check_bgtime_report.py --run 0 --ends`: the six rows and twelve words, in order and unchanged
  (24 linked cases). PASS. `--bound` on the read-boundary build PASS.
- `runtime_package.py verify`: PASS. ZIP unpacked fresh: `sha256sum -c` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.

## Rules, written before the run

One launch: three Arcade fights.

**The page counts only if:**
- `TCR` is 2;
- `SECT` ≥ 5,000;
- `SD CRC` + `SD TOK` ≤ 2;
- `DMA` + `FETCH` + `START` + `OK` + `OVR` + `END` = `TOTAL` exactly;
- `TOTAL` is within 10% of `WAIT`;
- `RD N` ≥ 100;
- `IRQN` ≤ `RD N`;
- `IRQT` ≤ `END`.

**The split:** S = `IRQT` / `END`.

| S | Reading | What it points to |
|---|---|---|
| ≥ 75% | END is reads the interrupt finished, waiting for the game's next GD call | `LEFT` / `IRQN` is how many blocks past its own wait a call would have to wait to catch the average such read; `IRQT` / `IRQN` is the wait per such read |
| ≤ 25% | END is inside the call that took the last block, between it and the report | the call path after the last block (not its check and copy, about 65 ticks) |
| between | both | each part per read: `IRQT` / `IRQN`, and (`END` − `IRQT`) / (`RD N` − `IRQN`) |

Also reported: `TOTAL` / `CALLS` (ticks between GD calls during reads) and END per read against the two
earlier runs (2,332 and 2,341 ticks).

## Not checked

- One launch.
- A block a fetch takes by programmed bytes (PIO, about 0.15% of blocks) does not update where the last
  reception ended. A read whose last block came that way is counted by its previous reception.
- Overruns are not counted in this build (the RS row's place).
