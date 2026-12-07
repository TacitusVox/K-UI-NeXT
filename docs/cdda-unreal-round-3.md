<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament, round 3: a free check that does not walk the list (spec)

7 December 2026. **Built and delivered as `1d6ac3d0ead4`, with no refusal
codes (the room gate):
[cdda-unreal-round-3-delivery.md](cdda-unreal-round-3-delivery.md). On the
console: several matches played well with CD music, no stop page.** The
owner, after round 2's console
result: "Option 1 please". That is option 1 of the round 2 delivery record's
[Next](cdda-unreal-round-2-delivery.md#next-not-started-the-owner-decides):
a cheap free check, for UT only. It changes the CD music reader
`859afe7b367c` ([round 2](cdda-unreal-round-2.md)).

Tags: [page] the owner's photo of round 2's page, [code] this repository's
source or the linked `859afe7b367c` worker (rebuilt from `859afe7b`), [program]
UT's machine code (read privately; no game bytes are in the repository),
[inference], [estimate].

## In short

- **What went wrong in round 2.** The level change into a match worked
  (`HEAP RESTARTS 1`) and the music played. Then the match ran very slowly,
  and the reader's free check stopped it (0x30). Every free UT makes runs that
  check. It scans the reader's hooks (up to 30) and walks UT's whole free
  list, with uncached reads, so its cost grows with the list. A list of 1,024
  blocks or more fails the walk [code]. That this caused both the slowness and
  the stop is inferred, not measured
  ([diagnosis](cdda-unreal-round-2-delivery.md#console-result)).
- **The change.** For UT's two rows only, once the reader is armed:
  1. the free check no longer scans the hooks or walks the list. It keeps
     every check of the freed block and the eight identity words;
  2. the other checks that walk the list during play check the lease's
     identity words instead, as the maple polls already do. These are the
     level change's checks (steps 2 and 8), the maple stop paths and the
     report save.

  Every other game on this reader keeps today's checks.
- **Why the lease stays safe.**
  - The lease is the pool's lowest block.
  - The check still admits only a freed block that lies wholly above the
    lease.
  - UT's allocate only shrinks or removes free blocks.
  - UT's release links the freed block and joins blocks that touch.
  - The reader takes every heap start.

  So no free block can come to cover the lease (section 3).
- **Each refusal gets its own code** in RESULT, for every game on this
  reader. This changes the report only.
- **Expected** [inference]:
  - the match at about the CD music Off speed, less the music's few per cent;
  - no stop as the list grows;
  - level changes after a long match.
- **The build's main risk is room again.**
  - 64 bytes are free.
  - The change needs about 35 to 55 bytes, and the codes about 50 to 75
    [estimate].
  - A fallback is asked now, so the build does not have to stop (section 5).
- **Unchanged:** K-UI (`f6210a1bc96f`), the stage, and every other recipe.

## 1. What walks UT's free list during play [code]

A walk is the loop over every free block from the sentinel. It fails at
1,024 blocks or more (`KUI_VMU_NATIVE_HEAP_FREE_LIMIT`). The addresses are
in the linked `859afe7b367c` worker.

| Where | When | Linked | Stops with | Round 3, for UT |
|---|---|---|---|---|
| The free check, `kui_vmu_native_readonly_release_check` (walk inlined) | Every free | `8C1039D0`. Hook scan called at `8C103A32`; walk `8C103B3E`..`8C103BE2` | 0x30 | No hook scan, no walk (2.2) |
| A level change, step 2 (`lease_valid`) | Each level change, before the reset | `8C1038CA` | 0x31, AT 0x12 | Identity words (2.3) |
| A level change, step 8 (`lease_valid`) | After the reset, with one free block | `8C103960` | 0x36, AT 0x12 | Identity words. Step 8's exact one-block check stays (2.3) |
| The maple stop paths: `controller_suspended`, and `controller_shutdown_valid` inlined in the completion hook | When the game stops its maple transfers | `8C102C66`, `8C104A84` | 0x46, 0x47 | Identity words (2.3) |
| The report save (`toy_suite_save_report`, in `report`) | After the held report gesture: both triggers with A, B, X and Y, for 180 transfers | `8C1019FE` | Not saved; the pages still show | Identity words (2.3) |
| Arming (`kui_vmu_native_passive_arm`, and `kui_vmu_native_lifetime_prepare`) | Once, at install | `8C103178`, `8C107628` | Install refused | Unchanged: the full walk |

So the free check is not the only check that would stop UT after a long
match [inference]. Once the list held 1,024 blocks, the next level change
would stop at step 2 (0x31, AT 0x12), and a maple stop would stop with 0x46
or 0x47. Round 2's run did not get that far.

## 2. The change

### 2.1 Which games

- Only the CD music reader built with `TOY_HEAP_RESTART=1`. There is no new
  switch.
- Only when the stage selected one of UT's two rows: PAL `1ST_READ.BIN` or US
  `UTDC.BIN`, by size and SHA-256.
  - The stage fills the handler's block for those rows only, before arming.
    For any other game the block's `slot` word stays 0 [code:
    `native_restart_bind`].
  - Round 3 tests `kui_native_heap_restart_block.slot != 0`.
- Every other game on this reader keeps today's free check and lease check,
  walk included.

### 2.2 The free check, for UT

**Kept on every free, in today's order:**
1. the worker armed, and a frame;
2. the worker's stack: IMASK 15, its bounds, and its 16 guard words;
3. not an arena lease;
4. the release hook's resume word;
5. the lifetime plan (self, ready, span count) and its eight identity
   words:
   - 0 to 2: the begin, begin-copy and size cells;
   - 3: the dispatch cell;
   - 4 and 5: the table's allocate and release entries;
   - 6: the sentinel's size, 0;
   - 7: the lease header's units;
6. the freed block:
   - in the pool's alias, 32-byte aligned and inside the pool;
   - not inside the lease;
   - a header with nonzero units that ends inside the pool;
   - not overlapping the lease or any protected SDK span.

**Dropped, for UT only:**
- **The hook scan** (`installed_hooks_valid`). It stays at every maple poll,
  at a level change's step 2, and in round 2's exception (step 3a).
- **The walk.**

Round 2's exception (step 3a) is unchanged. It still runs first, as today.

### 2.3 The lease check after arming, for UT

For UT, once armed, `lease_valid()` becomes the maple polls' check,
`poll_lease_valid`. That check reads the lifetime plan and its eight identity
words.
- On a refusal it names the word that differed. RESULT is `0x5ii02` (the
  word cannot be read), `0x5ii03` (it differs) or `0x50001` (the plan
  itself), and AT, VALUE and EXPECT hold the word, as at a poll.
- At a level change, step 2's own AT, VALUE and EXPECT (`0x12`, 0, 1)
  replace them, and RESULT keeps the word.

Before arming, and for every other game, `lease_valid()` stays the full check
with the walk.

**Step 8 loses nothing.** After the lease check, step 8 checks the exact
one-block list word by word:
- the sentinel and the block above the lease point at each other;
- that block's units;
- the cursor;
- both words of the lease header.

That is what the walk would show, written out.

### 2.4 The codes (report only, every game on this reader)

A refusal still stops with FAULT 0x30, AT and VALUE the freed payload, and
EXPECT the lease's payload. RESULT is 0 today; it then names the condition.
- The family `0x6iirr` is unused today [code]: `rr` is the condition, and
  `ii` the identity word or the protected span.
- The order is the check's order.

| RESULT | Condition |
|---|---|
| `60001` | The worker is not armed, or no frame |
| `60002` | The worker's stack (IMASK, bounds or a guard word) |
| `60003` | An arena lease |
| `60004` | The release hook's resume word |
| `60005` | The installed hooks (other games only) |
| `60006` | The lifetime plan (self, ready or span count) |
| `6ii07` | Identity word `ii` differs or cannot be read (`00` to `07`, as in 2.2) |
| `60008` | The freed payload is not in the pool's alias |
| `60009` | The freed payload is not 32-byte aligned |
| `6000A` | The freed payload is outside the pool |
| `6000B` | The freed payload is inside the lease |
| `6000C` | The freed block's units cannot be read, are zero, or run past the pool's end |
| `6000D` | The freed block overlaps the lease |
| `6ii0E` | The freed block overlaps protected span `ii` |
| `6000F` | Walk: the sentinel or the cursor cannot be read (other games only, as are the rows below) |
| `60010` | Walk: a block is malformed (alias, alignment, outside the pool, its units) or out of order |
| `60011` | Walk: a block overlaps the lease |
| `60012` | Walk: a block overlaps the freed block (freed twice, or overlapping) |
| `60013` | Walk: the list ended without the cursor on it |
| `60014` | Walk: 1,024 blocks or more |

### 2.5 How it is built

- **A copy of the canonical body, under `KUI_NATIVE_HEAP_RESTART` only.**
  - The canonical body is `kui_vmu_native_lifetime_release_prepared_inline`
    in `include/kui/vmu_native_lifetime.h`.
  - The copy goes in `src/loader/native_heap_restart_worker.inc`. It takes
    the same arguments plus a walk flag, and returns 0 or a code.
  - The release check calls the copy with the walk flag set to `slot == 0`.
    It scans the hooks only when the flag is set.
- **Nothing else changes.** The canonical body and its other callers are
  untouched, so every other module builds the same bytes.
- **`lease_valid()` gains one branch, under the switch:** when the worker is
  armed and the `slot` is set, it returns `poll_lease_valid()`.
- **A host differential test** holds the copy to the canonical body
  (section 7).

## 3. Why the lease stays safe [code, program, inference]

The walk showed, at every free, that no free block covers the lease. Round 3
keeps that true step by step instead of reading the list again.

**The claim.** While the reader runs UT, every block on UT's free list lies
between the lease's end (`8C35A780`) and the pool's end (`8CFDD000`).

**Why it holds:**
- **At install** it is checked in full.
  - Arming walks the list: `lease_valid` runs before `state.armed` is set,
    and `kui_vmu_native_lifetime_prepare` calls the full check.
  - The list is then one block: `8C35A780`, `0x64144` units.
- **UT's allocate** (`8C0164DE`) only takes the top of a free block, or
  removes a whole one. A block's start never moves, and it never adds a block
  [program, round 2 section 2]. So the claim stays true.
- **UT's release** (`8C0165AC`), for a block the check admitted:
  - The admitted block lies wholly above the lease and inside the pool
    (2.2): aligned, inside, not overlapping the lease, and its units end
    inside the pool.
  - The release links the block and joins it to a free block that touches
    it, before or after. Two blocks that touch, each inside the span, join
    into a block inside it.
  - The sentinel has size 0 and lies below the pool, so nothing joins it
    [program].
  - The release writes only the headers of blocks in the span, the sentinel
    and the cursor cell.

  So the claim stays true. It holds even for a block freed twice or one
  that overlaps another. Such a free can damage the game's own list, but
  every block still starts and ends inside the span.
- **Heap starts.** The second slot leads to round 2's handler, which ends by
  checking the exact one-block list (step 8). The initializer's own entry
  leads to the return hook, which stops the game. K-UI proved that these two
  slots are the only pointers to the initializer [code, round 2 section 5.2].
- **The identity words** are checked at every free and at every maple poll.
  A changed cell, dispatch cell, table entry, sentinel size or lease header
  stops the game before UT's release runs.

**What the walk caught that round 3 does not, for UT:**
- a block freed twice, or overlapping a free block;
- a free list damaged by a stray write of the game, such as a write to freed
  memory;
- the cursor off the list.

These are faults in the game's own heap.
- With CD music Off, no reader checks them at all, and UT plays [the owner,
  7 December].
- A damaged list could, in principle, lead UT's allocator to hand out memory
  inside the lease. The walk did not prevent that either, since an
  allocation can come before the next free [inference].

## 4. Cost per free [code, estimate]

From the linked worker. "Uncached" means a read of the worker's data at
`AC10…`.

| | Round 2 (`859afe7b367c`) | Round 3, UT |
|---|---|---|
| The hook scan | About 180 uncached reads (up to 30 witnesses, 6 each) | None |
| The plan and the identity words | About 30 | The same |
| The worker's state and the freed block | About 15, plus 2 per protected span | The same |
| The walk | For each block: a cache miss, about 90 instructions and 2 uncached reads | None |
| **Per free** | **About 20 to 40 µs, plus 0.5 to 1 µs per block** | **About 5 to 10 µs, whatever the list's length** |

- **An illustration only.** With 200 frees a frame and 500 blocks on the
  list, round 2 adds about 60 to 100 ms to every frame. Round 3 adds about 1
  to 2 ms.
- **The parts that do not change:**
  - the release hook itself (about 60 instructions, saving the registers on
    the game's stack);
  - round 2's exception test (one uncached read).
- **Not measured:** UT's frees per frame, its list's length, and the
  console's cost of an uncached read (assumed 15 to 30 cycles).

## 5. Room [code, estimate]

**Free after round 2:** the worker's data ends at `AC1106C0` and its stack
starts at `AC110700`. That leaves **64 bytes** [code: the linked map].

**Needed** [estimate]:

| Part | Bytes |
|---|---|
| The walk flag and the two skips in the free check | 15 to 25 |
| `lease_valid`'s branch to `poll_lease_valid` | 20 to 30 |
| The codes (2.4) | 50 to 75 |

So the change alone should fit, and the codes probably do not all fit.

**The gate.** The behaviour commit comes first. The build links after each
code commit and records the bytes left.

**If the codes do not all fit, which way? (Asked now, so the build need not
stop.)**
1. **Fewer codes (recommended).** One code per part, about 25 to 35 bytes
   [estimate]:
   - `60001` the worker;
   - `6ii02` an identity word (`ii` 08 for the plan itself);
   - `60003` the freed block;
   - `6ii04` a protected span;
   - `60005` the walk.

   If even these do not fit, the build ships with no codes. The stack stays
   as round 2 measured it.
2. **Take 256 bytes from the worker's stack**, from 0x900 to 0x800, under this
   switch only, and keep every code.
   - The deepest measured path is 1,660 bytes (`split_submit`).
   - It would then leave 324 bytes above the guard words, against 580
     today.
   - Round 2 already took 768 bytes from the stack.

**If even the change alone does not fit** (not expected), the build stops and
asks.

## 6. What stays the same

- **Every other game on this reader** keeps today's checks, walk included.
  Only RESULT on a 0x30 stop is new.
- **For UT:** the install, round 2's handler and exception, and the maple
  polls' checks.
- **The other components:**
  - the stage's code;
  - K-UI `f6210a1bc96f`;
  - every other recipe;
  - this reader built without the switch, which gives `0cdf4e4cd875`'s
    bytes.
- **Out of scope as always:** menus, start-up, branding and the updater. The
  reader is manual copy only, with no updater catalog entry.

## 7. Checks for the build

The commits:
1. code: the walk-free free check and lease check for UT's rows (the
   behaviour change);
2. code: the free check's codes (report only);
3. the reader-inputs record;
4. evidence and docs.

| Check | What it shows |
|---|---|
| Differential (host) | With the walk, the copy accepts and refuses exactly as the canonical body. The inputs are the lifetime fixtures, plus generated lists of 0 to 1,100 blocks and frees: well formed, freed twice, overlapping, inside the lease, misaligned, outside the pool. Without the walk, the copy accepts exactly when the canonical body accepts the same free with the list emptied |
| A long list with UT's code (host, SH model) | UT's own allocate and release build a list of 1,500 blocks. With UT's row, every free passes. With no row (as for any other game, and as round 2 did for UT), a free stops with 0x30 once the list holds 1,024 blocks (RESULT `60014` with the codes) |
| A level change after a long list | Step 2 passes with 1,500 blocks. The reset and steps 3a to 8 run, and the state after step 8 equals the first install's, word for word |
| The lease check | `lease_valid()` is the full check before arming and for any other game, and the identity words for UT once armed. A changed identity word refuses it at step 2 (0x31, AT 0x12, RESULT `0x5ii03`) and at a maple stop (0x46 or 0x47) |
| The claim of section 3 | Random runs of UT's own allocate and release, including frees the reader now admits for UT: blocks freed twice, and overlapping frees. After every step, a walk by the test finds no free block over the lease. A run ends where UT's own code would loop on a damaged list |
| Mutations | Each condition of 2.4 is refused with its code, on UT's path and on another game's |
| Cost per free | One free with 10, 1,000 and 1,500 blocks, before and after. The game-memory reads come from the host and the production C. The linked check's instructions and uncached reads come from the SH model running the linked code. If the model cannot run it, they come from the disassembly, and the record says so |
| Room gate | The bytes left after each code commit (section 5) |
| Stack | `stack_depth.py`: the deepest path and the release check's |
| Control and other recipes | As round 2's `build.sh`. This recipe without `TOY_HEAP_RESTART` gives `0cdf4e4cd875`'s bytes. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58`, the Standard physical reader and the 24 Windows CE recipes are the same before and after |
| Objects | `objcmp` against `859afe7b367c`: only the worker object, the blobs that carry it and the build-ID text differ |
| Existing reader tests | `test_native_heap_restart.py` (round 2), `test_native_top_stack.py`, `test_stage_hook_putback.py`, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga`, the CD music routes (`test-games-native-cdda-route`) and `xrl` |
| K-UI | `check_gui_lines.py --installed-has 431ea8de` |
| The reader-inputs record | Its own commit. `test_stage_distribution.py` and `test_nightly.py` |

The settled game matrices are not repeated. No independent review is part of
the build (section 11).

## 8. Delivery

A module-only manual-copy ZIP, as for round 2, holding:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`, which is round 2's
  `859afe7b367c`, for going back;
- the README, which asks the owner to confirm the Diagnostics first line
  (`f6210a1bc96f`);
- the inventory and the sums.

Its name: `KUI-CD-Music-Unreal-Free-Check-<date>-<time>-CST-<build>.zip`.

## 9. Console questions

PAL UT, Background loading New, CD music On, Virtual VMU Off, as in round 2:

| Question | What answers it | Expected |
|---|---|---|
| Is the match fast? | The same map with CD music On, then Off | About the same; perhaps a little slower with the music [inference] |
| Does a long match last? | Play 10 minutes or more | No reader page |
| Do level changes work after a long match? | Three or more level changes, one right after the long match | Each works |
| What is the count? | After the level changes, A+B+X+Y+Start. Photograph both pages of the RETURN page | FAULT 0x100, and `HEAP RESTARTS` equal to the number of level changes |
| Does anything else change? | POD SpeedZone with CD music On, and one other CD music game | As before |

**Reading the results:**
- **FAULT 0x30 with RESULT `0x6iirr`.** The free check refused; the code
  names the condition (2.4).
- **0x31 with AT 0x12, or 0x46 or 0x47, with RESULT `0x5ii02` or `0x5ii03`.**
  An identity word changed; RESULT names it.
- **The match still slow, with no page.** Either the free check was not the
  main cost, or its fixed part is still too much for UT's frees. Option 2's
  diagnostic would come next: frees per second, and the time in the check.
- **A hang with no page, only with CD music On.** Read
  [lease-starves-pool.md](lease-starves-pool.md) first, as AGENTS.md asks.
  Then suspect the game's own heap: for UT, round 3 no longer catches a
  damaged list.

## 10. Not measured

- **UT's frees per frame and its list's length.** The console run answers
  only whether the slowness and the stop are gone.
- **Which kind of free stopped round 2:** the long list, or a malformed free.
  For UT, round 3 lets both through unless the block fails a check of 2.2. A
  block freed twice then goes to UT's own release, as with CD music Off.
- **The cost per free on the console.** The estimate rests on an assumed cost
  per uncached read.
- **Room:** estimated only.
- **The largest map's pool peak** against the 284 KiB lease.
- **The US route:** K-UI does not start `UTDC.BIN`.
- **Other CD music games keep the walk.** Nasubi no Heya's slow play
  (Test 104) may share the cause; it stays parked.
- **The New reader `f8807cb16561`** is not changed; its console baseline is
  pending.
- **No independent review** of this spec.

## 11. Next, if UT confirms

AGENTS.md asks for performance mechanisms in every launch family by default.
So the same check for every CD music game would follow, as its own round.
It would be measured on two or three representative games with the same
options, as AGENTS.md asks. Not started.

**Review.** None was run. The author rechecked the claims against the source,
the linked worker and round 2's records. An independent read before the build
is optional and the owner's choice. A reviewer would read the free check, the
lease check and UT's allocate and release, without this spec's conclusions,
and answer whether section 3's claim holds. It costs one reviewer agent.

## Model and effort

| Step | Model and effort |
|---|---|
| This spec | Done, at max effort |
| The build: code, host and linked checks | High effort, on the session model |
| Packaging and records | Medium |
| Reading the console result | Medium if it matches; the strongest model at max if it fails |
| An independent review of this spec (optional; ask first) | The strongest model at max |
| Ultracode | Off |
