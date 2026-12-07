<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament, round 2: the CD music reader carries on through the second heap start (spec)

7 December 2026. **Built and delivered as `859afe7b367c`** (the owner chose
option 1 at the room gate: a 0x900 worker stack under this switch only):
[cdda-unreal-round-2-delivery.md](cdda-unreal-round-2-delivery.md). On the
console the same day:
- the level change into a match worked (`HEAP RESTARTS 1`), with CD music;
- the match ran very slowly;
- then the reader's free check stopped it (0x30).

The diagnosis is in the delivery record's Console result. Round 3, the
cheap free check: [cdda-unreal-round-3.md](cdda-unreal-round-3.md), delivered as
`1d6ac3d0ead4` ([delivery](cdda-unreal-round-3-delivery.md)).

The owner: "Go ahead with the round 2 spec". It follows round 1's outline
([cdda-unreal-round-1.md](cdda-unreal-round-1.md), section 6) and the stack
fix, whose console result matched the prediction: the RETURN page when a match
starts ([cdda-unreal-stack-delivery.md](cdda-unreal-stack-delivery.md)).

Tags: [page] the owner's two photos of the reader's page, [code] this
repository's source or the linked `0cdf4e4cd875` build, [program] the game's
machine code (read privately; no game bytes are in the repository),
[inference], [estimate].

Evidence: [docs/evidence/cdda-unreal-round-2/](evidence/cdda-unreal-round-2/README.md).

## In short

- **What stops the game today.** Starting a match restarts UT's engine. The
  engine's shutdown starts the heap again, through a second pointer to the
  heap initializer. At install the reader patched the initializer's entry, so
  this second call reaches the reader's return hook, which stops the game
  with the RETURN page. The owner's photos show exactly this call: game PR
  `8C05B288` [page, code, program].
- **Why the reader cannot simply let the call run.** Three things go wrong,
  in this order:
  1. the initializer's first six instructions are overwritten by the patch;
  2. the initializer ends by freeing the whole pool, starting at the lease's
     payload, and the reader's release check refuses a free inside the lease;
  3. if that free went through, the lease would be free memory, and the next
     map's allocations would land on the reader's worker, which lives in the
     lease.
- **The change (design A).** It applies only to PAL UT, and to the US
  `UTDC.BIN`, which K-UI does not start yet. The stage points the game's
  second pointer at a small handler in the worker. At each level change the
  handler:
  1. checks the call;
  2. runs the game's own initializer, replaying the six instructions under
     the patch;
  3. lets the initializer's one free of the whole pool through, once, after
     checking that the heap is freshly started;
  4. takes the lease again with the game's own allocator, in the stage's
     three start-up steps;
  5. checks that the heap is word for word as after the first install, and
     returns to the game.

  It writes no code and nothing in the lease's payload. Interrupts stay masked
  throughout, for tens of microseconds [estimate].
- **It sits behind a new recipe switch, `TOY_HEAP_RESTART=1`**, which needs
  `TOY_TOP_STACK=1`.
  - Every other reader builds the same bytes, and so does the CD music reader
    without the switch.
  - K-UI does not change: `f6210a1bc96f` stays.
- **The build's main risk is room.**
  - The worker has 512 bytes free [code].
  - The handler, the release check's one exception, a slot witness and one
    report row need an estimated 450 to 550 bytes [estimate].
  - If they do not fit, the build stops and asks (section 5.8).
- **What the console answers:**
  - whether a match starts and plays, with controls, voices and CD music;
  - whether several level changes work;
  - the restart count on the RETURN page at the exit.

  Two answers only the console can give: whether UT's sound restart leaves
  the CD music playing, and whether the largest map fits beside the lease.

## 1. The owner's page, read [page, code]

These are the RETURN page's fields, from reader `0cdf4e4cd875` running PAL UT
with Background loading New and CD music On.

| Field | Value | Meaning |
|---|---|---|
| FAULT CODE | `00000100` | A hooked entry was reached with no reader fault before it. When no error is set, the worker's report sets 0x100 (`kui_vmu_native_passive_report`) |
| AT, VALUE | `8CF51E20` | The release check writes the freed payload into both fields, and the lease's payload into EXPECT. These values match that pattern, so they are the last block the game freed. That free passed, so every free of the engine's shutdown passed the check [inference] |
| EXPECT | `8C313780` | The lease's payload, written by the same check |
| RESULT | `00000000` | No runtime check failed |
| GAME PR | `8C05B288` | The return address of the `jsr` at `8C05B284`: the second heap start |
| R14 | `8CFFFE7C` | The second start's frame pointer (`mov r15,r14` before its calls), on the game's stack at the top of RAM |
| SP | `AC007FB8` | The low resident's own hook stack |

So the game called the initializer a second time, and the patched entry stopped
it. That was round 1's prediction. The free list then was short enough for the
release check's walk, which is limited to 1024 blocks.

## 2. What UT does at the second start [program]

The addresses are PAL; the US address follows in brackets where it differs.

The engine's shutdown calls the second start, `8C05B260` [`8C05B1E0`]. It:

1. calls `8C016456`, an empty function;
2. reads the pool's begin from `[8C0513AC]`, sets the P1 alias, rounds the
   begin down to 32 bytes and adds 32, giving r4 = `8C313760`;
3. loads the end constant `0CFDD000` from its data word `8C05B2A0`
   [`8C05B220`] and computes r5 = end − 32 − r4 = `0xCC98A0`;
4. loads the initializer `8C0163FC` from the second slot `8C05B2A4`
   [`8C05B224`] and calls it with the `jsr` at `8C05B284` [`8C05B204`];
   the return address is `8C05B288` [`8C05B208`];
5. ignores the result and returns.

The begin and the size are the same as at start-up.

**The initializer, `8C0163FC` (both programs)**, in order:

1. pushes r14, r13 and PR, and rounds the begin and the size to 32 bytes;
2. writes the begin, begin-copy and size cells, points the cursor at the
   sentinel, and empties the sentinel (next = itself, size 0);
3. sets the dispatch cell to the allocator's table `8C051C44`;
4. writes the whole pool, `0xCC98A0 / 32 = 0x664C5` units, into the header
   at the begin;
5. restores its registers and tail-calls the release through the wrapper
   `8C0165A2`, passing the begin + 32: **the lease's payload, `8C313780`**.

The first six instructions, the 12 bytes the reader's patch covers, are: push
r14; r14 = r5; r4 += 31; r2 = the begin-copy cell; r3 = the begin cell;
r5 = −32. The two cells come from the initializer's literal pool, which the
patch does not touch.

**Cells:**

| Cell | PAL | US |
|---|---|---|
| Begin | `8C2ED59C` | `8C2ECB04` |
| Begin copy | `8C2ED5A4` | `8C2ECB0C` |
| Size | `8C2ED5A0` | `8C2ECB08` |
| Cursor | `8C2ED598` | `8C2ECB00` |
| Sentinel | `8C2ED578` | `8C2ECAE0` |
| Dispatch | `8C2ED574` | `8C2ECADC` |

**The allocator, `8C0164DE`**, is first fit from the cursor:
- it takes the top of a larger block, or the whole of a block of exactly the
  right size;
- it leaves the cursor at the block before;
- it returns 0 when nothing fits, and never grows the pool.

**The release, `8C0165AC`:**
- it finds the free block before the freed one, starting from the cursor;
- it joins blocks that touch, and links the block in address order;
- it leaves the cursor at the block before.

**What does not run again.** The system start-up `8C05B0C0` holds the first
heap start (slot `8C05B1FC`, return `8C05B104`) and the maple driver's set-up
(`8C0135A8`). It does not run again at a level change, so the startup slot is
used once.

## 3. What the reader holds at that moment [code]

The first install (stage, then worker) leaves the following in place.

**The lease:**
- header `8C313760` with `0x2381` units, payload `8C313780`, 0x47000 bytes;
- the worker at the payload's start, with a span of 0x11000 and its stack at
  the top of that span.

**The free remainder:** one block at `8C35A780` with `0x64144` units when the
game starts. The game's blocks come from it.

**The patches:**
- the startup slot still holds the entry the first call used; it is not
  used again;
- the initializer's entry is a 12-byte jump to the low resident's return
  hook, which is what stopped the game;
- the release entry is a 12-byte jump to the worker's release hook;
- the exits jump to the return hook;
- the maple submit entry and completion slot point at the worker's hooks.

**The release hook.** It first runs its check
(`kui_vmu_native_readonly_release_check`), then replays the release's first
ten instructions and resumes at +20. The check requires:
- the worker armed, its own stack, and IMASK 15;
- the installed hooks unchanged;
- the lifetime plan's eight identity witnesses:
  - 0 to 2: the begin, begin-copy and size cells;
  - 3: the dispatch cell, naming the table;
  - 4 and 5: the table's allocate and release entries;
  - 6: the sentinel's size, 0;
  - 7: the lease header's units;
- a freed block outside the lease and outside the protected ranges;
- a free list in address order, outside the lease, with the cursor on it.

**The maple polls.** The maple submit and completion hooks check the same
eight witnesses each time (`poll_lease_valid`).

**One stack for every hook.** Each hook moves to the worker's own stack top
when it starts. So two hooks must never be active at once, and no hook may run
while worker code uses that stack. Today this holds because every hook runs
with interrupts masked and returns before the game goes on.

**Why letting the call run fails:**
1. The patch has overwritten the original first six instructions.
2. The initializer's free of `8C313780` would stop the game with 0x30. The
   payload is inside the lease. Witness 7 fails too: the header now holds the
   whole pool, `0x664C5` units.
3. If the free went through, the whole pool, lease included, would be one free
   block. The game's allocations would then land on the worker's code and data
   [inference]. The first ones would come from the block's top, and the lease's
   memory is the bottom of that block.

## 4. Options

| | Option | Verdict |
|---|---|---|
| A | Take the lease again at the second start, with the game's own initializer and allocator, then compare the result with the first install | **Chosen** |
| B | Write the end state directly (cells, sentinel, cursor, the two headers), without running the game's code | Rejected. It copies the allocator's private rules into the reader, and a mistake shows only when a later allocation fails |
| C | Put the initializer's original 12 bytes back, call it, and patch it again | Rejected. It writes code at every level change, with instruction-cache work, and leaves the entry unguarded meanwhile. A replays the six instructions and writes no code |
| D | Give the game a smaller pool from the second start on, beginning above the lease | Rejected. The begin, begin-copy and size cells would differ from the first start, so the identity witnesses and K-UI's record would stop matching, and the reader would need more code than A |
| E | Skip the reset: return at once | Rejected. The engine has already forgotten its blocks, so the pool would fill after a few level changes [inference] |

## 5. The change (spec)

### 5.1 The switch

`TOY_HEAP_RESTART=1` in `Makefile.vmu-native-toy-suite` sets
`KUI_NATIVE_HEAP_RESTART=1`.
- It needs `TOY_TOP_STACK=1` (UT's stack); without it the recipe refuses.
- With the switch off (the default), every source token is as today.

### 5.2 Which images: a reviewed table in the stage

The stage gets a table of the two images, keyed like K-UI's
(`reviewed_reinits` in `src/core/vmu_native_heap.c`). Each row holds the
program's size and SHA-256, the startup slot, the second slot and its data
word, and the second call's return address.

| Image | Size | Startup slot | Second slot / data word | Return address |
|---|---|---|---|---|
| US `UTDC.BIN` | 2,609,020 | `8C05B17C` | `8C05B224` / `8C05B220` | `8C05B208` |
| PAL `1ST_READ.BIN` | 2,611,836 | `8C05B1FC` | `8C05B2A4` / `8C05B2A0` | `8C05B288` |

**Selecting a row.** The stage selects a row by the record's image size and
digest. This is the identity the reviewed fixed plans already use
(`native_fixed_plan_bind`). For any other image nothing below happens.

**Checks before any patch.** For a selected row, the stage checks the
following in RAM before it patches anything. If one fails, it stops with phase
9, code `0x57`.
- The record's startup slot is the row's.
- The second slot holds the record's initializer.
- The data word holds `0CFDD000`, and its low halfword decodes as the load of
  the slot (as K-UI's `reviewed_slot` checks).
- The call is: the load of the slot into r1, `add #-32,r5`, `sub r4,r5`,
  `jsr @r1`, `add #32,r4`, ending at the row's return address.
- The initializer's original 12 bytes (the stage's own copy, taken before it
  patches) are the six instructions the handler replays. Their two literal
  loads name the record's begin and begin-copy cells.

**What the reader takes from K-UI.** Over the same bytes, K-UI has already
proved that these two slots are the only pointers to the initializer, each
with exactly one call. The reader relies on that proof through the digest. It
checks again only the words it uses, so it does not scan the program again.

**A host test for the table.** The build adds a test that the reader's rows
equal K-UI's, and that the return addresses equal what K-UI's
`call_discover` finds in both programs.

### 5.3 How the stage finds the handler

The worker's export table cannot take another entry:
- it is 80 bytes and full;
- its size is asserted for every persistent reader [code].

So the handler is published the way the CD music player's entry is: as a
typed descriptor behind the trace table. It comes after the player's
descriptor (`KCD1`, version 2, 16 bytes) and holds:

`KHR1` (`0x4B485231`), version 1, the handler's entry, and the address of the
handler's block in the worker's data.

The stage checks it as it checks the player's descriptor: the entry must lie
inside the worker's image, and the block inside its data. If either does not,
the stage stops with phase 9, code `0x58`.

**The handler's block**, in the worker's data, holds:
- the second slot's address;
- the row's return address;
- the record's begin and begin-copy cells, for the replay;
- the restart count, starting at 0;
- the one-shot exception word, starting at 0.

The stage fills it after clearing the worker's data and before arming the
worker, so that arming can add the slot's witness (section 5.4).

### 5.4 Installing

At the end of the stage's install, the stage takes two steps. They come after
the release entry and the exits are patched, and before it reports INSTALLED:

1. **Write the slot.** It writes the handler's entry into the second slot,
   using the same alias rule as the release hook's entry.
2. **Publish and read back.** It writes the line back and invalidates it,
   then reads the slot back through P2. If the value differs, it stops with
   phase 9, code `0x59`.

The worker's `installed_hooks_valid` gains one witness: the second slot holds
the handler. Every maple poll and every release check then also checks the
slot. The witness table holds 24 or 32 entries; the build records how many UT
uses.

### 5.5 The handler, step by step

The game's `jsr` from the second start enters the handler on the game's
stack, with the game's SR.

| Step | Stack | What it does | Stops with |
|---|---|---|---|
| 1 | game's | Saves r8–r14, PR, GBR, MACH, MACL and SR on the game's stack. Sets IMASK 15 (not BL), held until step 9 | — |
| 2 | worker's | Checks the call: see the list below. Then arms the exception: the expected payload is the lease's payload | `0x31` |
| 3 | game's | Replays the six instructions under the patch, then `jsr`s to the initializer at +12 (`8C016408`) with r1 as the target. The initializer writes r1 before reading it. Its tail-called free of `8C313780` reaches the release hook (3a) and returns to the handler | — |
| 3a | worker's (release hook) | The exception. If armed, it accepts exactly this free when all of these hold: the payload is the lease's; the frame's PR is the handler's return point after step 3; witnesses 0 to 6 hold; the header holds the whole pool (size / 32 units); the sentinel's next is the sentinel; the cursor is the sentinel. It then disarms. If armed and anything differs, it stops. If not armed, the check is today's | `0x32` |
| 4 | worker's | The exception was used, and the free list is exactly one block holding the whole pool: sentinel → begin → sentinel, size / 32 units, cursor = sentinel | `0x33` |
| 5 | game's | Allocates size − lease − 64 bytes with the game's allocator. This is the stage's temporary request, `0xC82860` for UT | — |
| 5a | worker's | The call returned the stage's placeholder, begin + 32 × lease units + 32 (`8C35A7A0`). The begin block now holds exactly the lease's units (`0x2381`), the block above it the remainder (`0x64144`), and the cursor is the sentinel | `0x34` |
| 6 | game's | Allocates the lease's bytes, `0x47000` | — |
| 6a | worker's | The call returned the lease's payload (`8C313780`). The free list is empty: the sentinel's next is the sentinel, and the cursor is the sentinel | `0x35` |
| 7 | game's | Frees the placeholder through the release entry. This is an ordinary free and passes today's check: the lease header has its units again, and the block is outside the lease | `0x30`, as today |
| 8 | worker's | The heap is as after the first install: see the list below. Then adds 1 to the count | `0x36` |
| 9 | game's | Restores the saved registers and SR, and returns to the game. The caller does not use r0 | — |

**Step 2 checks:**
- PR is the row's return address (physical);
- r4 and r5 are the record's begin and size;
- the game's SP is in the IP window or the top window (the first call's rule);
- the worker is armed and has no error;
- the installed hooks are valid: the initializer and release patches, the
  exits, the maple hooks and the second slot;
- the full lease check (`lease_valid`) passes.

**Step 8 checks:**
- `lease_valid` passes;
- the sentinel and the one free block, at `8C35A780` with the remainder's
  units, point at each other;
- the cursor is the sentinel;
- both words of the lease header are as after the first install.

Each stop sets AT, VALUE and EXPECT to the first word that differed: the
address, the value read and the value expected. The maple polls report the
same way (`failure_witness`).

Rules:

- **Stacks.** Game code runs on the game's stack, as when the game calls it:
  the initializer, the allocator, and the release with its hook. Worker code
  (steps 2, 4, 5a, 6a and 8) runs on the worker's stack, and only between game
  calls. The release hook also moves to the worker's stack top, so it never
  meets the handler's own frames there.
- **Interrupts.** IMASK 15 is held from step 1 to step 9, so the maple
  completion and every other interrupt-driven path wait until the handler
  returns.
  - Without the mask, a maple poll between steps 3 and 5 would see the
    header's units change and stop the game (code 3 or 9).
  - The allocator and the release mask and restore by themselves, so they
    leave IMASK 15 in place.
  - The stage ran the same transaction with IMASK 15 [code:
    `native_allocator_unchanged`].
- **Caches.** The handler writes no code. The allocator writes through the
  pool's P1 alias, as for the game, and the worker reads through the same
  alias. The stage publishes its write of the slot once, at install.
- **The lease's payload** (`8C313780`..`8C35A780`) is not written by any step
  [program]:
  - the initializer and the release write the header at `8C313760` and the
    cells;
  - the allocator writes the header at `8C35A780`.

  The host model checks this byte for byte.
- **The state after step 8 is the state after the first install.** The same
  game code runs on the same pool with the same requests. This is inferred from
  reading the allocator and the release; the host model checks it word for
  word.
- **Every later level change** repeats the same steps, and the count only
  grows.

### 5.6 The release check's exception

Only `kui_vmu_native_readonly_release_check` changes, under the switch.
- When the exception word is armed, the check runs step 3a instead of its
  ordinary check.
- Only step 2 can arm the exception.
- The free it allows disarms it. If that free never comes, step 4 catches the
  unused exception.

Any other free of the lease still stops the game with 0x30, as today.

### 5.7 The report row

One row on the reader's pages, under the FAULT row: `HEAP RESTARTS` and the
count.
- At an exit, the RETURN page then shows how many level changes the reader
  carried the game through.
- After a failure in the handler, the row shows how many restarts succeeded
  before it.

### 5.8 Room [code, estimate]

**Free in the worker.** These figures are measured in the `0cdf4e4cd875`
build:
- the worker is linked at `AC100000`, with a span of 0x11000;
- its data ends at `AC1101FC`, rounded to `AC110200`;
- its stack starts at `AC110400` and is 3 KiB;
- so 512 bytes are free. The linker refuses a worker whose data reaches the
  stack ("Native persistent state overlaps its owned stack").

**Needed** [estimate]:

| Part | Bytes |
|---|---|
| The handler's assembly | About 170 |
| Its three checks | About 250 |
| The exception | About 100 |
| The slot witness and the descriptor | About 40 |
| The report row | About 40 |
| **In all** | **About 450 to 550** |

**The gate.** The build links the worker and records the bytes left. If it
does not fit, the build stops and asks the owner; it does not shrink the stack
or drop anything on its own. There are two ways to ask about:
- take 256 bytes from the 3 KiB stack, after measuring the deepest path again
  (the stack's own note says under 2 KiB is needed);
- leave out the report row.

**The stage.** It is temporary and ends at `8CED3808` today. The table, the
RAM checks and the install steps add about 0.5 KiB [estimate]. It must stay
below `8CF00000`, the end of K-UI's fixed stage window (A2).

### 5.9 What stays the same

- **Every game outside the two rows.** No slot is written and the exception is
  never armed, so a second heap start still stops with the RETURN page.
- **The other components:**
  - K-UI (`f6210a1bc96f`);
  - the low readers (they have no free bytes; the handler is in the worker);
  - the release check's ordinary path;
  - the maple hooks' checks, apart from the slot witness;
  - every other recipe, and the CD music reader without the switch.
- **Out of scope as always:** menus, start-up, branding and the updater. The
  reader is manual copy only, with no updater catalog entry.

## 6. Checks for the build

The commits:
1. one code commit: the switch, the stage's table and install, and the
   worker's handler, exception, witness and row;
2. the reader-inputs record, in its own commit;
3. evidence and docs.

| Check | What it shows |
|---|---|
| Room gate | The worker links, and the bytes left are recorded. If it does not fit, stop and ask (5.8) |
| Host model of UT's heap (extending `lease_ut.py`) | With UT's own initializer, allocator and release from both programs: the first install as today; then a level's allocations and frees, which never touch the lease; then the handler's steps 2 to 8. The state after step 8 equals the state after the first install, word for word, and the lease's payload is unchanged byte for byte. Repeated for five level changes with different patterns |
| The linked handler in the SH model | The built module's handler and release hook, with UT's code, on UT's stack, for both programs. The count rises by one each time |
| Mutations | Each stop comes with its code: wrong PR; wrong r4 or r5; a stack outside both windows; a free block inside the lease; a changed dispatch cell; the exception armed with another payload or another PR; a cursor elsewhere; a wrong placeholder; a wrong lease payload; a second slot that does not hold the handler; a stage row whose words differ in RAM (each of the five checks in 5.2) |
| The reader's table | Equals K-UI's rows. The return addresses equal `call_discover`'s on both programs |
| Every other program | The stage selects no row for the other 425 programs of the corpus |
| Control build | The CD music recipe with `TOY_TOP_STACK=1` and without the new switch gives `0cdf4e4cd875`'s delivered bytes |
| Other recipes | The same bytes before and after, as in the stack fix's `build.sh`: the installed New `f8807cb16561`, Test 84's `4abc63b0cc58`, the Standard physical reader, and the 24 Windows CE recipes |
| Objects | `objcmp` against the control: only the stage, the worker, the hooks, the blobs that carry them, and the build-ID text differ |
| Hook witnesses | UT's count leaves room for the slot's witness |
| Existing reader tests on the new module | `test_native_top_stack.py`, `test_stage_hook_putback.py`, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga`, the CD music routes (`test-games-native-cdda-route`), and `xrl` (what K-UI sees) |
| K-UI | `check_gui_lines.py --installed-has 431ea8de`: the installed `f6210a1bc96f` has UT's K-UI change |
| Reader-inputs record | Its own commit; `test_stage_distribution.py` and `test_nightly.py` |

The settled game matrices are not repeated.

## 7. Delivery

A module-only manual-copy ZIP, as for the stack fix, holding:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`, which is `0cdf4e4cd875`,
  for going back;
- the README, which asks the owner to confirm the Diagnostics first line
  (`f6210a1bc96f`), the inventory and the sums.

Its name: `KUI-CD-Music-Unreal-Restart-<date>-<time>-CST-<build>.zip`.

## 8. Console questions

PAL UT, Background loading New, CD music On, Virtual VMU Off:

| Question | What answers it | Expected |
|---|---|---|
| Does a match start? | Starting a match from the menu loads the map, with no reader page | Yes |
| Does it play? | Controls, the game's sounds and the announcer's voices in the match | Yes [inference: the handler touches no maple or sound state] |
| Does the CD music play in the match? | Listening | **Not known.** UT stops its sounds at a level change and starts its engine again. Whether that leaves the reader's music channels working is not established (section 9) |
| Do several level changes work? | Finish or leave a match, go back to the menu, start another: three or more changes | Each works |
| Does a large map fit? | One of the largest maps | **Not known** (section 9) |
| What is the count? | After the level changes, A+B+X+Y+Start; photograph both pages of the RETURN page | FAULT 0x100 at the exit, and `HEAP RESTARTS` equal to the number of level changes |
| Does anything else change? | POD SpeedZone with CD music On, and one other CD music game | As before |

**Reading the results:**
- **A reader page with code 0x31 to 0x36, or phase 9 code 0x57 to 0x59.** The
  handler or the stage refused. The page's AT, VALUE and EXPECT name the word.
- **The game hangs or crashes in a level, with no page, and only with the CD
  music reader.** Read [lease-starves-pool.md](lease-starves-pool.md) first,
  as AGENTS.md asks. The lease takes 284 KiB from UT's pool.
- **The music stops at the level change while the game plays on.** That is
  UT's sound restart, a separate step, not the heap.

## 9. Not measured

- **Room.** Only estimated; the build measures it and may stop at its gate.
- **UT's sound restart.** It is not established whether starting the engine
  again reloads the sound driver, or resets the channels the reader's music
  uses. It was not read: UT's sound driver is a file named by a setting, and
  its build is not established ([first study](cdda-unreal-study.md),
  section 4).
- **The largest map's pool peak** against the 284 KiB lease. UT never asks how
  much memory is free (round 1, section 3).
- **The US route.** K-UI does not start `UTDC.BIN`. Its row is in the table and
  in the host model, but no console run can reach it yet.
- **The handler's sequence.** It is established only by reading UT's allocator
  and release. The host model and the linked model come with the build.
- **No independent review** of this spec. One is offered below; it is not
  started.

## 10. Review

None was run. The author rechecked this spec's claims against the source and
the two programs:
- the page's fields;
- the second start;
- the initializer, the allocator and the release;
- the release hook and its check;
- the maple polls;
- the room in the `0cdf4e4cd875` build.

**An optional independent read before the build.** A reviewer reads the same
code without this spec's conclusions, to answer whether the handler's steps,
the exception, and the stack and interrupt rules hold. It costs one reviewer
agent reading the stage, the worker's hooks and UT's allocator: about one
study's reading. It is the owner's choice; ask first.

## Model and effort

| Step | Model and effort |
|---|---|
| This spec | Done, at max effort |
| The build: code, host and linked models, checks | High effort, on the session model |
| Packaging and records | Medium |
| Reading the console result | Medium if it matches; the strongest model at max if it fails |
| An independent review of this spec (optional; ask first) | The strongest model at max: a wrong design costs console rounds |
| Ultracode | Off |
