<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament round 2: delivery (CD music reader only)

Status: **delivered 6 December 2026, 23:06 CST. On the console 7 December
2026: the level change into a match worked (`HEAP RESTARTS 1`); the match ran
very slowly and the reader's free check then stopped it (0x30).** See
[Console result](#console-result). Round 3, the cheap free check:
[cdda-unreal-round-3.md](cdda-unreal-round-3.md), delivered as `1d6ac3d0ead4`
([delivery](cdda-unreal-round-3-delivery.md)).
Spec: [cdda-unreal-round-2.md](cdda-unreal-round-2.md).
Evidence: `docs/evidence/cdda-unreal-round-2/`.

The owner, 7 December 2026, at the room gate: "Go with option 1" (take 768
bytes from the worker's 3 KiB stack under this switch only, after measuring
the deepest path again).

## What changed

- **`859afe7b` (code):** `TOY_HEAP_RESTART=1` in the CD music reader's recipe
  (it needs `TOY_TOP_STACK=1`). For the two reviewed UT images only (PAL
  `1ST_READ.BIN` and US `UTDC.BIN`, by size and SHA-256):
  - the stage checks the words the handler relies on (phase 9, 0x57), finds
    the handler behind the trace table (0x58), fills its block before arming,
    and points the second initializer slot at it after the patches (0x59);
  - the worker's handler runs the game's own initializer, allocate and
    release, with a check before the replay and after each call (0x31,
    0x33 to 0x36), so the lease ends where the first install left it;
  - the release check takes one exception, the initializer's free of the
    whole pool, while armed (0x32);
  - the slot is a hook witness; the RETURN page gains `HEAP RESTARTS`;
  - the worker's stack is 0x900 under this switch only.

  The tests are `tests/test_native_heap_restart.py` and its harness
  `tests/native_heap_restart/harness.c`.
- **The reader-inputs record:** the reader-inputs hash, in its own commit.
- **Not changed:** K-UI (`f6210a1bc96f` stays), every other module, every
  other recipe, menus, start-up, branding and the updater. Manual copy only;
  no updater catalog entry.

## Delivered

`KUI-CD-Music-Unreal-Restart-06DEC2026-2306-CST-859afe7b367c.zip`: 427,435
bytes, SHA-256
`4bb9722b4024cf28bcab4f108b70d86c8507bedf6b39c720e98572a6603e15bc`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `859afe7b367c` | 359,832 | `b73f7dd9…52f8ad87` | `A2C19641` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `0cdf4e4cd875` | 357,456 | `a0033864…a8788259` | `138CFB0F` |

- `CONTROL/` is the stack fix's delivered file
  (`docs/evidence/cdda-unreal-stack/`), checked against its recorded hash.
  It has the same file name as the new reader; the README says so.
- The new reader's bytes are also in
  `docs/evidence/cdda-unreal-round-2/retail-native-cdda-859afe7b367c.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 431ea8de` passes
  (the installed `f6210a1bc96f` has UT's K-UI change). The README asks the
  owner to confirm the Diagnostics first line before the first launch.

## Room

| What | Value |
|---|---|
| Worker data end | `AC1106C0` |
| Worker stack | `AC110700..AC111000` (0x900, 2,304 bytes); 64 bytes left between them |
| Deepest worker stack path (`stack.txt`) | 1,660 bytes (`split_submit`), the same as the control; an indirect call counts as the deepest non-entry callback. The new entries: release check 772, step 696 |
| Stage end | `8CED4148`, below K-UI's fixed stage window end `8CF00000` (A2) |
| Hook witnesses | At most 30 of 32 for UT: submit ≤ 4, release 3 and initializer 3 (both word-aligned), two slots, exits ≤ 4 × 4, the coherence word, the restart slot. A bound, not UT's exact count |

## Checked on the computer

| Check | Result |
|---|---|
| Readers, byte for byte (`readers.txt`) | In clean worktrees before (`81e1248d`) and after (`859afe7b`): the CD music recipe with `TOY_TOP_STACK=1` and without the new switch gives `0cdf4e4cd875`'s delivered bytes in both. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same before and after. So are all 24 Windows CE recipes (`ce.txt`) |
| Host and linked model (`test_native_heap_restart.py`, on the clean build) | Both programs. UT's own code runs in one SH model: the second-start function, the initializer, allocate and release. With it run the linked handler and release hook, copied from the built worker with their literals moved. The production C covers the bottom transaction, the stage's bind and install, the lifetime plan, and the worker's step and release checks. Six heap starts (the first install, then five level changes); between them five allocation patterns, up to filling the pool. All of it at game IMASK 0 and 15. After each level change: the cells, the sentinel, the cursor and both headers equal the first install's, word for word; the lease's payload is unchanged byte for byte, and no write touches it; R8 to R14, GBR, MACH, MACL and SR are restored; the count rises by one |
| Mutations (same test) | 0x31 for a wrong R4, R5, SP or PR, the worker not armed or in error, the stack check failing, the slot holding another alias, a changed lease header, dispatch table or dispatch cell, and a free block inside the lease. 0x32 for another armed payload, a changed dispatch table after the call check, a wrong R4 or PR at the release. 0x33 to 0x36 for a moved cursor, a wrong placeholder, a wrong payload, or changed headers. The stage: 0x57 for each RAM word of 5.2, each window word, the startup slot and an arena; 0x58 for each descriptor word and a misaligned table; 0x59 for a lost publish |
| Negative controls (run by hand, not committed) | Each makes the test fail: step 6 answering the wrong block; no exception (gives the console's 0x30 stop on the payload); the handler's `mov.l @r15+,r9` replaced by a nop |
| The reader's table | Equals K-UI's reviewed rows; the return addresses equal `call_discover`'s on both programs |
| Every other program (`rows.txt`) | Of 993 `.BIN` files (the 426-program corpus and `UTDC.BIN`), only PAL UT's `1ST_READ.BIN` and `UTDC.BIN` choose a row |
| Objects (`objects.txt`) | 90 identical, 31 differ. In allocated sections only the stage object, the worker object, the hook objects, the blobs that carry them and the build-ID text differ |
| Existing reader tests on the new module | `test_native_top_stack.py` (against the recipe without `TOY_TOP_STACK`, which rebuilds `b3fd7835b486`'s delivered bytes), `test_stage_hook_putback.py` on the new reader and the control, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga` (64 profiles): pass |
| CD music routes with the new module | 94 cases on FAT32 and exFAT, as before |
| K-UI's view of the module (`xrl`) | Publishes `0x3f`; allowed as the combined reader |
| Reader-inputs record | `tests/test_stage_distribution.py` (7) and `tests/test_nightly.py` (19) pass |

## On the console (asked for in the README)

PAL UT, Background loading New, CD music On, Virtual VMU Off:
- a match starts and plays, with no reader page;
- three or more level changes;
- after them, the RETURN page with `HEAP RESTARTS` equal to the count.

No change: POD SpeedZone with CD music On, and one other CD music game.

## Console result

The owner, 7 December 2026, with one photo of the reader's RETURN page (PAL
UT, Background loading New, CD music On, reader `859afe7b367c`): "It worked
but it also didn't. Music was running in the main menu and a match, but the
match was INCREDIBLY slow. It then crashed. With CD music off it is not slow.
It might not be completely lag free but it is playable with music off."

No Diagnostics photo was sent; the K-UI is taken to be `f6210a1bc96f`. Only
one level change was made, so POD SpeedZone and the other CD music game were
not reached. No timings were asked for.

### The page [page, code]

| Field | Value | Meaning |
|---|---|---|
| BUILD | `859AFE7B367C` | The delivered reader |
| FAULT CODE | `00000030` | The free check refused a free (`kui_vmu_native_readonly_release_check`). Not the handler (0x31, 0x33 to 0x36), not its exception (0x32), not the stage (phase 9) |
| AT, VALUE | `8C733E40` | The freed payload, which the check writes before it tests anything. It is 3.8 MiB above the lease's end (`8C35A780`): not a free of the lease |
| EXPECT | `8C313780` | The lease's payload, written by the same check |
| RESULT | `00000000` | No runtime check ran |
| HEAP RESTARTS | `00000001` | The handler carried the game through one level change, the menu to the match. **Round 2's change worked on the console for that change** |
| FRAME, PR, SR | `8CFFFB94`, `8C01D442`, `600000F1` | Written by the maple completion hook, not by the free: the last controller poll before the stop. PR returns from UT's call at `8C01D43E` [program]; the frame is on UT's stack at the top of RAM; SR has IMASK 15 |
| COPY PR, SR | `0`, `0` | The completion copy is written only on a path this route (Virtual VMU Off) does not take |

So: one level change worked, the match played with CD music, and then a
free in the match was refused. The menu was not reported slow.

### Which part refused [code, inference]

The check writes AT, VALUE and EXPECT first. It then tests a chain of
conditions, and any of them stops with 0x30 without writing more, so the
page cannot tell them apart. In order:

1. the worker armed, IMASK 15, and the worker's stack: its bounds and 16
   guard words (`stack_valid`);
2. the release hook's resume word;
3. the hook witnesses, up to 30 for UT (`installed_hooks_valid`);
4. the lifetime plan's eight identity words;
5. the freed block: its alias and alignment, inside the pool, a nonzero
   header that fits, and wholly outside the lease and the protected SDK
   spans;
6. a walk of the whole free list from the sentinel, on every free. Every
   block must be in address order, inside the pool, outside the lease and
   not overlapping the freed block, and the cursor must be on the list.
   **The walk stops at 1,024 blocks** (`KUI_VMU_NATIVE_HEAP_FREE_LIMIT`): a
   list of 1,024 blocks or more fails (corrected 7 December, with round 3's
   spec; it first said "a longer list").

Ranked [inference]:
- **Most likely: UT's free list reached 1,024 blocks** (6). This also fits
  the slowness (below): the same walk runs on every free, and it costs more
  as the list grows, until the limit stops the game.
- **Possible: a malformed free by the game** (5 or 6), such as a block freed
  twice or a header that does not fit. With CD music Off nothing checks UT's
  frees, so such a free would pass unseen there.
- **Unlikely: a hook or the stack guard changed** (1, 3). The deepest
  measured stack path is 1,660 of 2,304 bytes, 580 bytes above the guard
  words. The music played in the match, so the maple hooks were in place.
- **Not the lease starving the pool**
  ([lease-starves-pool.md](lease-starves-pool.md)). That case shows no reader
  page, and has a pool under 4 MiB; UT's is 12.8 MiB.

The walk and its limit are not new in round 2. Every reader that keeps a
worker beside the game checks each free this way. Round 2 let UT reach a
match, where they show.

### Why the match is slow [code, record, estimate]

Only the CD music route checks UT's frees. With CD music Off, K-UI starts the
standalone New reader, which takes no lease
([cdda-unreal-diagnosis.md](cdda-unreal-diagnosis.md)). With CD music On,
every free UT makes first runs the whole check above, with interrupts
masked. In the linked worker (`build/r2new/native-worker.elf`; check
`8C1039D0`, walk loop `8C103B3E`..`8C103BE2`):

- **A fixed part: about 230 uncached reads per free.**
  - The worker's data is linked at `AC10…`, the uncached alias; its stack
    (`8C111000`) and code are cached.
  - Each hook witness costs six uncached reads: the count, the witness's
    address, mask and value, the hooked word through `A…`, and the config
    word that `normalize_heap_dispatch_if_routing` (`8C101534`) reads.
  - Each identity word costs three, and the plan's scalars and the state add
    about twenty more.
- **A part for each block on the free list, for the whole list on every
  free.** Each block costs a cache miss on its header, about 90
  instructions, and two calls to `normalize_heap_dispatch_if_routing`, each
  with one uncached read.
- **Together** [estimate: 15 to 30 CPU cycles per uncached read, not
  measured on this console]:
  - about 20 to 40 µs per free;
  - plus about 0.5 to 1 µs per block on the list;
  - so about 0.6 to 1 ms per free once the list nears 1,024 blocks.
- **UT's own release** walks part of the same list, with cached reads and a
  few instructions per block.

**Not measured:** how many frees UT makes in a frame, and how long its list
grows. As an illustration only: 200 frees a frame with 500 blocks on the list
would add about 60 to 100 ms to every frame.

The other costs that come only with CD music On are smaller:
- **The music's feed.** In Mr. Driller (Test 88) it took about 1.27 ms per
  heartbeat at about 60 heartbeats a second: 6 to 8% of the CPU [record].
  It skips a heartbeat while a G2 DMA channel is busy, and bounds each
  stretch of bus work to 3 ms [code], so it never waits on UT.
- **The maple polls.** They check the hooks and the eight identity words,
  once per poll [code].

**A known case may share it.** Nasubi no Heya ran at about 5 frames a second
and then locked up (Test 104, [accepted-progress.md](accepted-progress.md)).
It did so on the CD music reader and on Test 90's `43d9c8be4c02` alike, both
builds of the same worker with this free check [record]. Not diagnosed; it
stays parked.

### Next (not started; the owner decides)

The owner chose option 1: "Option 1 please". Its spec, not built:
[cdda-unreal-round-3.md](cdda-unreal-round-3.md).

1. **A cheap free check (recommended).**
   - **What it keeps:** what protects the lease, at a fixed cost. The freed
     block must lie wholly above the lease, inside the pool, aligned, with a
     header that fits, and outside the protected spans; the lease header's
     units must be unchanged.
   - **What it drops, per free:** the free-list walk and the hook scan. The
     maple polls still check the hooks.
   - **Why that is enough:**
     - the lease is the pool's lowest block;
     - UT's allocator only splits or removes free blocks;
     - its release links the freed block and joins blocks that touch;
     - the reader takes every heap start (the initializer's patch and the
       handler).

     So no free above the lease can put the lease on the free list.
   - **Codes:** each refusal gets its own code, so a stop would name its
     condition.
   - **Room:** the walk is inlined in the check, so dropping it gives back
     worker room.
   - **Expected** [inference]: the match at the CD music Off speed, less the
     music's few per cent, and no stop unless the game frees a malformed
     block.
   - **Scope:** under `TOY_HEAP_RESTART`, for UT's two rows only. That is
     one behaviour change, measured on the game that shows it. AGENTS.md
     asks for performance mechanisms in every launch family. So once UT
     confirms it, the same check for every CD music game would follow as its
     own round, with the three-game set. The New reader stays as it is while
     its console baseline is pending.
   - **Cost:** a short spec, then a build round smaller than round 2's.
2. **A diagnostic run first.**
   - **What it does:** the same reader, with a code for each condition, the
     longest walk, the frees per second and the time spent in the check.
   - **For:** it answers the cause and changes no behaviour.
   - **Against:** it costs a build and a console run, and fixes nothing.
     Option 1's result answers the same question.
3. **A cheaper walk, kept.**
   - **What it does:** reads the config word once instead of for each
     block, and raises the 1,024 limit.
   - **Expected:** perhaps two or three times faster, but the cost still
     grows with the list, and the limit moves rather than goes. Not
     recommended.

Until then, UT plays with CD music Off.

## Not established

- **The stage's checks as linked.** They were run from source on the host
  (the harness compiles the same `.inc`), not as the linked stage.
- **UT's sound restart:** answered for one level change. The CD music played
  in the match after it (the owner, 7 December). Several level changes were
  not reached.
- **Which condition refused the free** (Console result): the page cannot
  tell. Also not measured: UT's frees per frame, its free-list length, and
  the console's cost of an uncached read.
- **The largest map's pool peak** against the 284 KiB lease.
- **The US route:** K-UI does not start `UTDC.BIN`; its row is tested on
  the host only.
- **The exact hook witness count** for UT; only the bound above.
- **The host model was written new** (`test_native_heap_restart.py`), not as
  an extension of the stack fix's `lease_ut.py` as the spec put it. It covers
  the same steps, plus the linked handler.
- **No independent review** was run. The spec offers one; it was not asked
  for.

## Effort

| Step | Model and effort |
|---|---|
| This build, its checks and packaging | High, then medium |
| Reading the console result | Done, at max (it failed) |
| Next: the cheap free check's spec (a design decision) | Done, at max ([round 3](cdda-unreal-round-3.md)) |
| Its build, checks and packaging | Done ([delivery](cdda-unreal-round-3-delivery.md)) |
| Reading its console result | Medium if it matches; the strongest model at max if it fails |
| Ultracode | Off |
