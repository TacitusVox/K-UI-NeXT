<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Read-boundary timeline on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-ReadBounds-DOA2-21DEC2026-1349CST-a5d7b9047a5d.zip`, 92,242 bytes, sha256
`384edc07da81bcb79ab9f6c33e2dd8731ed9c94bebee952104b2a1bd0b45e671`. One console launch of Dead or Alive 2
on the read timer's control with a read timeline. Console: run once on 21 December 2026, result in
[bgbound-result.md](bgbound-result.md).

## Why

The phase breakdown ([bgphase-result.md](bgphase-result.md)) found that blocks inside a read run only
18 µs over the wire. 3.55 s of the 6.40 s non-data wait lay outside them, about 4 ms per GD read. The
owner chose to measure the read boundaries next ("Measure the read boundaries").

The owner's aim: any fix must apply to every Background game, not just DOA2. Everything timed here is
shared code, the SCI3 stream and the delivery loop in `retail_async.c`. DOA2 is the test game.

- Source: `1e876b3e` (the timeline, its recipe and its rows) and `a5d7b904` (its host test and linked
  check). Built from a clean checkout of `a5d7b904`:
  `make -f Makefile.native-standalone-bgbound-test BUILD_ID=a5d7b9047a5d bgbound-gates`.
- Package evidence: [evidence/bgbound-test/](evidence/bgbound-test/).

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-BOUNDS` | `a5d7b9047a5d` | 74,356 | `f3add843` | SCI3 stage 1 (`KUI_BG_RUN=0`) with the timer and `KUI_BG_BOUND=1` |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

## What the timeline measures [code; host]

`src/experimental/bgtime/bg_bound.c`. The recipe renames `kui_sci_stream_fetch`, `_poll` and `_wait` in
`sci3.o`, and `kui_retail_gd_progress` in `retail_gd.o`. The timer (`bg_time.c`, under `KUI_BG_BOUND`)
tells the timeline of each GD call's end and gives that call's start.

A read is followed from the start of the GD call that accepted it until the service reports its last
sector delivered (the progress report). If a call ends with the read no longer pending or replaced (an
abort), the read stops there. Every followed tick goes to exactly one state:

| State | Meaning |
|---|---|
| `DMA` | a block on the wire, from its DMA start until a poll or wait ends the reception |
| `FETCH` | inside a fetch that carries the stream on (token search and arming, or a whole block by programmed bytes) |
| `TICK` (RST) | inside a fetch that restarts the stream (CMD12, idle wait, CMD18, first token) |
| `START` | from the accepting call's start to the read's first fetch, or to the end of a block already on the wire |
| `OK` | the card idle after a block that ended well |
| `OVR` | the card idle after a block that was lost (an overrun) |
| `END` | the card idle after the read's last block until the read is reported done: that block's check and copy |

Rows: `RD N TOTAL DMA FETCH`, `RS N TICK OVRN LOST` (restarts, their ticks, lost blocks, their DMA
ticks) and `ID START OK OVR END`. A fourth row, the longest spans, did not fit: the module has 28 bytes
to spare. Ticks are TMU0's, 1.28 µs each.

## How it fits [host]

- `__retail_resident_bss_end` `0x8c007e84` against `0x8c007ea0`. Stack: worst 236 of 304.
- Page: label and six rows, 13 lines.
- Off builds [host]: with `KUI_BG_BOUND` off, all of these rebuild byte for byte: the timer pair
  (`0698b83e…`, `ecfc49a2…`), the delivered run reader pair (`553b2b0b…`, `943d3b5d…`), the read-pattern
  diagnostic (`c76fff80…`) and the phase breakdown (`7db2078c…`).

## Checks [host]

- `tests/test_bg_bound.c` (ASan and UBSan) checks that the states always sum to the followed total. It
  covers:
  - a read that restarts the stream in its accepting call;
  - a carry;
  - a lost block and its restart;
  - a last block ended in a call's wait, with its check before the report;
  - time between reads, which is not followed;
  - a read whose first fetch comes in a later interrupt;
  - a BUSY fetch;
  - an abort;
  - a read accepted with a block on the wire, across TMU0's zero.

  PASS.
- `tools/check_bgtime_report.py --run 0 --bound`: the six rows and twelve words, in order and
  unchanged (24 linked cases). PASS. The earlier modules still pass their own checks.
- `runtime_package.py verify`: PASS. ZIP unpacked fresh: `sha256sum -c` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.

## Rules, written before the run

One launch: three Arcade fights.

**The page counts only if:**
- `TCR` is 2;
- `SECT` ≥ 5,000;
- `SD CRC` + `SD TOK` ≤ 2;
- `DMA` + `FETCH` + `TICK` + `START` + `OK` + `OVR` + `END` = `TOTAL` exactly. If not, the timeline is
  wrong and there is no result;
- `TOTAL` is within 10% of `WAIT`;
- `RD N` ≥ 100.

**Overhead:** O = `TOTAL` − 257 × `SD DMA`, where 257 ticks is one good block on the wire. Its parts add
up to O exactly. Each is a **TARGET** if 4 × part ≥ O:

| Part | Ticks | The general fix it points to (every Background game) |
|---|---|---|
| NOTICE | `DMA` − `LOST` − 257 × `SD DMA` | blocks' ends noticed late: the interrupt's level or route, or ending a block without waiting for the next call |
| LOSS | `LOST` + `OVR` + `TICK` | lost bytes and restarts: fewer overruns, or a cheaper restart |
| FETCH | `FETCH` | the token search and arming |
| START | `START` | a read waiting for its first fetch: start the stream inside the accepting call, or keep it streaming across reads |
| OK | `OK` | the card idle between good blocks of a read: start the next block before the check and copy wherever the loop does not yet |
| END | `END` | the last block's check and copy delay "done": the faster block check (bit order and CRC16, 72 µs a block) shortens it directly (corrected after the run: the code reports a read done only in a GD call, see [bgbound-result.md](bgbound-result.md)) |

Per read: `START` / `RD N` and `END` / `RD N`. Per lost block: (`LOST` + `OVR` + `TICK`) / `OVRN`.

The 25% line is a judgement, not a measured noise level. Which fix to build is the owner's call after
the result. A fix that passes on DOA2 is then confirmed on one or two other Background games before it
counts as general. That needs extra launches, and will be asked first.

## Not checked

- One launch: the spread between launches is unknown.
- The longest single spans are not shown (no room). Averages per read are.
- Time between GD reads, when no read is pending, is not followed: the game is not waiting then.
