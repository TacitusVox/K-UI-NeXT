<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the run reader, fast Background reading on Dead or Alive 2

Status: draft for review (21 December 2026, CST). The sketch is on branch `claude/project-thread-8rz2bd`,
behind `KUI_BG_RUN`, off everywhere.

Tags as in the SCI3 and SCI4 specs: [console] measured on the owner's Dreamcast, [code] read in this
tree, [count] counted from records or builds, [estimate] arithmetic on stated inputs, [design] what this
spec decides, [inference] reasoned but not measured.

## In short

- **The target.** On the stand-alone New reader with Background loading, DOA2 lags for about five
  seconds before each fight, while the fighters introduce themselves; the fight itself plays solidly
  [owner, 21 Dec]. That stretch is where the game reads from the card while it draws. The run reader
  must make it smooth and must not move any reading into the fight.
- **Why it lags today.** The Background reader takes one card block per DMA. After each block the wire
  stands still until the processor comes back. In DOA2 the processor comes back almost only inside
  the game's own EXEC and CHECK calls, and each such call waits, with interrupts masked, until 20 blocks
  have arrived since the last one: about 7 ms of a 16.7 ms frame [console, 3 Oct; study].
- **What changes.** A *run*: one DMA takes many blocks without a stop, into the part of the game's
  own buffer the read has not reached yet, while the game draws. A call then sorts blocks that are
  already there, about 42 µs each, instead of waiting 378 µs for each. No memory is taken from the game.
- **Is the wire quiet enough in DOA2?** Yes. The second run probe lost one byte per about 614 KB once
  a run was going, and 121 of 188 probes ran a full 64 KiB with no loss [console, 21 Dec,
  run-probe2-result.md]. The study's line for writing this spec was one per 6 KB.
- **What it should give** [estimate, `run_estimate.py`]: about 48 blocks per frame of the wire's 50,
  against about 20 today, and about 1 to 2 ms masked per call instead of about 7. On the wire's own
  terms that is about 98% of its limit against 87% for today's stream.
- **What stays.** A CRC16 check of every block, today's
  single-block stream for everything a run cannot do, the floor of 20 blocks per call, and the
  scheduler's retry rules. With its switch off the reader is today's, byte for byte.
- **Where it stands (21 December).** Built and packaged for the console test
  (`KUI-RunReader-DOA2-21DEC2026-0835CST-a3dd159b5f96.zip`, record [bgrun-test.md](bgrun-test.md)): the
  launch-only setup code moved into the receive areas (section 5), and the scheduler half passes the
  stand-alone demand proof with runs on (6.4). Host checks only; not run on the console yet.
- **The console test** (section 11): DOA2, Arcade, through three fights, against today's reader as
  the control, with a stopwatch on the introductions and the return page's run counts.

## 1. Base and scope

- **Base.** Commit `814d9fb7` (branch `claude/project-thread-f3qmr9`, "Record the second run probe's
  DOA2 result"), and on it the reader of SCI3 stage 1: the stand-alone New reader built by
  `Makefile.native-standalone-sci3-test` (SCI3's driver in place of today's, its SCI totals on the
  return page, the 128-slot map). That is the reader of
  `KUI-SCI3-Stage1-DOA2-20DEC2026-0825CST-2b6b9115bd54.zip`, and it is the console test's control.
- **In scope.** The stand-alone New reader with Background loading and Virtual VMU Off, plain reads
  into main memory, DOA2 first.
- **Out of scope.** The CE readers, the VMU readers, the foreground reader, every delivered recipe
  (none changes: section 9), sound and video memory reads, byte streams. Another game is a later step,
  once DOA2 has passed.
- **Earlier work.** The thread before this one (Fable) wrote a sketch, a host model and part of a spec
  that were never pushed and are lost. This spec and its sketch were rebuilt from the study
  (`background-runs-study/run_sketch.c`, `background-sci4-study/run_estimate.py`) and the probes.

## 2. What the console has measured [console; count]

| Measure | Value | Source |
|---|---|---|
| The wire's limit per block (516 bytes at 0.64 µs) | 330.2 µs | study |
| Today's stream, block to block, attended | 377.9 µs (87%) | console, 2 Oct |
| SCI2's run reader, attended | 336.7 µs (98%) | console, 15 Dec |
| DOA2 today, floor 20: masked per waiting call | about 6.8 ms for 18 blocks | console, 3 Oct |
| DOA2 today: blocks the interrupt brought | 7.5 to 12% | console, 3 Oct |
| Run probe 2: bytes per lost byte past the first KiB | about 614 KB | console, 21 Dec |
| Run probe 2: probes that lost a byte in their first KiB | 54 of 188 (29%) | console, 21 Dec |
| Run probe 2: probes that ran the full 64 KiB | 121 of 188 (64%) | console, 21 Dec |

The probes ran mostly while the game waited at its loads, calling the drive's status about every
10 µs; a fight may cost more bytes. The run reader's own counters (section 10) answer that on the
first launch.

## 3. The design [design]

### 3.1 Where a run lives

A run's raw wire bytes are written by channel 1 into the game's own destination buffer, above the
part the read has already delivered:

```
 dest                 dest+out        base                                 end    dest_end
  |---- delivered ----|--- 1 block+ ---|======== raw wire bytes of the run ======|..|
                                  (margin, line aligned)
```

- `base` = the first 32-byte line at or above `dest + out + 512`, where `out` is the output the
  cursor has delivered. `end` = `dest_end` rounded down to a line. The channel's count is
  `end - base`, at most 64 KiB, and at least `RUN_MIN` (4 KiB); below that no run is armed.
- The cursor writes each block's output below the raw bytes of that same block. A block's output is
  at most 512 bytes and a block takes at least 515 wire bytes, so with the 512-byte margin the output
  of block *k* always ends at or below the start of block *k*'s data on the wire: no output byte is
  ever written over a raw byte that has not been read. This does not depend on the direction in
  which `memcpy` copies.
- Runs are used only for a plain `DMAREAD` or `PIOREAD` whose destination is main memory (P1, after
  the reader's own rebasing), for the request's own blocks. Never for sound memory, video memory,
  the CE paths or byte streams. The run never extends past the destination's end, so it never reads
  ahead of the request: the blocks past the run's room are read by today's single-block stream.
- A cooked 2048-byte track gives 512 output bytes per block, so a run covers about 99% of what is
  left of the request. A 2352-byte track gives about 446, so a run covers about 86% of it, and the
  remainder falls to the next run or to single blocks.

### 3.2 The cache rules

The SH-4's DMA does not see the operand cache. Three rules keep the two apart:

1. **Purge before arming.** Every line of `[base, end)` is purged (`ocbp`: written back if dirty,
   then dropped) before the channel starts. No dirty line of the game's can later be written over
   the run's bytes.
2. **Never read a byte before the channel has stored it.** While the channel runs, the driver reads
   only whole lines below `DAR`, less one line of margin. A line read too early would be cached with
   stale contents. After the channel has stopped, everything below `DAR` may be read.
3. **Purge again on every new arming** over a region that an earlier run's harvest has read.

A dirty line that the game itself writes inside the raw region during a run (a game should not; it
owns the buffer only when the read completes) can only spoil raw bytes, and every block is checked
by its CRC16 before it is used: a spoiled block is read again by today's path.

### 3.3 How a run starts

From the token search of a block already in progress there is nothing new: a run begins after
`CMD18` at the cursor's next block. The commands are sent by programmed bytes, as today. Then,
instead of waiting for the card's token with the processor (up to about 2 ms on the owner's card),
the channel is armed at once: **the run takes the card's wait and its token itself**. The harvest
skips the `0xff` bytes before each token. So a restart costs the processor about 0.15 ms of commands
and no masked wait; the card's access time passes while the game runs.

### 3.4 Taking blocks out of a run (the harvest)

A run's receiver takes the card's bytes most significant bit first (`SCMR.SDIR`), so the bytes lie
in memory as the card sent them and need no reversal. `kui_sci_run_next`: from the last byte sorted,
skip `0xff`; the next byte must be the token `0xfe`; then 512 data bytes and the two CRC bytes must lie
wholly in the readable part (rule 2). The CRC16 is computed over the bytes as stored and compared;
then the block is fed to the cursor from where it lies, and the run's block number advances. A wrong
token or a wrong CRC ends the run's use: nothing past that byte is trusted, and the block is read
again by today's stream. Today's stream keeps its own order and its own check, unchanged.

### 3.5 How a run ends

A run ends in one of four ways: its count is reached (the region is full); a byte is lost (the
receiver overruns because channel 1 was held off the bus by the game's own DMA); the game takes
channel 1; or the reader stops it (below). In each case `finish`: receiver stopped, channel stopped
and checked to be still ours, the game's channel-1 registers put back (saved at arming, as today),
the module reset after an overrun, the fast setting restored, the card deselected. Then a last
harvest with everything below `DAR` readable. The card is still sending: `CMD12` stops it.

A run is stopped by the reader:
- before any GD call other than `EXEC`, `CHECK` and the drive status returns to the game (a new
  request, an abort, a seek): the destination is the game's again from then on;
- before the request is reported complete: the raw region lies inside the destination;
- when a harvest finds a bad block (CRC, token): the run's later bytes are not trusted.

### 3.6 Who serves a run

- **The game's EXEC and CHECK calls** (masked): take what has arrived. The floor stays: if fewer
  than 20 blocks were delivered since the previous call, the call waits, as today, but now for a run
  that keeps arriving at wire speed. Blocks a run had already brought cost a sort, not a wait, so a
  call takes up to 64 of them (`RUN_CALL_BLOCKS`) beside today's own limit. In the introductions a
  frame's worth of blocks is already there, so the call only sorts.
- **The reader's interrupt** (level 1, when the game lets it in): a run's end raises the receive
  error interrupt (`ORER`). The interrupt ends the run, takes at most 8 blocks, as today's interrupt
  brings at most 8, and arms the next run (which stops the card first). While a run is still going,
  the interrupt returns at once; it never waits for a run.
- **A run is armed** when the request needs a block, no run holds the card, the read is plain (3.1),
  the stream does not already hold that block, and the rate rule allows it. Its region reaches at most
  as far as the request's remaining blocks at 516 wire bytes each, plus 4 KiB for the card's wait.
- **A call that waits on a run** gives up after 200,000 polls (`RUN_POLLS`, far beyond a run's
  64 KiB): the run is ended and the block falls to today's stream.
- **Fallback, a rate rule.** A run that ends with fewer than 4 blocks counts as a short run. Two short
  runs in a row put the request back on today's single-block stream for 64 blocks; then runs are tried
  again. A request whose remainder is below `RUN_MIN` is finished by single blocks.

### 3.7 What a call costs, worst case [design; estimate]

| Step | Time |
|---|---|
| Harvest, per block | about 42 µs (November's measure for a sort and a copy) |
| Restart: `CMD12`, its busy bytes, `CMD18` | about 0.15 ms of commands |
| Purge of a 64 KiB region before arming | 2,048 `ocbp`, about 0.05 ms [estimate] |
| Interrupt entry, its 8-block limit | at most about 0.5 ms |

## 4. State and memory [code; count]

| What | Where | Bytes |
|---|---|---|
| The run: region, bytes readable, bytes sorted, next block, state and flags (`struct kui_sci_run`) | resident BSS (`run_state`) | 24 |
| The scheduler's counts and rate rule (`run`: arms, shorts, blocks, skipped, out, resume, taken, row) | resident BSS | 32 |
| The game's channel-1 registers while a run holds the card | the stream's own `saved[]`, free then | 0 |
| A run's raw bytes | the game's own destination, above its output (3.1) | 0 of ours |

No memory is taken from the game, no new cache rule applies to memory the reader owns, and the region
layout (`0x760` bytes, the stage's checks) is unchanged. A run holds the card from its arming until it
is ended; while it does, the stream's state is `LOST`, so the stream's next fetch stops the card
(`CMD12`) before anything else.

## 5. The sketch, its room and its stack [count]

The sketch is in four source commits on `claude/project-thread-8rz2bd`, all behind `KUI_BG_RUN`:
the driver half in `src/experimental/sci3/sci3.c` (arming, sorting and ending a run, sharing SCI3's
own `start`, `arm` and end of a reception), the scheduler half in `src/loader/retail_async.c` (3.6),
and two return-page rows in `src/loader/retail_resident.c` (section 10).

**With the switch off** (`KUI_BG_RUN=0`, `BUILD_ID=000000000000`) the reader is SCI3 stage 1 byte for
byte: SHA-256 `97e7b340…f06271d5`, payload CRC32 `594ca2c9`, 73,492 bytes, as built from the base.

**Built 21 December:** step 1 of the plan below fitted it with 84 bytes to spare (record
[bgrun-test.md](bgrun-test.md)). **As first linked, it did not fit.** Linked with the reader's own script, the resident's BSS
ends at `0x8c008138`; the guarded stack begins at `0x8c007ea0`. **664 bytes over.** What it costs
against SCI3 stage 1, by symbol (bytes):

| Symbol | Change | | Symbol | Change |
|---|---|---|---|---|
| `deliver` (run taking, the call cap; `kui_sci_run_start` and `_next` inlined) | +918 | | `end_dma` (shared end of a reception) | +436 |
| `start` (shared `CMD18`) | +164 | | `run_finish` | +140 |
| `kui_retail_resident_dispatch` (ending a run on other calls) | +128 | | `stop_card` (now shared) | +124 |
| `run_end` (the rate rule) | +120 | | `arm` (shared arming) | +104 |
| `run_plain` | +52 | | state, report, IRQ, `write_out` | +128 |
| `finish` (now on `end_dma`) | −380 | | `kui_sci_stream_fetch` | −224 |
| **Total** | **+1,708** | | | |

Outlined, `kui_sci_run_next` is 432 bytes and `kui_sci_run_start` 272.

**The plan to fit it** (the build step's first task) [design; estimate]:

1. **Move the launch-only adoption code into the receive areas**, as the native DMA reader already
   does (`retail_resident_native_dma.ld`, section `.native_dma_cold_init`).
   `kui_retail_resident_init` is 722 bytes and runs once, before the first SCI reception; `area0`
   and `area1` are 544 bytes each and are first written by that reception. The function must be
   split in two (each part at most 544 bytes), and the structural stage's check that the region
   lies wholly above the loaded binary (`native_standalone_reader_stage.inc`, `region <
   low + resident_bytes`) must accept the cold parts inside it, for this test build only. That frees
   722 bytes for 664: a margin of 58.
2. **If that margin is too thin:** sort a run in the wire's own order (no `SDIR`) through the same
   in-place reversal and CRC as `kui_sci_stream_take`, factored out under the switch, instead of the
   run's own CRC loop. About 100 to 200 bytes [estimate], at a small cost in time per block.
3. Ruled out: dropping the reader's diagnostics (the SDK route requires the loader timeline), a
   smaller map (the 64-slot map moves the stack down by exactly what it saves), moving the stack.

**Stack** [count; from the call graph of the unfitted link]: worst 228 bytes of the 304 the reader
allows, against 208 for SCI3 stage 1. Worst path: `kui_retail_async_irq` → `deliver` →
`kui_sci_stream_fetch` → `start` → `command`. To be measured again on the fitted link.

## 6. Host checks [host-checked, not console]

`tests/run_bgrun.sh` runs all of these; `tests/bgrun_faults.py` runs 6.3.

### 6.1 The driver half against a register model

`tests/test_bgrun.c` steps the SCI, channel 1, the operand cache and the card byte by byte. The model
stops the test at once when: the channel writes a line the cache holds; a run is armed over a cached
line; the driver reads a byte of the region the channel has not stored; an output byte lands on a run
byte not yet read; the game's channel registers are not back after a run; `CMD18` is sent while the
card still streams. The card has variable gaps and can corrupt a token or a CRC; a byte can be lost
at any position (optionally taken late, as the console does); an overrun halts the receiver until a
module reset; another owner can take the channel.

Result: **14 scenarios, 9,312 reads, 0 failures**, under AddressSanitizer with UndefinedBehavior-
Sanitizer and under UndefinedBehaviorSanitizer alone. The lost byte was swept over 9,192 positions of
a run; 26,057 blocks were taken while their run was live and 20,029 after it had ended.

### 6.2 SCI3's own stream, with runs compiled in

The run sketch shares SCI3's `start`, arming and end of a reception. With `KUI_BG_RUN=1`, SCI3's
stream transcripts are **the same** as the delivered stream's (35 scenarios, 1,252 lines), and SCI3's
own stream checks **pass**.

### 6.3 Deliberate faults

33 one-line faults in the run code (and the shared code it uses), each built and run against 6.1:
**33 of 33 caught**. Among them: no purge, no or half a line of margin, a margin short of a block,
no 64 KiB cap, the 4 KiB floor dropped, a busy channel not refused, the card not stopped before
`CMD18`, the bit order left LSB first, the game's channel not restored, a foreign channel's registers
overwritten, no module reset after an overrun, the card left selected, the token or the CRC not
checked, the CRC bytes swapped, a bad block skipped over, an ended run reported pending, the wrong
address to `CMD18`, the channel counted past its region.

Left out as harmless, with the reason: a wrong token byte skipped over (the CRC16 stops the run at the
next false token); reading to `DAR` less 32 bytes without rounding to a line (the line below it is
always wholly stored); trusting bytes stored before another owner took the channel (they are the
card's); not checking the source address while sorting a live run (a takeover leaves the receiver
without its channel, so it overruns within two bytes and the run ends; the end of a reception checks
ownership itself).

### 6.4 Not host-checked yet

The scheduler half in `retail_async.c` (run taking, the call cap, the rate rule, ending runs on other
GD calls, keeping the interrupt hooked while a run holds the card) is checked only through the test's
own copy of its rules in 6.1. The build step adds it to the async reader's host test
(`KUI_RETAIL_ASYNC_TEST`).

## 7. Risks [inference]

| Risk | What would show it | What happens then |
|---|---|---|
| DOA2 reads its buffer, or writes into it, before the read completes | CRC errors on the return page (`SD CRC`) | the block is read again; the run's later bytes are not used |
| The fight's own DMA costs more bytes than the loads did | many short runs (`RUN SHORT`), more overruns | the rate rule falls back to single blocks: today's speed, not worse |
| DOA2's introduction reads are not plain main-memory reads (sound memory, a stream) | `RUN SKIP` high, `RUN ARM` near 0 | no gain; the next study must look at what DOA2 reads there |
| Runs end early, so restarts eat the gain | `RUN ARM` near `RUN BLK` / 4 | the gain shrinks toward today's |
| A run left holding the card when the game moves on | a hang or a wrong block after a menu or a reset | every other GD call and every abort ends the run first (3.5); a timeout ends a waited run |
| The cold code relocation (5) breaks launch | the game does not start | the control still launches; the build step's host and link checks come first |

## 8. The speed estimate [estimate]

From `run_estimate.py` with the probes' loss rates, a 16.7 ms frame, the floor of 20 and the call cap
of 64. "Blocks per frame" is of the wire's 50.5.

| Loss rate | Blocks per frame | Restarts per frame | Processor per frame |
|---|---|---|---|
| one byte per 614 KB (probe 2, once running) | 47.7 | 0.33 | 2.05 ms |
| one per 121 KB (probe 2, every byte counted) | 46.6 | 0.49 | 2.03 ms |
| one per 30 KB | 43.1 | 1.04 | 1.97 ms |
| one per 10 KB | 35.6 | 2.19 | 1.82 ms |

Today about 20 blocks per frame with about 7 ms masked per waiting call. If the five-second
introductions are read-bound at today's rate, they should take about 2 seconds at 47 blocks per
frame. That figure assumes the reads in the introductions are plain reads (section 7).

## 9. Switches and build [code]

- `KUI_BG_RUN` (0 or 1, default 0) in `sci3.c` and `retail_async.c`. It requires SCI3's stream build
  and refuses the slice, revive and loan variants (`#error`). Under `KUI_RETAIL_CE` it does nothing.
- `Makefile.native-standalone-bgrun-test` includes the SCI3 stage 1 recipe and adds
  `-DKUI_BG_RUN=1` to the resident: `make -f Makefile.native-standalone-bgrun-test KUI_BG_RUN=1`.
  Its output goes to `build/native-standalone-bgrun-test/run-1`. It is a test recipe: no delivered
  recipe and no reader-inputs digest changes.
- The ZIP: the SCI3 stage 1 ZIP's layout, with `retail-native-standalone.kui` replaced, named
  `KUI-RunReader-DOA2-<date>-<time>CST-<hash>.zip` in America/Chicago time, for a manual copy.
- Gates before the ZIP: the link with the reader's own script, `tools/check_retail_stack.py` on the
  fitted link (at most 304 bytes), `tools/runtime_package.py verify`, the off build byte-identical to
  SCI3 stage 1, `tests/run_bgrun.sh`, `tests/bgrun_faults.py`.

## 10. The return page [code]

With the switch on, SCI3's third row (repairs, which SCI3 never counts) gives way to two rows:

| Row | Words | What they count |
|---|---|---|
| `SD DMA PIO CMD KEEP` | as today | DMA counts run blocks too |
| `SD OVR CRC TOK FOR` | as today | OVR: runs cut short by a lost byte, too; FOR: runs whose channel the game took |
| `RUN ARM SHORT BLK SKIP` | runs armed, runs with fewer than 4 blocks, blocks taken from runs, requests no run could serve | new |
| `RDR IRQ CALL WAIT` | blocks the interrupt delivered, blocks the calls delivered, calls that waited | new |

What a good launch looks like: `RUN BLK` a large share of `IRQ + CALL`; `RUN ARM` well below
`RUN BLK`; `RUN SHORT` small; `SD CRC` and `SD TOK` 0 or near it; `WAIT` lower than the control's.

## 11. The console test: five seconds of introductions

Run only once the build step has fitted the sketch and passed section 9's gates, and with the owner's
go-ahead. One launch on each reader, as the rules allow (two controls at most, one launch per game).

**Setup.** DOA2 from the SD card, stand-alone New reader, Background loading, Virtual VMU Off. The same
card, the same image, the same controller.

1. **Control:** `KUI-SCI3-Stage1-DOA2-20DEC2026-0825CST-2b6b9115bd54.zip` (today's SCI3 stage 1).
2. **Run reader:** the build step's ZIP.

**On each launch.**

1. Arcade mode, the same character both times, through three fights.
2. Before each fight, time the introduction: from the first frame of the stage to "Fight!", with a
   stopwatch or, better, a video of the screen (three numbers per reader).
3. Note any stutter, freeze or sound break during the fights themselves (none expected).
4. After the third fight, return to the menu and photograph the return page.

**What passes.**

- The introductions are clearly shorter on the run reader than on the control (the estimate says
  about 2 s against about 5 s), and the fights are as solid as on the control.
- The return page shows runs doing the work: `RUN BLK` most of the blocks, `SD CRC` and `SD TOK` 0.

**What to send back.** The three introduction times for each reader, the video if there is one, the
two return-page photos, and anything that looked wrong.

**What each outcome means.**

| Outcome | Meaning | Next |
|---|---|---|
| Faster, fights solid, counts as above | runs work in DOA2 | widen to other games |
| No faster, `RUN SKIP` high | DOA2's introduction reads are not plain reads | study what DOA2 reads there |
| No faster, `RUN SHORT` high | the wire is busier in the introductions than at the loads | longer runs are not possible there; look at the call cap |
| Any CRC or token errors | a run's bytes were spoiled | send the photo before anything else |
| A hang or a crash | the run held the card or the channel | stop; the photo if the page shows |

## 12. Steps and who should do them

| Step | Model and effort |
|---|---|
| Review this spec | the owner |
| Build: fit the sketch (5), the scheduler's host test (6.4), the gates (9), the ZIP | Opus 5.5, high effort |
| Packaging alone, if the build is already done | Opus 5.5, medium effort |
| The console test (11) | the owner |
