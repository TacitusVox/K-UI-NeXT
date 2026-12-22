<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Runs and the call rule for the CD music reader: design and size budget

22 December 2026 (CST). A study and a spec. **Nothing here is built for the console and nothing here has run
on one.** Base: the CD music line at `a6b0bf8f` (stage C1 of [cdda-sci3-port-spec.md](cdda-sci3-port-spec.md),
recorded in [cdda-sci3-c1-delivery.md](cdda-sci3-c1-delivery.md)), read together with the stand-alone
reader's run line (`9331d83e`, the tree of Main `550ebb5d`). Evidence: `docs/evidence/cdda-run-spec/`.

Tags: [console] seen on the owner's console; [code] read in the source named; [count] counted on a build or
a file; [host] a host check that ran; [estimate]; [design] a choice of this spec; [inference].

## 1. In short

**The space answer.** SCI3 freed 1,568 bytes in the low program (the New low resident: 15,868 bytes of code
with 0 free in the 15 delivered readers, 14,304 bytes with 1,568 free on SCI3) [count]. **This design uses
none of them.** With the run code compiled in, the low program is the same file as SCI3's, byte for byte, in
all 15 reader recipes [count]. The 1,568 bytes stay free, and the reader's lease (the memory it takes from
the game) does not grow [count].

The run code goes into two programs that already live inside the lease and had spare room:

| Where | Spare on SCI3 (C1) | Run code takes | Spare left |
|---|---|---|---|
| Low program (New low resident) | 1,568 | **0** | **1,568** |
| Low program (Legacy low resident) | 0 | 0 | 0 (unchanged file) |
| Music helper, front page | 1,860 | 1,492 | 368 |
| Music helper, main code | 320 | 64 | 256 |
| Music helper, data page | 32 | 0 | 32 |
| Worker, standard reader | 3,200 | 1,280 | 1,920 |
| Worker, tightest reader (J, Air Force Delta) | 1,696 | 1,312 | 384 |
| Lease taken from the game | | 0 | unchanged |

All figures [count] on trial builds of a size sketch, section 3. The module file grows by about 1.5 KiB on
the card (373,808 to 375,312 bytes in the standard recipe); that is card space, not game memory.

**Why not simply copy the stand-alone reader's runs.** That copy needs 1,728 bytes of the low program
against 1,568 free: 160 too many [count]. It would also spend every byte SCI3 freed. So the design keeps
the low program untouched and splits the work: the helper receives a run and sorts its blocks, the worker
holds the rules.

**What a run is here.** A plain read into main memory that the low reader serves today one 512-byte block
at a time is received up to 65,536 bytes at a stretch (127 blocks, about 42 ms on the wire), straight
into the part of the game's own buffer that the read has not reached yet, and sorted out from there at each
visit. Every block is still checked by its CRC16. The call rule of
[background-call-spec.md](background-call-spec.md) section 5 holds: no call of the game's waits for a run
in flight.

**What it does not change.** The read-ahead window, the music's use of the card ("data first"), the movie
path of the verified title, the Legacy low resident, the 15 delivered readers (they rebuild to their
delivered bytes with the new source in the tree [count]).

**What is not known.** Section 14 lists it. The three that matter most: SCI3 in the CD music reader (C1)
has not run on the console yet; on discs whose data track is stored raw the window is offered every read
first, so how many blocks runs would bring there is unmeasured; and the room of the tightest reader's
worker (384 bytes) leaves little for later fixes in that one reader.

## 2. Base, scope and rules

- **Scope.** The CD music reader (Toy suite mode 66 with the helper and the worker) on SCI3, recipe
  `Makefile.vmu-native-toy-suite-sci3-test KUI_SCI3=1`. One new switch, `KUI_CDDA_RUN`, default 0. With 0
  the build is C1's bytes.
- **Not in scope.** The stand-alone reader. The Legacy low resident. The window and its waits. Any delivered
  recipe. Tuning of the run rules (section 10 step 5 of the call spec).
- **Rules that bind the build** (AGENTS.md): do only what a step names; one behaviour per source commit;
  records and evidence in commits of their own; merge current Main before building a native reader and run
  `make test-game-vga`; accepted readers keep their delivered bytes, proven again whenever the reader-inputs
  hash moves; every SD block's CRC check stays; no title condition; builds on Opus at high effort.
- The rules of a run are the stand-alone reader's, which ran on the console on Dead or Alive 2, Star Wars
  Demolition and Vigilante 8: Second Offense [console,
  [bgcall-games-result.md](bgcall-games-result.md)]. This spec does not retune them.

## 3. The size budget [count]

Trial builds of the sketch in `docs/evidence/cdda-run-spec/sketch/` on a clean copy of `a6b0bf8f`, pinned
toolchain. The sketch exists to count bytes; where it and this spec differ, the spec wins.

### 3.1 The low program

| | Code bytes | Free | File |
|---|---|---|---|
| The 15 delivered readers (old driver) | 15,868 | 0 | per reader |
| C1 (SCI3, no runs) | 14,304 | 1,568 | `resident-sci.bin` `dd82afc4…e00a` |
| This design, switch on | 14,304 | 1,568 | `dd82afc4…e00a`, identical |
| Legacy low resident, all three | 15,124 | 0 | identical |

In each of the 15 recipes the New and the Legacy low resident are byte-identical with the switch off and
on (`sizes/hashes.txt`). With the switch off the whole module is C1:
`37159ab1a6d6b845d28e4d87016e270d25cf835afa20a4f772e906409fb3b50d`. With the sketch's source in the tree,
the 15 delivered readers rebuild by their own recipes to their delivered bytes
(`sizes/delivered-readers-rebuilt.txt` against `reader-builds-c3.txt`).

### 3.2 The helper (`native-ra-aux`)

| Part | C1 | Switch on | Change | Free after |
|---|---|---|---|---|
| Front page `.front` (4,096) | 2,236 | 3,728 | +1,492 | 368 |
| Main code `.text` | 22,444 | 22,512 | +68 | 256 below the stack (was 320) |
| Data page (`.context`, `.bss`) | ends `ac421fe0` | same | 0 | 32 |
| Private stack | 1,792 | 1,792 | 0 | section 3.5 |
| Fix-up table | 2,688 | 2,800 | +112 | (in the boot stage's file) |

The front page's new functions: `toy_run_next` 400, `kui_wire_run_arm` 272, `kui_wire_run_end` 268,
`toy_run_finish` 200, `toy_run_arm` 156, `kui_wire_run_stored` 92, `toy_run_call` 68, `toy_run_stop` 36:
1,492 (`sizes/functions.txt`). The main code's 68 bytes are the two calls in the delivery routine.

### 3.3 The worker, in every reader recipe

Each of the 15 recorded recipes, built on the SCI3 recipe with the switch off and on
(`sizes/room15.txt`, `scripts/build15run.sh`). Bytes free between the worker's data and its stack:

| Reader | Free today and on C1 | Free with runs | Used |
|---|---|---|---|
| std, V, M, V2, S | 3,200 | 1,920 | 1,280 |
| exp, F, I, L | 3,456 | 2,176 | 1,280 |
| H | 3,456 | 2,144 | 1,312 |
| G | 3,328 | 2,048 | 1,280 |
| cart | 2,976 | 1,696 | 1,280 |
| D | 2,688 | 1,408 | 1,280 |
| C | 2,656 | 1,344 | 1,312 |
| J (Air Force Delta) | 1,696 | 384 | 1,312 |

In the standard recipe: `.text` +1,196, `.bss` +64 (the run's state), padding the rest. The helper's room
is the same in every recipe (368 and 256), except `cart`, whose front page keeps 688 of 2,180.

### 3.4 Lease and file

- The lease does not change: the helper's and the worker's stacks stand where they stood
  (`sizes/sections.txt`), and the room used is spare room between code and stack.
- Module file: +1,504 bytes in the standard recipe (373,808 to 375,312), +1,504 to +1,568 in the others.
  In the standard recipe that is the worker's image +1,216, the helper's +64 and the two fix-up tables
  +112 each (the worker's: 7,208 to 7,320).

### 3.5 Stack

By a sketch of the extended stack-bound test (`scripts/stack_bound_sketch.py`, section 11):

- Deepest path of the helper's stack: 1,088 bytes (1,084 on C1): the dispatcher's frame grows from 176 to
  180. With the gate 1,144; 1,776 usable of 1,792: 1.55 times (rule: 1.5).
- The new paths are shorter: dispatcher 180, `toy_run_call` 20, then the player with its deepest call 664
  (its frame 60, the feed 12, the low reader's 352 and the deepest callback 240): 864.
- `tests/test_toy_wire_cached_stack.py … cached 0x700` and `tests/test_toy_cdda_page_layout.py`: PASS on
  both builds [host].

### 3.6 Budgets the build must meet

| Budget | Limit | Sketch |
|---|---|---|
| Low program, New and Legacy | 0 bytes: both files identical to C1's in every recipe | 0 |
| Helper front page | at most 1,536 | 1,492 |
| Helper main code | at most 96 | 64 |
| Helper data page and stack | 0 | 0 |
| Worker, standard recipe | at most 1,344 | 1,280 |
| Worker, reader J | at least 320 left free | 384 |
| Deepest stack path | at least 1.5 times in hand | 1.55 |

A budget that cannot be met stops the build: report the count and ask. Do not move code into the low
program to meet one.

## 4. What exists today

- **The low reader** (`src/loader/retail_async.c`, driver `src/experimental/sci3/sci3.c` in its CD music
  form) receives one block at a time. A block ends by overrun; the driver then deselects the card, resets
  the SCI and leaves its stream **paused**: card deselected in an open multi-block read, SCI in the fast
  setting [code: `finish`, `arrived`]. It starts the next block before it copies the one that arrived.
- **The floor.** A call that tops up (EXEC, CHECK) delivers until 20 blocks have come since the last
  top-up, waiting for each: up to 6.6 ms in one call (20 blocks of 330 µs) [code: `kui_retail_async_call`,
  `e.target`]. This wait is what the call rule removes for reads that get a run.
- **Every visit goes through the helper.** In this recipe the low reader's delivery is a visit to the
  helper (`kui_native_readahead_aux_dispatch`), which calls the low reader's own delivery back when nothing
  else serves the read. The visit returns 1; the low reader never delivers on its own behind an admitted
  visit [code: `deliver`, the dispatcher's `result=1u`].
- **The worker's player** (`src/loader/toy_cdda_player.c`) sees every admitted visit first [code].
- **The window** (`toy_movie_ahead`) is offered every cooked request on a data track that is stored raw
  (2,352-byte sectors, 16-byte header). It takes a request at its first visit, of any size, under its own
  rules, and serves it from the helper's own continuous stream [code: `suite_raw`, Tests 75 to 79].
  Requests on a cooked data track, raw requests, and whatever the window declines or gives up are the low
  reader's.
- **The music** takes the card only in a heartbeat visit and only while no read of the game's stands in
  any state; a read ends the music's use of the card at once ("data first") [code:
  `toy_cdda_aux_card.inc`].
- **Visits never overlap.** A hooked call runs with interrupts masked; the SCI's interrupt entry and the
  stream's timer are entered by the SDK with interrupts masked; the heartbeat runs masked [code:
  `retail_resident.S` `.Lirq_mask`, `kui_retail_sdk_sci_entry`; `toy_wire_ahead.inc`
  `kui_toy_wire_timer_callback`; `vmu_native_passive_hooks.S`, `or #0xf0` at each entry]. So the run's
  code needs no lock of its own.
- **The helper already knows how to take the paused card over** and give it back: the window's stream does
  it (`kui_wire_start`, `wire_start_dma`, `kui_wire_stop`, `wire_capture`, `wire_handoff` in
  `src/loader/toy_wire_stream.c`), on the console in the delivered readers [console, with the old driver].

## 5. The design on one page [design]

- **The low program is not changed.** It sees a run as it sees the window's stream: a reception that is
  not its own (stream state DMA) and that leaves the card's place unknown behind it (state LOST, so its next
  fetch stops the card and starts it again).
- **The helper receives.** Three raw card steps beside the window's in `toy_wire_stream.c` (arm, how much
  is stored, end), and a receiver over them (`toy_cdda_run_aux.inc`: arm, next block, stop). All of it in
  the helper's front page. This is the part `kui_sci_run_start`, `kui_sci_run_next` and `kui_sci_run_stop`
  play in the stand-alone reader.
- **The worker rules.** `toy_cdda_run.inc`, compiled into the player: which read gets a run, when it is
  armed, the harvest, the call rule, the rate rule, the guard that ends a run with its read, the counters.
  This is the part `run_plain`, `run_take` and `run_end` play in the stand-alone reader.
- **How they meet.** A delivery visit makes at most two extra calls of the player, each with a small
  structure on the helper's stack that carries the visit's wait and the three receiver functions:
  - `HARVEST`, before anything else of the visit may want the card;
  - `BEGIN`, where the visit would hand the read to the low reader's own delivery.
  The worker keeps a copy of the three functions only while a run is held, for the guard. This changes one
  sentence of the player's contract: until now it called nothing of the helper's.
- **A run starts by take-over** from the low reader's paused stream, with no card command of its own. If
  the stream is not paused in front of the read's next block, the low reader fetches one block as today
  (stopping and starting the card where needed) and the next visit takes over behind it. This is the one
  place the design is not the stand-alone reader's, which starts the card inside the run: here a single
  block stands between two runs of one read, and the region needs 1,024 bytes of slack where the
  stand-alone's needs 4,096 for the card's wait.

## 6. The helper's part: a run's reception [design]

### 6.1 The three card steps (`toy_wire_stream.c`, behind the switch, front page)

Each is a copy of a sequence the window's stream already runs; the host test of 11.1 holds them to it.

- **`kui_wire_run_arm(to, bytes, sptr, saved)`**. Refuses, touching nothing, unless: SCR is 0x30, SMR 0x80,
  BRR 0, no RDRF and no error flag, the card deselected, the module running, channel 1 idle
  (`CHCR1 & 7 == 0`), `DMAOR & 7 == 1`, and the saved SPTR without its two output-enable bits. Then: the
  channel's four registers saved for their owner into `saved`; card selected; SPTR 0x83 and read back
  (on a mismatch: deselect, restore, refuse; nothing was clocked); SCR 0; SCMR with SDIR (most significant
  bit first); CHCR1 0, SAR1 the receive register, DAR1 `to`, TCR1 `bytes`, CHCR1 the receive setting; SCR
  0x50. `saved` is the low stream's own array, free while no block of its own arrives.
- **`kui_wire_run_stored(to, bytes, &running)`**. One uncached read of `to` as a fence, then: bytes stored
  (`DAR1 - to`), or NONE when the channel is no longer this reception's (`SAR1` or the range differ);
  `running` when the channel is enabled, not at its end, no overrun and `DMAOR` sound.
- **`kui_wire_run_end(w, to, bytes, sptr, saved, &left)`**. If the channel is ours, clear its enable. Wait
  for the overrun, at most 4,096 looks (two byte times, 1.28 µs, are needed): the reception stops on a
  whole byte. SCR 0; the fence; if ours, clear enable and interrupt bits, read the count, require
  `DAR1 == to + bytes - count`, then CHCR1 0. Read and clear the receive flags. Hand the SCI back with
  the window's own `wire_handoff` (deselect, module reset after an overrun, SCR 0x30, SMR 0x80, BRR 0,
  SPTR restored). Result: 1 ours, with `left` bytes of the count not stored, and the saved registers
  written back; 0 the channel had become someone else's and is left alone; -1 the hand-back failed.
  `wire_handoff` reads two bytes of the window's stream record (`asked`, `sptr`); the step writes them
  first. The record is not in use then (6.4) and the window's next start clears it.

### 6.2 The receiver (`toy_cdda_run_aux.inc`)

State of one reception, kept in the worker's run state and handed in at every call:
`base, have, parsed, lba` (32 bits each), `lines` (16), `state, bad, still` (8 each). States: idle, live,
ended.

- **arm(run, region, base, bytes, lba)**. Returns 0, touching nothing, unless the run is idle and the low
  stream is paused with `position == lba`. Purges every cache line of the region (`ocbp`). Calls the card
  step; on its refusal returns -1. Then: stream state DMA, `arrived` 0; the run filled in and live;
  returns 1. From here the low reader's interrupt route treats the SCI's interrupt as the reception's,
  exactly as for one of its own blocks.
- **next(run, region, &lba, &result)**. While live: read what is stored; not running means the reception
  has ended by itself and is finished (6.3); otherwise only whole lines below the channel's address less
  one line count as there (the cache rule of the run spec, 3.2). The same count at 256 looks in a row ends
  the reception as one that stopped without saying so. Then sort: skip 0xFF bytes; the next byte must be
  the token 0xFE, else the run is bad (`token_errors`); a block needs 515 bytes; CRC16 over its 512 by the
  table-less form, else bad (`crc_errors`). A good block: its address, its card block number, `blocks`
  counted. No block: PENDING while live, CRC when bad, OVERRUN when ended with nothing whole left.
- **stop(run, region)**. Finishes a live reception; the run is idle; unsorted bytes are dropped.

### 6.3 The end of a reception

`toy_run_finish`: the card step of 6.1. Ours: `have` is what was stored; an end by itself short of its
count is counted in `overruns`. Not ours: the run is bad, nothing past what was sorted is trusted;
`foreign` counted, or on a failed hand-back the port's fault latched, as `toy_cdda_halt` latches it. In
every case the low stream is left LOST with `ready`, `kept` and `arrived` cleared.

### 6.4 Invariants the build must keep, each with its host check

1. **The low reader's stream is never entered while a run is live.** No `poll`, `stop`, `fetch`, `take` or
   delivery of the low reader between a successful arm and the end of that reception. Checked paths
   [code]: a delivery visit meets `HARVEST` before the window, the movie path and the low delivery; the
   music's card work needs no read standing; `toy_ahead_plain`, the idle-window visit and the loan need
   no read active, and the guard (7.2) ends the run first in each of those visits; quiesce and reset end
   it by event; the visit after an abort clears a window only where one is open, and none is while a run
   is held.
2. **A run never outlives its read.** 7.2.
3. **Raw bytes are read through the cache only when whole.** The region is purged before the channel is
   armed; while it runs only whole lines below its address less one are read; after its end all of it.
4. **Output never meets raw bytes that are still to be read.** 7.5.
5. **The window's stream record is idle at a run's end.** A run is armed only when the window declined the
   request at this visit, and no window opens while a run is held (`HARVEST` returns first; the window
   opens only at a request's first visit).

## 7. The worker's part: the rules [design]

Constants, the stand-alone reader's: `RUN_MIN` 4,096, `RUN_MAX` 65,536, 64 blocks a visit, short below 4
blocks, back-off 64 card blocks, wire block 516, slack 1,024, 8 retries.

State (64 bytes of the worker's `.bss`): four counters (armed, short, blocks, bad ends); the receiver's
three functions; the reception; `resume` (no run before this card block); `token` (the read the run and
the rate rule belong to); `taken` (blocks this run brought, up to 4); `short_once`.

### 7.1 A plain read

All of: the engine active and not failed; the request pending with the engine's token; DMA or PIO read;
destination in main memory (`destination >> 24 == 0x8c`); the verified title's staging not active; no
loan; the port acquired and without fault. The destination's whole range was checked when the request was
accepted [code: `src/core/retail_gd.c`, `KUI_RETAIL_MAP_VALIDATE`]; a run's region is part of it.

### 7.2 The guard

At every admitted visit, before anything else, except the stream's timer visit (which reads no request
state, with a run as without one) and the two run calls: a held run is ended if the visit quiesces or
resets the reader, or the read is no longer plain, or its token is not the run's. The low reader visits
after an abort, an initialisation and a reset [code: `kui_retail_async_after`], so the game has its buffer
back before the call that ended the read returns.

### 7.3 `HARVEST`: a delivery visit with a run held

Blocks in their order into the read, through the low reader's own feed (so the output path, its checks and
its counters are today's):

- 64 blocks fed: the visit is done.
- No block yet and the run still goes: **the visit is done, whatever it was asked to wait for.** This is
  the call rule.
- A block that is not the cursor's next block, a bad block, or nothing whole left: the run is over.
- After a block: the read ended or failed: the run is over and the visit is done. The cursor's next card
  block is not the run's next (the file goes on elsewhere on the card): the run is over.
- When the run is over the visit goes on as one without a run, with the blocks fed taken off its wait. A
  run that ended on a bad block is counted; the low reader reads that block again as a single block and
  counts its own retries, as the stand-alone reader does [code: `run_take`].

Each fed block: retries cleared, `since` and the call or interrupt block counter advanced, as the low
delivery does.

### 7.4 `BEGIN`: a delivery visit with no run held

Reached only where the visit would call the low reader's delivery, and only outside the verified title's
movie files. In order:

1. Not plain, or a run is held: the low reader delivers as today.
2. A new token resets the rate rule. Before `resume`, or no region of at least `RUN_MIN` (7.5): the low
   reader delivers as today, with today's wait. This is every read's tail (its last 9 blocks or so) and
   every read of fewer than 3 sectors.
3. From here the visit waits for nothing (`wait` 0).
4. A block of the low reader's own in flight: polled. Still coming: the visit is done. Failed: step 7.
5. The read's next block has arrived (`arrived == block + 1`, the low reader's own test): taken and fed
   without starting the block behind it. A bad block: step 7. The read ended or failed: done. A block
   that is not there after all is no failure: on to step 6.
6. The region again (the output moved). None any more: the low reader delivers. Otherwise arm. Armed:
   done. Not paused in front of the read's block: the low reader delivers with wait 0, which starts the
   card there; a later visit arms. Refused by the bus or the channel: no run for 64 card blocks, and the
   low reader delivers.
7. A failure counts as one of the read's retries exactly as the low delivery counts it (more than 8, or a
   reset, fails the read), no run for 64 card blocks, and the low reader goes on.

### 7.5 The region, and why output never meets unread raw bytes

`from` is the address the read's next output byte goes to (sectors done, plus the bytes of the sector in
hand past its header). The region is `[base, end)` with `base = from + 512` rounded up to a line (32
bytes) and `end` the lesser of the destination's end and `from + run * 516 + 1,024`, rounded down to a
line, where `run` is the cursor's count of card blocks the extent still has for the read. Less than
`RUN_MIN`: no run. More than `RUN_MAX`: `RUN_MAX`.

Block k of a run (from 0) has its token at `T >= base + 515k`. Its output ends at or below
`from + 512(k+1) <= base + 512k`, a line boundary, and its source begins at `T + 1`, above that boundary.
So output and unread raw bytes never overlap and never share a cache line; raw bytes in a line that output
reaches were consumed before. The output path purges each line it writes and writes through the uncached
alias [code: `map_guest`, `src/loader/retail_resident.c`], so no stale line is left for the game. A read's
last block is never a run's (its raw bytes would end above the destination), so the low reader ends every
read, with its own account of the end.

### 7.6 The rate rule

At a run's end: fewer than 4 blocks taken is a short run. Two short runs in a row, in one read, put
`resume` 64 card blocks ahead. Any run of 4 or more clears the count.

## 8. Every interaction, checked against the code [code]

| With | What happens |
|---|---|
| The window | Asked first at every visit without a run held. It opens only at a request's first visit, so never over a run. While it serves, `BEGIN` is not reached. |
| The music | Unchanged. It takes the card only with no read standing; a read ends it in the first delivery visit ("data first"), which leaves the low stream LOST; the low reader fetches one block and the next visit arms. The guard runs before the heartbeat's card work. |
| Movie files of the verified title | No runs (`variant` set, or staging active). |
| VMU loan, session, quiesce, reset | The loan begins only with no read standing; its quiesce visit and the session's reset visit end a held run by event before the low stream is asked. |
| Abort, INIT, RESET of the disc service | The low reader visits the helper before it returns; the guard ends the run. |
| A failed read | The run is ended in the visit that sees it. |
| The SCI interrupt | Routed as for a block: taken only while the stream state is DMA; passed on while a hooked call is active. A run's end raises it once; that visit sorts up to 64 blocks, and the low reader then starts the card for the next block. |
| No interrupt route yet | The run ends by itself and waits; the next call finishes and sorts it. |
| Someone takes channel 1 | Arm refuses a busy channel. A channel changed under a run is left alone, the run is bad, `foreign` counted. Blocks already checked stay good. |
| An SCI that ignores SDIR | Every run fails at its first token (bytes arrive bit-reversed), the rate rule backs off, single blocks carry the read. Slow, never wrong data. The owner's console honours SDIR [console: the window's stream and the stand-alone runs]. |
| Exit and fault pages | As a block in flight today: the test build's pages end in power off. |
| The Legacy low resident | Never visits the helper: it has no operations table [count: `nm`]. No run can arm under it. |
| Heap restart, driver restart | Neither moves the helper or the worker; the receiver's functions are copied at each arm and used only while that run is held. |

## 9. The report row [design]

One row on the report's wire page behind the `D N T SEEK` row: `RUN ARM SHORT BLK BAD`, the worker's four
counters (runs armed, short runs, blocks from runs, runs ended by a bad block). The driver's existing
counters take the rest (`blocks`, `crc_errors`, `token_errors`, `overruns`, `foreign`). The report holds two
sectors and writes a row only if it fits: the build must show that every row written today is still
written (11.6). If one is not, stop and ask.

## 10. Options counted and set aside [count]

| Option | Needs | Against | Result |
|---|---|---|---|
| The stand-alone reader's runs copied into the low program | 1,728 low | 1,568 free | 160 over, and SCI3's gain spent |
| All of it in the helper | 2,632 front page | 1,860 free | 772 over |
| Split, sorting in the worker | 1,920 worker, 752 front | J's worker has 1,696 | 224 over in reader J |
| **Split, sorting in the helper (this spec)** | 1,492 front, 64 main, 1,280 to 1,312 worker, 0 low | | fits all 15 |
| The card steps in the low program through new operations | low bytes | | not counted: spends the gain |
| State in the arena or the window's ring | | | set aside: staging overwrites the arena; the ring loses a byte a segment |
| A larger helper | | | set aside: grows the lease |

## 11. Host checks the build adds, and its gates

1. **The three card steps** in `toy_wire_stream.c`'s host test, against its register model: every refusal
   of arm by a precondition leaves every register as found, and the refusal at the SPTR read-back leaves
   the card deselected, SPTR restored and nothing clocked; the write order of arm; stored and running in
   each channel
   state; end on a live reception (whole byte), on one that ended itself, on a foreign channel, on a failed
   hand-back; the saved registers written back only when ours.
2. **The receiver** in the helper's host test: line rule, the 256 looks, token and CRC faults, order and
   numbering, sorting after the end, the stream's fields after a finish, the fault latch.
3. **The rules** with a mock receiver and mock low operations: 7.1 to 7.6 case by case; the call rule (a
   pending run returns at once for any wait); invariant 6.4.1 as an assertion in the mocks; the region as
   a property over many cursors: `base >= from + 512`, `end` inside the destination, whole lines, and for
   every block the line boundary of 7.5.
4. **The dispatcher's order:** `HARVEST` before the window; `BEGIN` only where the low delivery was next
   and outside the movie files; the visit returns 1.
5. **The stack-bound test extended** (`tests/test_toy_cdda_stack_bound.py` refuses the build today: "the
   player makes an indirect call"). Charge the player where the helper calls it; charge the player's own
   indirect calls with the low reader's 352 plus the deepest callback, or the receiver's depth, whichever
   is more. Expected: deepest 1,088, player 664, receiver 88, 1.55 times.
6. **The report:** every row of today's report still written with the new row.
7. **Gates.** Switch off: the module is C1's `37159ab1…`. Switch on: both low residents identical to the
   switch-off build in all 15 recipes. The 15 delivered readers rebuild to `reader-builds-c3.txt` (the
   reader-inputs hash moves). The budgets of 3.6. `make test-game-vga`. The existing CD music host tests.

Two checks say nothing here and are not gates: `toy-wire-linked-check` and `test-toy-cdda-page-relocate`
fail on C1's own recipe before any change [host].

## 12. Commits, switch and recipe

Base: the CD music line with current Main merged first. One behaviour each, tests with their change:

- **A.** `toy_wire_stream.c`, `.h`: the three card steps behind `KUI_TOY_CDDA_RUN`, with 11.1.
- **B.** `include/kui/native_readahead.h` (the two events, the reception, the port), `toy_cdda_run_aux.inc`
  and its include in `native_readahead_aux.c`: the receiver, with 11.2. Nothing calls it yet.
- **C.** `toy_cdda_run.inc`, `toy_cdda_player.c`, the two calls in the delivery routine, the recipe's
  `KUI_CDDA_RUN` (the helper's two objects, the player's and the worker's report object): the behaviour,
  with 11.3 to 11.5.
- **D.** The report row, with 11.6.
- **E.** The reader-inputs pin and its proof.
- **F.** Records and evidence.

Not in this build: any change to `sci3.c`, `retail_async.c` or `retail_resident.*`; any change to the
constants of section 7; a delivered recipe; a measurement beyond section 13.

## 13. The console stages [design]

- **Before runs:** C1 itself must pass on the console (its own stage, already packaged). A run build is
  tested only after that.
- **One round.** Controls, at most two: the delivered reader `78b9fec622e6` and C1 (switch off). Test:
  the run build. One launch per game and module; manual-copy ZIP with its test list.
- **Games:** the owner's choice among settled CD music titles. At least one should show `RUN ARM` above
  zero, or the round says nothing about runs: a title with a cooked data track does so for every plain
  read of 3 sectors or more.
- **Pass:** play and music as with the controls; no fault page; `BAD`, CRC, token and foreign counts
  explained or zero; `RUN ARM` and `BLK` above zero on at least one title.
- **Stop rules:** any wrong data, any fault page, music worse than C1's: stop, record, ask before a
  diagnosis.
- This reader's report has no row for the longest call. Whether the game feels smoother is the owner's
  eye in this round; a timing row is a step of its own.

## 14. What is not measured, and the exposures

- **C1 has not run on the console.** Everything here stands on it.
- **How much runs bring per title.** On a data track stored raw the window takes each request first; runs
  bring what it leaves. On a cooked data track runs bring every plain read of 3 sectors or more, all but
  its first block where the card has to be started and its last 9 blocks or so. No count exists for
  either in a CD music game.
- **Speed.** The wire is the limit with or without runs. What changes is the call: today up to 6.6 ms a
  topping call [code]; with a run held, the time to sort what arrived, at most 64 blocks (about 2.7 ms by
  the stand-alone reader's figures) [estimate]. Not measured on this reader.
- **A run's end in the interrupt:** up to 64 blocks sorted and then the card started again inside one
  interrupt visit, masked. The stand-alone reader does the same [console there]. Its length on this
  reader is not measured.
- **More than 64 unsorted blocks at a run's end** wait for the game's next call.
- **Between runs** the card is stopped and started once (the stand-alone counted 2,343 to 2,914 starts a
  session [console]).
- **A game that reads its buffer above the data delivered so far** sees raw card bytes there during the
  read. On a disc drive it would see old contents. The stand-alone reader has the same property.
- **Reader J's worker keeps 384 bytes.** Later worker fixes for Air Force Delta have that much room.
- **A guard fault of the helper while a run is live** (helper not initialised, wrong region): an existing
  class, not made safe here.
- **The Legacy low resident and the other 14 recipes** were built for size only.
- Host tests of section 11 do not exist yet; the sketch was compiled and linked, not executed.

## 15. Steps and who should do them

| Step | Model, effort |
|---|---|
| Review this spec | the owner |
| C1 on the console (already packaged) | the owner |
| Build commits A to F, host checks, gates, the ZIP and its test list | Opus, high |
| The console round of section 13 | the owner |
| Reading the pages | Opus, medium; high if a count is off |
| A diagnosis, only if a stop rule fires | ask the owner first (the owner's rule for studies: Fable, max) |

Ultracode off for every step.

Evidence beside this spec, `docs/evidence/cdda-run-spec/`: the size sketch (`sketch/`), the counts
(`sizes/`), the scripts that made them (`scripts/`), the two misfits' linker lines (`options.txt`), and a
README with the steps to repeat them.
