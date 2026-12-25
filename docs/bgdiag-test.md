<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Read-pattern diagnostic on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-ReadPattern-DOA2-21DEC2026-1302CST-d6f257fab025.zip`, 92,518 bytes, sha256
`e09c65d92b63c04a6aab9d2a81eaa941c0ccdca06db69b834f8cce5a0a439b75`. One console launch of Dead or Alive 2
on the read timer's control with counters added. Console: run 21 December, read-ahead NO ([result](bgdiag-result.md)).

Why: the timer pair ([bgtime-result.md](bgtime-result.md)) showed NO GAIN for the run reader: −2.6% wait
per sector, with both readers at about 75% of the wire and the 2352-byte-sector ceiling at about 87%.
The owner will not change game images until the readers are done, so fewer bytes are out. The one
lever left is read-ahead: fetching the next sectors while the card is idle. The owner chose to measure
DOA2's read pattern first ("Measure DOA2's read pattern"), on the control alone, one launch.

- Source: `57bbef34` (the diagnostic, its recipe and its rows) and `d6f257fa` (its host test and linked
  check). Built from a clean checkout of `d6f257fa`:
  `make -f Makefile.native-standalone-bgdiag-test BUILD_ID=d6f257fab025 bgtime-gates`.
- Package evidence: [evidence/bgdiag-test/](evidence/bgdiag-test/) (the README in the ZIP,
  `make_package.py`, inventory and sums).

## The modules

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-DIAG` | `d6f257fab025` | 74,108 | `a392210d` | SCI3 stage 1 (`KUI_BG_RUN=0`) with the timer and `KUI_BG_DIAG=1` |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

No second module: the question is about the game's reads, which the control shows; the run reader
had no room (52 bytes spare) and its runs already showed NO GAIN.

## What the diagnostic measures [code; host]

`src/experimental/bgtime/bg_time.c` under `KUI_BG_DIAG`. Beside the timer's two renames, the recipe
renames `kui_retail_async_irq` and `kui_retail_sdk_sci_dispatch` in `retail_async.o` and
`kui_retail_gd_progress` in `retail_gd.o`. Its twelve words are ordinary BSS (the control has room).
All times are TMU0 ticks, 1.28 µs each.

| Row | Word | Meaning |
|---|---|---|
| `RD READ SEQ SEQSECT MAXSECT` | `READ` | reads (PIOREAD or DMAREAD) the game asked for |
| | `SEQ` | reads that start where the last read ended (`lba` = last `lba` + `count`) |
| | `SEQSECT` | sectors in those reads |
| | `MAXSECT` | the largest read, in sectors |
| `RD BUSY LAG HIDE HIDE16` | `BUSY` | per read, from the start of the call that accepted it to *done*, the moment the progress report saw its last sector. Any time the reader waits for the next call or interrupt is inside it |
| | `LAG` | per read, from *done* to the end of the call at which the game learns of it |
| | `HIDE` | per `SEQ` read, the lesser of its *idle* (from the last read's *done* to this read's accepting call) and its `BUSY`: what a reader that had started it straight after the last read could have taken off |
| | `HIDE16` | the same with a 16-sector buffer: a read of more than 16 sectors counts 16/`count` of it |
| `IRQ TICK N MAX NOSTAMP` | `TICK`, `N`, `MAX` | ticks inside the reader's interrupt (by either entry), how many, the longest |
| | `NOSTAMP` | reads that closed with no *done* from the progress report (an abort): their *done* is the end of that call, their `LAG` 0 |

`HIDE` is a ceiling. It assumes the read-ahead guessed right every time, for sequential reads only, and
it charges nothing for the read-ahead's own cost: its interrupts and copies, which take processor time
from the game, and a buffer, for which the resident has no room (where it would live is not part of
this step).

## How it fits [host]

- Fit: `__retail_resident_bss_end` `0x8c007d94` against the stack at `0x8c007ea0`.
- Stack: `check_retail_stack.py` worst 212 of 304.
- The page: label and six rows of two lines, 13 lines from row 108 at 22 pixels, under the 444 wrap.
- Off builds [host]: with `KUI_BG_DIAG` off the timer pair rebuilds to its delivered bytes (`0698b83e…`,
  `ecfc49a2…`), and with `KUI_BG_TIME` off the delivered run reader pair too (`553b2b0b…07cc`,
  `943d3b5d…faf9`).

## Checks [host]

- `tests/test_bg_time.c -DKUI_BG_DIAG=1` (ASan and UBSan), against a scripted TMU0 and service: the
  first read; sequential reads after long and short idle (`HIDE`, `HIDE16`); a read done inside its own
  call; an abort with no stamp (`NOSTAMP`); a non-read command; a read replaced while still seen pending;
  both interrupt entries; TMU0 passing zero. The timer's own eight cases still pass. PASS.
- `tools/check_bgtime_report.py --run 0 --diag` runs the linked report in the SH model (24 cases): the
  six rows, the diagnostic's twelve words in order and unchanged, TCR0 read once, the region written
  only at the timer's two words. PASS. Refused on the timer-only control, which has no diagnostic.
- `runtime_package.py verify`: PASS for both modules. ZIP unpacked fresh: `sha256sum -c` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`. No K-UI in
  the package.

## Rules, written before the run

One launch: three Arcade fights, buttons as the owner likes.

**The page counts only if it has:**
- `TCR` `00000002`;
- `SECT` at least 5,000 (`1388`);
- `SD CRC` + `SD TOK` at most 2 (each is one block read again, about 2 ms; any is noted);
- `SEQ` ≤ `READ`, `HIDE16` ≤ `HIDE` ≤ `BUSY`, and `LAG` < `WAIT`. If any fails, the diagnostic is wrong
  and there is no result.

The read-ahead answer also needs `NOSTAMP` ≤ `READ` / 100. Wait per sector (`WAIT` × 1.28 / `SECT`)
is compared with the timer pair's control, 1,757.9 µs. Outside 1,582 to 1,934 µs (±10%) it is noted,
because the counters or the session changed the timing, but the rules below are ratios within the page
and still read.

**1. Can read-ahead cut the game's wait?**

| Raw numbers | Answer |
|---|---|
| `HIDE16` × 5 ≥ `WAIT` | **WORTH DESIGNING**: a 16-sector read-ahead could take at least a fifth off the wait, more than the about 14% any faster card path could |
| `HIDE` × 5 ≥ `WAIT` > `HIDE16` × 5 | **ONLY WITH A BIG BUFFER**: the idle time is there, but only for reads larger than 16 sectors |
| `HIDE` × 5 < `WAIT` | **NO**: even a perfect read-ahead could not take a fifth off. The control is then close to what 2352-byte sectors allow in this game |

**2. Are the reads themselves near the wire?** Reader time per sector = `BUSY` × 1.28 / `SECT` µs,
against 1,505 µs (2352 bytes at 0.64 µs a byte).

| Raw numbers | Answer |
|---|---|
| ≤ 1,731 µs (15% over) | **NEAR THE WIRE**: a faster card path has little left |
| > 1,731 µs | **TIME LOST BETWEEN BLOCKS**: where it goes is the next question |

**3. Does the game's own checking set the wait?** If `LAG` × 5 ≥ `WAIT`, at least a fifth of the wait
is the game not having looked yet, which no reader can shorten. Otherwise the game looks promptly.

**4. The interrupt** (descriptive): `TICK` × 1.28 / `SECT` µs a sector, and `MAX` × 1.28 µs. If `MAX` ≥
13,021 ticks (`32DD`, one 60 Hz frame), one interrupt can cost a whole frame, and that is flagged.

Also shown as measured, no rule: average read = `SECT` / `READ` sectors; sequential share =
`SEQSECT` / `SECT`; `MAXSECT`.

The 20% and 15% lines are judgements, not measured noise levels. The 20% line was chosen to sit above
the about 14% the card path could ever give. Whatever the answer, the next step is the owner's call.

## Not checked

- One launch: how much the pattern varies between launches is unknown.
- Read-ahead's own cost and the buffer's room are not measured (above); `HIDE` is a ceiling.
- The run reader's pattern is not measured; the game asks for the same reads either way.
