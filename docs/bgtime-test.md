<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Read timer pair on Dead or Alive 2: build, pass rule and delivery (21 December 2026, CST)

Package `KUI-ReadTimer-DOA2-21DEC2026-1217CST-1c42658ecc3f.zip`, 137,710 bytes, sha256
`e0b5cc2c47066f626beeb61a2e7b7361335de6b2605695ea9e1e65b5aadea20e`. Two console launches of Dead or
Alive 2: the run reader and its control, both with a timer. Console: run 21 December, NO GAIN ([result](bgtime-result.md)).

Why: the first console result ([bgrun-result.md](bgrun-result.md)) timed one transition per launch from
video, and the owner pointed out that button presses change that time. This pair puts raw numbers on
the return page instead, from the game's own clock.

- Source: `1c42658e` (the timer, its recipe and the report switch) and `f3cd81fd` (its host test and
  linked check). Built from a clean checkout of `f3cd81fd`:
  `make -f Makefile.native-standalone-bgtime-test KUI_BG_RUN=0 BUILD_ID=f3cd81fdbd05 bgtime-gates` and
  `KUI_BG_RUN=1 BUILD_ID=1c42658ecc3f`. The two build IDs only tell the two pages apart: both modules
  build from either commit.
- Package evidence: [evidence/bgtime-test/](evidence/bgtime-test/) (the README in the ZIP,
  `make_package.py`, inventory and sums).

## The modules

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-CONTROL` | `f3cd81fdbd05` | 73,544 | `105d4ea5` | SCI3 stage 1 (`KUI_BG_RUN=0`) with the timer |
| `2-RUNS` | `1c42658ecc3f` | 76,136 | `6c6c8fa1` | the run reader (`KUI_BG_RUN=1`) with the timer |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

## What the timer measures [code; host]

`src/experimental/bgtime/bg_time.c`, in front of `kui_retail_async_call` and `kui_retail_async_after`
(renamed in `retail_async.o` by the recipe, as the run probe did). It reads TMU0's count and, at the end,
TCR0; it never writes a timer. The game's SDK runs TMU0 free from 0xffffffff at Pck/64: 781,250 ticks a
second, 1.28 µs a tick (`include/kui/toy_pilot_clock.h`). The page shows TCR0, so each page says whether
that held (`00000002`).

| Word | Meaning |
|---|---|
| `SECT` | sectors the GD service delivered (its own `diag.sectors_read`) |
| `WAIT` | ticks the game waited for reads: for each call's end at which a PIOREAD or DMAREAD was pending, the ticks to the next call's end. A read ends where the game learns it has ended, at the end of the call that finds it done |
| `CALL` | ticks inside the game's GD calls, from the reader's start of each call to its end: processor time the reader takes from the game with interrupts masked |
| `TCR` | TCR0 at the end |

Derived, per page:

- wait per sector = `WAIT` × 1.28 / `SECT` µs;
- share of the wire = 1024 × `SECT` / `WAIT` (2048 bytes a sector against 0.64 µs a byte on the wire).
  No reader can pass about 87%: the card holds 2352-byte sectors, read as 514-byte blocks;
- time inside calls per sector = `CALL` × 1.28 / `SECT` µs.

Not measured, for room: the time inside the reader's interrupt. The words are 32 bits; `WAIT` wraps
after 91 minutes of waiting, far beyond three fights.

## How it fits [host]

The run reader had 84 bytes to spare. The timer's eight words live in the region's `vector400`, which the
SDK route never fills, reads or installs (`retail_async.c` copies its templates only without the route,
and with `KUI_NATIVE_SDK_SCI_STRUCTURAL` the reader never changes VBR); a static assertion ties the
words to that vector, and the build refuses without the route. Its code is inlined into the GD entry.
Under `KUI_BG_TIME` (set only by this recipe), `retail_resident.c` shows the timer's row in place of the
report's last row (SCI3's `SD FIX AHEAD DEFER`, which SCI3 never counts, or the run reader's `RDR IRQ
CALL WAIT`) and leaves out `FN CMD` and `LBA COUNT DEST`, as the low RAM-map build does. The call count
was dropped from the row: with it the run reader was 12 bytes over.

- Fit: `__retail_resident_bss_end` `0x8c007b20` (control) and `0x8c007e6c` (run reader) against the stack
  at `0x8c007ea0`: the run reader has 52 bytes to spare.
- Stack: `check_retail_stack.py` worst 204 (control) and 228 (run reader) of 304 with its margin.
- Off builds: without `KUI_BG_TIME` the tree rebuilds both delivered modules byte for byte:
  `KUI_BG_RUN=0 BUILD_ID=2b6b9115bd54` gives sha256 `553b2b0b…07cc` and `KUI_BG_RUN=1
  BUILD_ID=a3dd159b5f96` gives `943d3b5d…faf9`, as in the run reader's package.

## Checks [host]

- `tests/test_bg_time.c` (ASan and UBSan): the timer's arithmetic against a scripted TMU0 and GD
  service. It covers calls with nothing pending; one read from its REQUEST to the CHECK that finds it
  done; a non-read command, which is not counted; a PIO read; TMU0 passing zero during a read; and a new
  read accepted before the old one was seen ending. PASS.
- `tools/check_bgtime_report.py` runs the linked report of each module in the SH model (24 cases each).
  It checks the rows above and the words each shows. It also checks that the report reads TCR0 once
  and no other MMIO, writes only its two copied words and the stack, and leaves every counter
  unchanged. With every row four words long, LTO fixed the formatter's count at 4
  (`retail_display_values.constprop.0`); the check models that. PASS for both.
- `runtime_package.py verify`: PASS for all three modules. ZIP unpacked fresh: `sha256sum -c` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`. No K-UI in
  the package.

## Pass rule

One launch each, the same three Arcade fights with the same character, buttons as the owner likes.

**The pages count only if both pages have:**
- `TCR` `00000002`;
- `SD CRC` and `SD TOK` 0;
- `SECT` at least 5,000.

If not, there is no result, and the next step is the owner's call.

| Run reader's wait per sector against the control's | Result |
|---|---|
| at least 10% lower | **PASS**: the run reader is faster where the game waits |
| within 10% | **NO GAIN** shown |
| more than 10% higher | **SLOWER** |

The run reader's time inside calls per sector should be no more than 10% above the control's. If it is
higher, the result says that the gain costs the game processor time.

The 10% margin is a judgement, not a measured noise level: one launch per reader (the owner's rule)
cannot measure how much the same reader varies between launches.

## Not checked

- The timer has not run on a console. A wrong guess about TMU0 shows as a `TCR` other than `00000002`.
- The interrupt's own time is not measured, so how the two readers compare there is not shown.
- No host model runs the game, so how much DOA2 reads in three fights is the console's answer.
