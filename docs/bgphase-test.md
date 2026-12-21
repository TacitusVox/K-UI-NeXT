<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader phase breakdown on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-ReaderPhases-DOA2-21DEC2026-1333CST-2f81c5abe7ef.zip`, 92,684 bytes, sha256
`eed67dc6c01f2ce20d07b58c0161726d4a57e13709733fbee0198776cb7bba34`. One console launch of Dead or Alive 2
on the read timer's control with phase timers. Console: not yet run.

Why: the read-pattern result ([bgdiag-result.md](bgdiag-result.md)) ruled out read-ahead for DOA2 and
left two targets, which the owner asked to work on, reader only and with no change to game copies:
- the reads run at 1,779 µs a sector against 1,505 µs on the wire, about 60 µs a block that is not
  data;
- the reader's interrupt takes 182 µs a sector.

This build finds where each one goes. Fixes are proposed after its result, from its numbers.

- Source: `c64c7797` (the breakdown, its recipe and its rows) and `2f81c5ab` (its host test and linked check).
  Built from a clean checkout of `2f81c5ab`:
  `make -f Makefile.native-standalone-bgphase-test BUILD_ID=2f81c5abe7ef bgphase-gates`.
- Package evidence: [evidence/bgphase-test/](evidence/bgphase-test/).

## The modules

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-PHASES` | `2f81c5abe7ef` | 74,360 | `62d58a5a` | SCI3 stage 1 (`KUI_BG_RUN=0`) with the timer and `KUI_BG_PHASE=1` |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

## One block, as the control runs it [code]

`retail_async.c` `deliver_work` with `sci3.c`:
1. `kui_sci_stream_fetch` searches for the card's start token by programmed bytes (`token`, each byte
   one `raw` exchange), saves channel 1's registers, programs it, and turns the receiver on. This is
   the DMA start.
2. 513 bytes go by DMA and a 514th into RDR. The 515th overruns and stops the receiver. That raises
   the SCI's error interrupt (ERI) at the lowest level, about 257 ticks after the start.
3. The interrupt (through the game's SDK SCI route, `kui_retail_sdk_sci_dispatch`) or a GD call's
   `kui_sci_stream_poll`/`_wait` ends the reception with `finish`. That step stops the receiver and the
   channel, puts the channel's registers back, resets the SCI module after its overrun (`reset_module`:
   MSTP0 off and on), and sets the fast mode again.
4. The next block's fetch follows at once (step 1). Only then are the block just received checked
   (`kui_sci_stream_take`: bit order and CRC16 per byte) and copied (`kui_retail_cursor_feed`), while
   the next one is on the wire.

So the wire is idle from the end of step 2 to the end of step 4's fetch. A lost byte (an overrun before
the 513th) restarts the stream: CMD12, the card's idle wait, CMD18 and the first token.

## What the breakdown measures [code; host]

`src/experimental/bgtime/bg_phase.c`. The recipe renames `kui_sci_stream_fetch`, `_poll`, `_wait` and
`_take` in `sci3.o`, `kui_retail_cursor_feed` in `retail_cursor.o` and `kui_retail_sdk_sci_dispatch` in
`retail_async.o`. Each wrapper calls the reader's own function and reads TMU0 and the stream's state
around it. TMU0 ticks are 1.28 µs. The wrappers add about two TMU0 reads per step, about 1 µs a block.

| Row | Word | Meaning |
|---|---|---|
| `BK CONT CYCLE BETW FETCH` | `CONT` | blocks whose fetch carried on the stream from a block that ended well, within one GD read |
| | `CYCLE` | for those, ticks from the last DMA start to this one |
| | `BETW` | for those, ticks from the last block's end to this fetch's start |
| | `FETCH` | for those, ticks inside this fetch (token search and arming) |
| `END FINN FIN IRQEND IRQLAT` | `FINN`, `FIN` | receptions ended by a poll, and the ticks inside those polls (finish) |
| | `IRQEND`, `IRQLAT` | of those, the ones ended in the interrupt, and the ticks from their DMA start to that poll's start |
| `RST N TICK WAIT IRQN` | `N`, `TICK` | fetches that restarted the stream, and the ticks inside them |
| | `WAIT` | ticks inside GD calls' waits for a block to end |
| | `IRQN` | interrupts at the SDK route's entry |
| `CPU TAKE FEED IRQOTH IRQT` | `TAKE`, `FEED` | ticks checking blocks (CRC) and copying them |
| | `IRQOTH` | interrupt ticks not inside any wrapped step |
| | `IRQT` | interrupt ticks |

The interrupt's own entry before the SDK route calls the reader is the game's. It is not timed and
shows up as latency (`IRQLAT`).

## How it fits [host]

- Fit: `__retail_resident_bss_end` `0x8c007e94` against the stack at `0x8c007ea0`: 12 bytes to spare.
  The own-vector interrupt entry is not wrapped, because the SDK route never uses it (the build
  refuses without the route).
- Stack: worst 232 of 304. The fetch and poll wrappers are kept out of line. Inlined, they took the
  delivery loop to 244.
- Page: label and seven rows, 15 lines from row 108, under the 444 wrap.
- Off builds [host]: with `KUI_BG_PHASE` off, the timer pair (`0698b83e…`, `ecfc49a2…`), the delivered
  run reader pair (`553b2b0b…`, `943d3b5d…`) and the read-pattern diagnostic (`c76fff80…`) all rebuild
  byte for byte.

## Checks [host]

- `tests/test_bg_phase.c` (ASan and UBSan) runs against a scripted TMU0, stream and reader. It covers
  a restart; a block ended in the interrupt with the next started there; one ended in a call's wait; a
  BUSY fetch; an overrun and its restart; a carry into the next GD read (not counted as a cycle); a
  programmed-byte fetch (no cycle after it); and TMU0 passing zero. PASS.
- `tools/check_bgtime_report.py --run 0 --phase` runs the linked report (24 cases) and checks the seven
  rows and the sixteen words in order and unchanged. PASS. The timer pair and the diagnostic still
  pass their own checks.
- `runtime_package.py verify`: PASS. ZIP unpacked fresh: `sha256sum -c` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.

## Rules, written before the run

One launch: three Arcade fights.

**The page counts only if it has:**
- `TCR` 2;
- `SECT` ≥ 5,000;
- `SD CRC` + `SD TOK` ≤ 2;
- `CONT` ≥ half of `SD DMA`;
- `CYCLE` ≥ 257 × `CONT`;
- `FETCH` + `BETW` < `CYCLE`;
- `IRQLAT` ≥ 257 × `IRQEND`;
- `IRQEND` ≤ `FINN`;
- `IRQOTH` ≤ `IRQT`.

Wait per sector is compared with the read-pattern run's 1,772.7 µs. Outside ±10% it is noted.

**Target 1, the time that is not data.** The overhead to explain is O = `WAIT` − 1,176 × `SECT` ticks
(1,176 ticks is one 2352-byte sector at the wire's 0.64 µs a byte). Each part is a **TARGET** if 4 ×
part ≥ O, a quarter or more:

| Part | Ticks | What a fix would work on |
|---|---|---|
| END | `CYCLE` − `FETCH` − `BETW` − 257 × `CONT` | noticing a block's end and finishing it. Per block: (`IRQLAT` / `IRQEND` − 257) is the interrupt's latency and `FIN` / `FINN` the finish |
| FETCH | `FETCH` | the token search and arming the channel |
| BETW | `BETW` | work between a block's end and the next fetch |
| RST | `TICK` | stream restarts, mostly after lost bytes (`SD OVR`) |

If END + FETCH + BETW + RST < O / 2, most of the overhead lies outside the blocks of a read (between
GD reads, or in the game), and the result says so.

**Target 2, the interrupt.** Interrupt time a sector = `IRQT` × 1.28 / `SECT` µs.
- If `IRQOTH` × 10 ≥ `IRQT` × 3 (30% or more), the interrupt's own entry, exit and bookkeeping are the
  target.
- Otherwise the target is the largest per block of `TAKE` / blocks, `FEED` / blocks, `FIN` / `FINN`
  and `FETCH` / `CONT`, where blocks = `SD DMA` + `SD PIO`.

`TAKE` and `FEED` run while the next block is on the wire. They cost the game processor time, not wire
time, unless `TAKE` + `FEED` per block passes 257 ticks.

The 25% and 30% lines are judgements, not measured noise levels. Which fix to build, if any, is the
owner's call after the result.

## Not checked

- The breakdown has not run on a console.
- One launch: the spread between launches is unknown.
- The game's own interrupt entry before the SDK route, and how long the game keeps interrupts masked,
  are not separated: both are in `IRQLAT`.
- Time between GD reads is not broken down. The rule above only says whether it is most of the
  overhead.
