<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the early SDK, round 4: Godzilla's wrapper and Monaco's row

Written 13 December 2026 (CST), from [the pd 1.07 study](cdda-early-sdk-pd107-study.md)
(8, "Round 4") and round 3's accepted result
([delivery](cdda-early-sdk-pd107-round-3-delivery.md)). The small study
the plan asked for and the spec are one step. **Not built. Not run on a
console.** For a build at high effort, once section 1's conditions hold.
The evidence is in
[`evidence/cdda-early-sdk-pd107-round-4-spec/`](evidence/cdda-early-sdk-pd107-round-4-spec/README.md).
It follows the form of round 3's spec
([cdda-early-sdk-pd107-round-3-spec.md](cdda-early-sdk-pd107-round-3-spec.md)).

Tags: [program] read in the owner's programs, by hand (short quotes
only) or by the start-up model; [code] this repository's source at
`98e7183e` (the tree at `8ee596d2` has the same source); [record];
[console]; [count] a host count; [estimate]; [inference]; [design] a
choice made here.

## In short

- **What it opens.** The last two of the ten pd 1.07 programs. K-UI
  refuses both today with "SDK not recognized": Godzilla Generations (J,
  row 502, 20 CD tracks) and Monaco Grand Prix Racing Simulation 2 (J,
  row 753, 18 CD tracks) [count]. With rounds 2 and 3, all ten.
- **Monaco Grand Prix 2 (J) is not the Monaco that already plays.**
  Monaco Grand Prix (US, 17701N, row 752) and Racing Simulation Monaco GP
  (PAL, 17701D, row 950) are the same game on a later SDK. F-1's rows admit
  them, and they play [record]. Their rows, records and answers do not
  change [count].
- **Why each is refused** [program, count]:
  - Godzilla, at the start-up call proof. Its start-up calls a small
    wrapper. The wrapper notes the pool, clears a table, then tail-jumps
    to syMalloc 1.01's initializer. The slot's one load is followed by
    `JMP @R3`, not by a `JSR`, so no call is proved.
  - Monaco, first at the pd 1.07 layout. Its controller root has layout
    rule D2's form, and the pd 1.07 layout tries only the first form.
    With D2, the call proof refuses too: the heap call's R4 and R5 are
    set more than 48 bytes before its `JSR`.
- **Two behaviour changes, in K-UI only, one commit each** [design]:
  1. **The wrapper form** (Godzilla). For syMalloc 1.01 only: the exact
     shape of that wrapper, proved like a direct call one level up. The
     reader's low hook still checks R4, R5 and PR at the initializer's
     entry.
  2. **D2 for family 5, and a row** (Monaco). D2's root as the pd 1.07
     layout's last pass, and a reviewed start-up row for this one program.
     The row check admits family 7 for it.
- **The reader does not change.** `36dda6dc085a` stays, byte for byte.
  Its stage already replays both records [count].
- **Nothing else changes.** Over the 426, the prototype changes exactly
  these two rows, both to READY. READY goes from 180 to 182. Each change
  reaches only its own program [count].
- **The start-up** [program, count]. Both pools end at `0D000020`, as
  round 3's five did: R4 + R5 = `8D000000`. Round 3's tolerance applies,
  with no change. The call is the same in the base run and under six
  seeds, and none of its values is marked.
- **The lease starves neither pool, as far as the model reaches**
  [count]. Every request gets the same address with and without the
  0x47000 lease. At least 9.3 MB stays free with it. The model reaches
  Godzilla's title pictures, but no file of Monaco's.
- **Delivery.** A new K-UI alone, in a manual-copy ZIP, with the accepted
  K-UI as the way back.
- **Room.** K-UI about +1 to 2 KB; the reader 0 [estimate].
- **The biggest risks.**
  - F-1's review of a row also asks for checks on the model's memory,
    which this study did not run. They are the build's step 0.
  - The US Monaco sets its system up twice, and the reader binds its
    route again. That has not run on pd 1.07's table.
  - A family-7 call through a wrapper is new on a console.
  - Both games' later loads are not known.
- **Console.** The two discs, if at hand. No controls: host checks show
  every other program unchanged (AGENTS.md, 13 December).
- **Estimate.** Step 0, one build and one console round, then 0 or 1 fix
  round. No part needs the strongest model to build.

## 1. Baseline and scope

- **Round 3 is the base** [record: `accepted-progress.md`, 13
  December].
  - K-UI `98e7183e1f40`: source `98e7183e`; 3,896,288 bytes; SHA-256
    `b4fb080b24685837ded06f5a7c6516e7caa8cdfb84d1b7b904130b6bca41f3bd`;
    payload CRC32 `1A03FAF3`.
  - The CD music reader `36dda6dc085a`: source `36dda6dc`; 368,584
    bytes; SHA-256
    `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1`;
    payload CRC32 `E09EB6B7`; word `0xF80003FF`; lease 0x47000.
  - It admitted five more pd 1.07 programs through the RAM-end
    tolerance. All five played, none dry, and the controls played as
    before. The owner accepted it and asked for this study.
- **The source.** `98e7183e` is the source of both builds. The branch
  head, `8ee596d2`, has the same source; only documents changed since
  [count: `git diff 98e7183e 8ee596d2` outside `docs/` is empty].
- **The reader's recipe:** round 3's,
  `evidence/cdda-early-sdk-pd107-round-3/build.sh new`, in a clean
  worktree. This round builds no reader; the recipe serves checks 1 and
  2.
- **Kept as it is:** the CART lease reader `be05b52800ec`, for CART Flag
  to Flag (U) and Super Speed Racing (J) by their title route.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks.
- **Conditions before commit 1:**
  1. Verify remote Main's head and merge it if it moved; run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  2. Rebuild the base K-UI and reader with their recipes and confirm
     their bytes (check 1).
  3. Step 0, F-1's review on the model's memory (section 5). If a check
     refuses, stop and ask before that program's commit.
- **In scope:** K-UI's record builder on the CD music route (the start-up
  call proof, the pd 1.07 layout's root search, the start-up rows), K-UI's
  launch check, and their host tests.
- **Not in scope:** any reader; Dream Passport (refused at its driver, as
  today); round 2's independent-read note 1 (3.11); round 3's
  independent-read notes; the shelved report-page restart; menus,
  start-up, branding, the updater; every other reader and route.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing. One independent
  read.

## 2. The behaviour changes

| Program | Disc | CD tracks | Refused today at | Call: R4 + R5 | 1.01's pool | The game's first request | Controller wrapper | Table handler | Exits | Commit |
|---|---|---|---|---|---|---|---|---|---|---|
| 502 | Godzilla Generations (J, HDR-0004 V1.001) | 20 | the call proof: a tail jump | `8C3BE060` + `C41FA0` | `8C3BE080` to `8D000020` | 0x186CF0, to `8D000010` | A | nesting | family 21, plain scan | 1 |
| 753 | Monaco Grand Prix Racing Simulation 2 (J, T17701M V1.006) | 18 | the pd 1.07 layout's root; then the call proof's window | `8C4A2860` + `B5D7A0` | `8C4A2880` to `8D000020` | 0x318, to `8D000018` | B | nesting | family 21, plain scan | 2 |

[count: `trace-refusals.txt`, `calls.txt`, `model-runs.txt`; round 2's
checks 2b and 3 to 5; the bundle's library for the tracks]. "To" is
where the bytes the game asked for end. "Controller wrapper" is pd
1.07's controller wrapper, version A or B (round 2); it is not
Godzilla's start-up wrapper. The CRC-32 of each `1ST_READ.BIN`, as
`KUI/SURVEY/STREAM.TXT` names a program: 502 `34014C5F`, 753 `67EE1F51`
[count: `inputs.txt`].

No other program of the 426 changes [count: `route-compare.txt`,
`wrapscan.txt`]:
- The wrapper form is in Godzilla alone. 370 programs have a tail jump
  of the same kind (a load into R3, `JMP @R3`, R14's pop), and none of
  them has the form.
- D2's pass runs only for a pd 1.07 program whose first root form finds
  nothing: of the ten, only Monaco.
- The row names Monaco's file by its size and SHA-256.
- Monaco (US) and (PAL) keep their rows and their D2 layouts. Dream
  Passport stays refused at its driver.

## 3. The rules

### 3.1 Which check refuses each program

[count: `trace-refusals.txt`; code]

**Godzilla Generations (502).**
- K-UI's record builder, `discover()` in
  `src/core/vmu_native_resolution_cache.c`, finds the pd 1.07 driver
  (family 5) and its layout: controller wrapper A at `8C049630`, the API
  at `8C0D1510`, the first-form root at `8C010238` (RX `8C15ABC0`, TX
  `8C166BE0`), the timers. It finds syMalloc 1.01 (family 7, layout 4):
  initializer `8C0D1B74`, slot `8C03563C`.
- The call proof, `call_discover()` (`src/core/vmu_native_heap.c:503`),
  finds the slot's one PC-relative load, at `8C0355D0`, into R3. The next
  instruction is `JMP @R3`, with R14's pop in its delay slot. There is no
  `JSR @R3` within 16 bytes. Today's tail rule (`tail_initializer()`,
  line 440) is another compiler's form and does not take it (3.3).
- So no call is proved, and `discover()` fails at the heap. The launch
  check logs "Native reader: SDK not recognized; the stage would stop"
  (`src/apps/games_native_cache.inc:672`): UNSUPPORTED, with today's
  sentence.

**Monaco Grand Prix Racing Simulation 2 (J, 753).**
- The pd 1.07 driver is found: controller wrapper B at `8C137F64`, the
  API at `8C15E204`.
- The layout's root search, `pd107_from_bound()`
  (`src/core/vmu_native_layout.c:1020`), tries "today's first root form
  only" (its comment, line 1051) and finds none. Monaco's one root is at
  `8C0F485E`, after a call whose delay slot stores a register: layout
  rule D2's form (RX `8C3C48FC`, TX `8C3D091C`). The pd 1.07 study found
  the same [record: the study, 9].
- So `kui_vmu_native_discover_layout_pd107()` fails, `discover()` fails
  with it, and the log says "SDK not recognized".
- **With D2 tried** (`trace.sh`'s what-if build):
  - the layout passes (timers `8C44CE60`, `8C44CE68`);
  - syMalloc 1.01 is found: initializer `8C15E868`, slot `8C0F48D4`;
  - the slot's one load is at `8C0F4814`, into R2, and `JSR @R2`
    follows at `8C0F481C`;
  - but `call_expression()` resolves R4 and R5 from no start in the 48
    bytes before the `JSR`. Monaco sets them further back, so the call
    proof refuses there too.

Both logs say only "SDK not recognized" [count]. Round 2's independent
read noted that (its note 1; 3.11 here).

### 3.2 Godzilla's start-up

[program; count: `census.txt`, `wrapvals.txt`, `bodyrefs.txt`,
`calls.txt`]
- **The caller** is pd 1.07's start-up routine. As in PenPen, its call
  is at `8C01021E` and returns to `8C010222` [count: `stage-replay.txt`].
  It makes X = ([break cell] | `80000000`) & ~31, then R4 = X + 32 and
  R5 = `8CFFFFE0` − X. It loads the word at `8C0102D4` into R1 at
  `8C01021A` and calls it with `JSR @R1`; R4's `ADD #32` is in the delay
  slot. In PenPen the word there holds the initializer. In Godzilla it
  names the wrapper, `8C0355A0`.
- **R4 and R5.** Godzilla's break cell, `8C14548C`, holds `8C3BE040` in
  the file. So R4 = `8C3BE060` and R5 = `0xC41FA0` (12,853,152), and
  R4 + R5 = `8D000000`.
- **The wrapper** runs from `8C0355A0` to `8C0355D6`: 27 instructions.
  - It sets R6 to 0 and pushes R14.
  - It stores R4, R5, 0, R5 and 0 into five consecutive words
    (`8C210640` to `8C210650`).
  - In a loop, it clears a table of 0x1000 eight-byte entries after them
    (`8C210654` to `8C218654`).
  - It loads the slot (`8C03563C`, which holds the initializer) into R3
    and jumps there, popping R14 in the delay slot.
  - It writes neither R4, R5 nor PR, and it leaves SP as it found it. So
    the initializer starts with the caller's R4, R5 and PR, and returns
    straight to `8C010222`.
- **Its five words and its table** lie between the image's end
  (`8C15ABC0`) and the pool (R4 = `8C3BE060`).
- **The census.**
  - One image word names the wrapper (`8C0102D4`), and one PC-relative
    load reads that word (`8C01021A`).
  - No other word names any address in the wrapper, and no `MOVA`
    reaches it. The only branch into it is its own loop's (`8C0355CC` to
    `8C0355BE`).
  - The slot is loaded once (`8C0355D0`). No word names it, and no word
    load or branch reaches it. The initializer is named only by the slot.
- **The model** (the base run and six seeds): the initializer is entered
  once, at about 12.58 million steps. R4 is `8C3BE060`, R5 `00C41FA0`, PR
  `8C010222` and SP `8C00F3B8`; none of the four is marked. Nothing is
  written into the stage's window or the reader's low memory before it.

### 3.3 The wrapper form (commit 1)

[design] In `src/core/vmu_native_heap.c`, under
`KUI_NATIVE_PD107_DISCOVERY` (K-UI's record builder only): a static
`v101_wrapper()`, tried in `call_discover()` after today's tail rule
(line 520), and only where the slot's load is into R3. Success counts as
one answer, as the tail rule's does. The census after the loop stays as
it is.

**The form holds when all of these hold.** Each refuses alone.
1. **The allocator** is syMalloc 1.01 (family 7). No other family tries
   the form.
2. **The code.** The 27 halfwords from 0x30 bytes before the slot's load
   through R14's pop equal the form's, with the literal offsets of the
   PC-relative loads masked (`code[]` in the evidence's
   `make_r4_proto.py`).
3. **No fall-through.** Just before the entry: two zero halfwords, or an
   `RTS` and its delay slot.
4. **The five words and the table.** The five store addresses are
   consecutive literal words. The table's literal is the first word + 20.
   The loop's count literal is 0x1000. The words and the 0x8000-byte
   table lie in RAM, above the program's image.
5. **The caller.** Exactly one image word names the entry. Exactly one
   PC-relative load reads that word, into R0 to R3. A `JSR` through the
   same register follows within 16 bytes.
6. **No other way in.** No image word names any other address in the
   wrapper (in any RAM alias). No `MOVA` reaches it. No branch enters it
   but the loop's own. No word load (`MOV.W`) and no branch reaches the
   slot. Conditions 3 and 6 are today's tail rule's own tests.
7. **R4 and R5** come from `call_expression()` in the caller's window.
   It runs from every start in the 48 bytes before the `JSR`, on a copy
   of the heap record whose slot is the naming word and whose target is
   the wrapper's entry. Every start that resolves gives the same pair,
   and one does. `call_expression()`'s pool tests apply: 32-byte
   multiples, and [R4, R4 + R5) in RAM.
8. **The caller's window does not load the allocator's slot.**
9. **The wrapper's stores lie below the pool:** the table ends at or
   below R4.

**The record.** The call's load is the wrapper's slot load
(`8C0355D0`). Its call is the caller's `JSR` (`8C01021E`), and its return
that + 4 (`8C010222`). R4 and R5 are as found. The census then holds:
the record's load is the slot's only PC-relative consumer, and no image
word names the slot.

**Why each condition:**
- 2: the exact code is what shows that R4, R5 and PR pass through
  unchanged, that SP comes back, and where the wrapper writes.
- 3, 5 and 6: the wrapper is entered only from its one caller, and only
  the wrapper reads the slot.
- 4 and 9: what the wrapper writes before the initializer runs lies
  outside the pool, the lease and the stage's window. In Godzilla, that
  is `8C210640` to `8C218654`.
- 7 and 8: the proof of a direct call, one level up. The naming word
  takes the slot's place.
- **The hook still checks the values.** The reader's low hook runs at the
  initializer's entry, before any lease. It compares the game's real R4,
  R5 and PR with the record, and the SP with its window [code: F-1's
  spec, 5.1, step 3]. Through the tail jump, PR is still `8C010222`, so
  the hook sees what it sees for a direct call [program].

**Why a new form, not today's tail rule** [code, design]:
- Today's rule, `tail_initializer()`, is for another compiler's wrapper:
  a fixed stack frame, both arguments computed inside the wrapper from
  the break cell, and a `BSR` caller. Godzilla's wrapper takes both from
  its caller, which calls it through a word and a `JSR`.
- Today's tail form is replayed by proving the call again, in the reader
  too: `kui_vmu_native_heap_call_is_tail()` holds for heap families 1, 3
  and 5 only. A family-7 record is replayed without that, as every
  family-7 record is today (`heap_schema()`, `replay_sdk_roles()`). So
  the new form needs no reader change, and K-UI alone can withdraw it.

**K-UI's helper.** In `include/kui/vmu_native_heap.h`, under
`KUI_NATIVE_PD107_DISCOVERY`: `kui_vmu_native_heap_call_is_wrapper(heap,
call)`. It holds for family 7 when the call is not 2 to 16 bytes after
the load (call < load, or call − load > 16). A direct family-7 call
answers no, and so does Monaco's row. Only K-UI's launch check uses it
(3.7).

**One comment.** `heap_schema()`'s family-7 arm says "a direct start-up
call only" (`vmu_native_resolution_cache.c:173-174`). It becomes "a
start-up call, direct or through the wrapper form; never today's tail
kind". The code there does not change: its test,
`kui_vmu_native_heap_call_is_tail()`, is false for family 7. That is why
the reader's decode already takes the record.

**Reach** [count: `wrapscan.txt`, `route-parts.txt`, `bodyrefs.txt`]:
the form is in Godzilla alone, of the 426. Commit 1 alone changes only
Godzilla's row. The prototype tests conditions 1 to 5 and 7 to 9, and of
condition 6 only the branches into the wrapper. Godzilla passes the rest
of condition 6 (`bodyrefs.txt`). No other program has the form, so the
426 comparison does not depend on them.

### 3.4 Monaco's start-up

[program; count: `census.txt`, `calls.txt`]
- **The heap call.** The slot `8C0F48D4` holds the initializer
  `8C15E868`. It is loaded into R2 at `8C0F4814`, and `JSR @R2` follows
  at `8C0F481C`. The return is `8C0F4820`.
- **R4 and R5** are set before the 48-byte window. The break cell,
  `8C18EC48`, holds `8C4A2840` in the file. So R4 = `8C4A2860` and
  R5 = `0xB5D7A0` (11,917,216), and R4 + R5 = `8D000000`.
- **The flagged pass.** Monaco makes the heap call only on its flagged
  pass [record: round 2's spec, condition 1]. Its flag word, `8C159358`,
  is 1 in the file, and the model takes that pass.
- **The census.** The slot is loaded once (`8C0F4814`), and no word names
  it. The initializer is named only by the slot. The API is named only by
  its word at `8C0F48F8`.
- **The model** (the base run and six seeds): the initializer is entered
  once, at about 15.76 million steps. R4 is `8C4A2860`, R5 `00B5D7A0`, PR
  `8C0F4820` and SP `8C00F3B4`; none of the four is marked. Nothing is
  written into the stage's window or the reader's low memory before it.
- **Its siblings.** Monaco (US) and (PAL) have the same shape. Their
  rows' calls are also 8 bytes after their loads, with the pool set
  before the window [code: `start_rows[]`].

### 3.5 Layout rule D2 for family 5 (commit 2)

[design]
- **The pass.** In `pd107_from_bound()`, after the first form's loop,
  under `KUI_NATIVE_LAYOUT_RULES`. It runs only where the first form
  found no root, and only when the caller asks for D1 and D2
  (`KUI_VMU_NATIVE_LAYOUT_RULES_D12`). It is the same loop over
  `JSR @Rn`, with `uniform_store_root()` (line 501) in place of
  `uniform_root()`. Exactly one root, as for the first form. The RX and
  TX tests, the timers and the source buffers after it stay as they are.
  It reports `KUI_VMU_NATIVE_LAYOUT_RULE_D2`.
- **The plumbing.**
  - `kui_vmu_native_discover_layout_pd107()` gains `uint32_t rules,
    uint32_t *rule`, as `kui_vmu_native_discover_layout_rules()` has
    them, and passes them on.
  - Its declaration and comment change (`include/kui/vmu_native_layout.h`,
    lines 76 to 83: "today's first root form only, ... no layout rule").
    So does `pd107_from_bound()`'s comment.
  - `discover()` (line 322) passes
    `layout_rules ? KUI_VMU_NATIVE_LAYOUT_RULES_D12 : 0u` and
    `layout_rule`, as it does for the call above it.
  - The fake in `tests/test_vmu_native_exit_rule_builder.c` (line 111)
    takes the two new arguments.
- **What K-UI does with it already.** It logs "Native reader: layout
  rule D2" (`games_native_cache.inc:738`). Its store rule keeps such a pd
  1.07 record out of the cache (line 835).
- **Reach.** Of the ten, only Monaco lacks a first-form root; the pass is
  never reached for the other nine [count: `trace-refusals.txt`; round
  2's check 3]. D1 is not added: no pd 1.07 program needs it. pd 1.09
  (family 4) keeps its layout without D2, as round 1's spec decided
  [record].
- **Why D2.** It is K-UI's reviewed rule for this root form since the
  layout rules' first round. It finds Monaco (US) and (PAL)'s roots
  today: both log "layout rule D2" [count: round 3's
  `check4-route-new.jsonl`].

### 3.6 Monaco's row (commit 2)

[design]
- **The row,** in `start_rows[]` (`vmu_native_heap.c:1124`), beside the
  other two Monaco rows: 1,678,946 bytes; SHA-256
  `b1d45e4b00d25bc8d037fe8f0a712aa94c23261cbc793af0a87c81facc647815`;
  load `8C0F4814`; call `8C0F481C`; begin `8C4A2860`; pool bytes
  `0x00B5D7A0`.
- **Line 2 of the row check** (`start_row_call()`, line 1166) also admits
  family 7, under `KUI_NATIVE_PD107_DISCOVERY`. Lines 1 and 3 to 8 stay.
  Monaco passes each [count: `route-compare.txt`]:
  - line 3: the call proof finds no call, with commit 1 as well, since
    the load is into R2;
  - lines 4 to 6: the plain form, the call 8 bytes after the load;
  - line 7: the slot's one consumer, and no word naming it;
  - line 8: a pool in RAM that ends at `0D000000`.
- **Where a row is used,** as today: only where the data-word proof and a
  rule bit are asked, never for the early P2 family, and only where the
  call proof finds no call (`discover()`, lines 346 and 387). K-UI asks
  for rows on the CD music route only.
- **The table's version** ("start-up pool row 1") stays: no listed row
  changes (the table's comment, `vmu_native_heap.c:1117-1119`; the key
  text, `games_native_repeat.inc:121`). No stored record exists for
  Monaco: K-UI has always refused it.
- **F-1's review of a row** (its spec, 5.2) asks for five checks on the
  computer. Step 1, the call under the model and six seeds, is done here
  [count: `calls.txt`]. Steps 2 to 5 are the build's step 0 (section 5).
- **Its log in production:** "reviewed start-up pool" (line 731), "layout
  rule D2", "controller pd 1.07" and round 3's RAM-end line. Round 3's
  harness prints "data-word proof" in place of the first, through its row
  fixture, as it did for Monaco (US) and (PAL) in round 3's check 4 [code:
  `tests/test_games_native_cache.c:472`].

### 3.7 K-UI's launch check

[design] In `src/apps/games_native_cache.inc`, under
`NATIVE_REPEAT_PD107`, commit 1 only:
1. **The log line** "Native reader: start-up call through a wrapper",
   after "controller pd 1.07", where
   `kui_vmu_native_heap_call_is_wrapper()` holds.
2. **The store rule** (line 835) gains the wrapper:
   `!(record107 && (start_row || allocator || layout_rule || controller ||
   wrapper))`. So no record through the wrapper is written to the cache.
   Why [code]: K-UI `98e7183e1f40` reads pd 1.07 records under the same
   key, and replays them without proving the call again. A stored record
   would let the control K-UI launch Godzilla. With the term, going back
   to the control is exact.
3. **Commit 2 needs nothing here.** The row's and D2's log lines exist,
   and the store rule already keeps that record out.
4. **What stays:** round 3's RAM-end check and its line; the quarter
   rule; the stage-window rule; the overlap check; the combined reader
   with bits 28 and 27; Virtual VMU On refused; every refusal's sentence.

The logs in production:
- Godzilla: "exit rule family 21", "controller pd 1.07", "start-up call
  through a wrapper", "SDK pool 8C3BE080+12853152 ends 32 bytes past main
  RAM (1.01's last unit)".
- Monaco: "exit rule family 21", "reviewed start-up pool", "layout rule
  D2", "controller pd 1.07", "SDK pool 8C4A2880+11917216 ends 32 bytes
  past main RAM (1.01's last unit)".

The prototype has the record builder's changes only, not this section's
[count: `route-compare.txt`]. So its Godzilla row logs no wrapper line
and stores the record. The build's row must do neither (check 4).

### 3.8 The lease, the pool's end and the stage's window

[program; count: `model-runs.txt`, `lows.txt`, `copy-walk.txt`]
- **The pool's end.** Both pools end at `0D000020`, with R4 + R5 =
  `8D000000`: round 3's tolerance, as K-UI and the reader have it. Both
  prototype rows carry its log line [count: `route-compare.txt`].
- **The first request is the top block,** as in round 3's five:
  - Godzilla's 0x186CF0 (from `8C0E5F84`, payload `8CE79320`) ends at
    `8D000010`;
  - Monaco's 0x318 (from `8C16098C`, payload `8CFFFD00`) ends at
    `8D000018`.
  So the last 16 or 24 bytes each asked for lie past RAM. Round 3's five
  played with the same [record].
- **The step-0 style check.** Round 3's step-0 model, unchanged, with the
  CART study's fixed hardware answers, stand-ins for each game's file
  system, and its waits skipped. To 1.5 billion steps, with and without
  the 0x47000 lease.

| Program | Requests (distinct) | Releases | Files opened | Same with the lease | Free after, with the lease | Lowest | The run ends |
|---|---|---|---|---|---|---|---|
| 502 | 8 (6) | 6 | 7: the sound driver, a sound bank, five pictures (the title's among them) | all 14 entries | 10,958,400 | 9,456,160 | at the step limit |
| 753 | 21 | 7 | 0 | all 28 entries | 9,356,960 | 9,356,960 | at 1.01 billion steps, in a copy the model cannot finish |

- **The stage's three calls** land as designed. The lease is at
  `8C3BE0A0` (502) and `8C4A28A0` (753), at the pool's bottom. The
  placeholders, `8C4050C0` and `8C4E98C0`, are released.
- **No request fails or moves with the lease.** So step 0's stop rule
  ([lease-starves-pool.md](lease-starves-pool.md)) is not met, as far as
  the model reaches.
- **The quarter rule** passes with room. The lease and its header are
  290,848 bytes. A quarter of R5 is 3,213,288 (502) and 2,979,304 (753).
- **The stage's window.** The stage runs from `8CE00000` to `8CED6388`,
  with its stack below `8CFF0000` [record: round 3's room]. Both pools
  cover it. Neither game writes `0CE00000` to `0CFF0000` before its heap
  call [count: `calls.txt`]. Later requests land there (Godzilla's first,
  at `8CE79320`), after the stage is gone. The stage only has to last
  until its hook returns [record: round 3's spec, 3.8].
- **The top unit and the reader's low memory.** Godzilla's runs touch
  neither. In Monaco's, one copy reaches both [program, count]:
  - It is a store-queue copy (`8C1616C0`, called at `8C0F4A2A`). Its
    source, destination and count come from a list at `8C3BDCF0`.
  - The model never fills that list. So the copy starts below RAM, with
    a count it never reaches. It reads all of RAM and past it (RAM's
    first 32 bytes at about 338 million steps, past RAM at about 359
    million). It wraps round and writes RAM from its start (the first 32
    bytes at about 1,009.6 million).
  - A run with the lease, stopped at 1,009.5 million steps, shows no
    write into the reader's low memory after the call, and none at RAM's
    first 32 bytes.
  - This is the model's doing, not the game's [inference]: on a console
    the game fills the list before it copies.
- **Against its siblings** [record, count]. Monaco (US) and (PAL) play
  with the CD music reader in pools 342,720 and 342,496 bytes larger
  (their rows: `0xBB1260`, `0xBB1180`), on another allocator. Whether
  Monaco J's races fit beside the lease is not known: the model loads
  none of its files.

### 3.9 The reader: no change

[code, count]
- **The replay.** Before the game starts, the stage replays K-UI's record
  (`kui_vmu_native_resolution_cache_replay()`, from
  `vmu_native_passive_stage.inc`). For family 7 it accepts the record's
  call without proving it again (`heap_schema()`'s family-7 arm,
  `replay_sdk_roles()`), since `kui_vmu_native_heap_call_is_tail()` is
  false for family 7.
- **On the host,** that replay, built from `98e7183e` with the reader's
  switches, accepts both prototype records [count: `stage-replay.txt`]:
  - 502: load `8C0355D0`, call `8C01021E`, return `8C010222`;
  - 753: load `8C0F4814`, call `8C0F481C`, return `8C0F4820`;
  - Incoming (583) and PenPen (868), run beside them, are accepted as
    before.
- **What the stage uses of the call:** the return, R4 and R5, for the
  hook's tests and the pool's placement and identity. It reads the load
  only for an arena lease's digest, and the call only for the early P2
  family [code: `vmu_native_heap_probe_stage.c:401`,
  `vmu_native_passive_stage.inc:238`].
- **The low hook** tests R4, R5 and PR at the initializer's entry, before
  any lease, for both programs (3.3).
- **No new code reaches a reader.** All of it is under
  `KUI_NATIVE_PD107_DISCOVERY` or `KUI_NATIVE_LAYOUT_RULES`. `Makefile.dc`
  sets those on K-UI's objects only, and no reader recipe sets them
  [code; the witness test]. Check 2 shows it.
- **So `36dda6dc085a` stays,** byte for byte, and is not in the ZIP.
  K-UI's admission reads its word `0xF80003FF` and its lease 0x47000, as
  today.

### 3.10 What stays the same

[count: `route-compare.txt`, `route-parts.txt`; code]
- Every other row of the 426: its result, record and log, with the
  reader's word unchanged.
- Each commit reaches only its own program. With both, each row equals
  the row of its own commit.
- The eight admitted pd 1.07 programs keep their records.
- Monaco (US) and (PAL) keep their rows and D2 layouts.
- Dream Passport (292): family 7 with a proved call, still refused at its
  driver.
- pd 1.09 (family 4): no D2.
- The reader and every other module: the same bytes (checks 2 and 5).
- Virtual VMU On: refused on this route, as before.
- K-UI's finder, menus, start-up, branding and the updater do not change.

### 3.11 What a refusal does

- Every refusal before launch keeps today's sentence and result.
- **The hook's guard.** If the game's real R4, R5 or PR differs from the
  record, the launch stops at the hook, before any lease: a stop page with
  only the build line [record: F-1's spec, 7.9].
- **The stage's pages,** as today: page 2 when the record does not
  replay; page 4 for the pool's placement or identity; page 6 for the
  lease transaction; page 10 for the table route at the call.
- **Round 2's independent-read note 1** (the log does not say which check
  failed) is **not folded in** [design].
  - Today the builder answers only yes or no. Naming the check needs a
    stop code through `discover()` and the builder's entry points.
  - It would change the log of every refused program in the 426
    comparison. It is its own behaviour change.
  - It is K-UI only and small: a later round, if the owner asks. After
    this round, the two programs it was about are no longer refused.

### 3.12 Room

- **K-UI:** the form (about 100 lines of C), the D2 pass, one row (52
  bytes), the helper, one log line and the store term: about +1 to 2 KB
  on 3,896,288 bytes [estimate]. **Stop rule:** if K-UI grows by more
  than 4 KiB, stop and ask.
- **The reader:** 0.

## 4. Commits

Two behaviour changes, one source commit each, then a record:
1. **Godzilla: the wrapper form.** 3.3 and 3.7, with host tests. Only
   Godzilla's answer changes.
2. **Monaco: D2 for family 5 and the row.** 3.5 and 3.6, with host tests.
   Only Monaco's answer changes. Neither half alone changes any answer
   [inference]: D2 alone leaves Monaco at the call proof, and the row alone
   leaves it at the layout. So they are one behaviour change.
3. **The reader-inputs record** (`config/distribution.json`'s
   `reader_inputs_sha256`, from `tools/stage_distribution.py`), after the
   comparisons. The digest covers shared source files that the commits
   touch; the reader's bytes do not change (check 2). No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits, and `docs/gui-lines.json`'s `installed` when it is
delivered.

**Host tests, by commit** [design]:
- **Commit 1.**
  - In `tests/test_vmu_native_heap_bottom_code.c` (its authored syMalloc
    1.01 module), an authored caller and wrapper: the call is proved, with
    the expected record.
  - Each of 3.3's conditions broken alone refuses: one halfword of the
    code; the padding; the words not consecutive; the table reaching R4; a
    second word naming the entry; a word naming the body; a branch into
    the body; the caller's window loading the slot; R5 not a 32-byte
    multiple. The same image with a family-1 allocator: no wrapper.
  - In `tests/test_games_native_cache.c`: such a record is admitted with
    the new line and is not stored. A direct family-7 record is stored, as
    today.
- **Commit 2.**
  - In `tests/test_vmu_native_layout_rules.c`, an authored pd 1.07 image
    whose only root has D2's form. It is found when the rules are asked,
    with rule D2 reported, and refused when they are not. With a
    first-form root as well: the first form, and no rule. Two D2 roots:
    refused.
  - In `tests/test_vmu_native_heap_start_row.c`: a family-7 row passes
    lines 1 to 8 with the switch, and line 2 refuses it without. The
    existing rows as before.
  - The fake in `tests/test_vmu_native_exit_rule_builder.c` takes the new
    arguments; its counts stay.
- **Both.** `tests/run_native_exit_rules.sh` in all eight states.
  `tests/test_games_native_witness.py` with its pins unchanged, plus one
  statement per commit: `v101_wrapper()` only in `vmu_native_heap.c`,
  under `KUI_NATIVE_PD107_DISCOVERY`; D2's pass in `pd107_from_bound()`,
  under `KUI_NATIVE_LAYOUT_RULES`.

## 5. Checks for the build

These and no more. No mutation testing. The originals are read in place.

**Step 0, F-1's review on the model's memory** (host only, before commit
1). F-1's spec (5.2) adds a row only when five checks hold on the
computer. This study ran the first, the call. Run the other four for
Monaco's row, and for Godzilla's record, whose call reaches the hook
through a tail jump:
- **The tools.** The F-1 study's `proto/stage_replay.c` (the replay, the
  release head, the lease's place, the stack rule, the coherence check
  and the budget plan; with `STAGE_REPLAY_LIVE`, the five live
  comparisons), `route_at_call.c` (the stage's table route at the call:
  the start order) and `lease_at_return.c` (the lease transaction's 11
  checks through the game's own allocator). Build them from `98e7183e`
  with the CD music reader's stage switches (round 3's recipe:
  `KUI_NATIVE_PD107=1` and `KUI_NATIVE_PD107_RAM_END=1` among them), in
  place of `proto/stage_defs_host.txt`'s.
- **The memory.** This study's model (`step0-run.sh`'s), dumped at the
  initializer's entry, at its return and after each of the stage's three
  calls, as the F-1 study made its dumps for `lease_at_return.c`
  (`EMU_DUMP`, `EMU_CALL`).
- **The records.** The prototype's (`1b872102…` for 502, `943ba477…` for
  753), or the build's, which must equal them (check 4).
- **Stop rule.** If a check refuses for a program: stop and ask; that
  program's commit waits. If a tool cannot take family 5 or syMalloc 1.01
  within about an hour's work: stop and ask. F-1's rule asks for all five.
- Report each check per program, with its values.

1. **The base.** K-UI `98e7183e1f40` rebuilt by
   [docs/gui-lines.md](gui-lines.md)'s recipe at `98e7183e` has its
   recorded bytes (`b4fb080b…b6bca41f3bd`). Reader `36dda6dc085a` rebuilt
   by round 3's `build.sh new` at `98e7183e` has its recorded bytes
   (`9aab6ad6…6b6115d1`).
2. **The reader unchanged** (the deciding check). At each new commit, the
   reader rebuilt by the same recipe and label gives `9aab6ad6…6b6115d1`
   exactly. Beside it, `vmu_native_heap.c`, `vmu_native_layout.c` and
   `vmu_native_resolution_cache.c`, preprocessed with the reader's
   switches, equal `98e7183e`'s (whitespace aside).
3. **Host cases:** section 4's, by commit.
4. **The launch check over the 426** (original-backed, production code;
   round 3's `route426.sh` and `route426.c`, with this study's
   `compare.py`). Base `98e7183e` against each commit, with the packaged
   reader's bytes:
   - after commit 1: only 502 changes, from UNSUPPORTED to READY (driver
     5, heap 7/4, exit 21, kind 6, replayed, not stored), with the wrapper
     line and the RAM-end line. READY 181;
   - after commit 2: 502 and 753. 753 is READY with the same families,
     not stored, with "layout rule D2" and the RAM-end line. READY 182;
   - each record equals the prototype's digest: 502
     `1b872102c042b8a9d7529d570b3367b9b948c7f9a7418122163770c548361444`,
     753 `943ba4775eecbf2a30f08648c24d8e13d2a1d96020a4d57efe753e721be17561`;
   - every other row equal, the module word included (`0xF80003FF` in
     both): 868 to 870 and round 3's five as before; Monaco (US) and (PAL)
     as before; Dream Passport refused as before;
   - K-UI's production admission of the CART title route on
     `be05b52800ec`'s actual bytes passes as in round 3 (140 cases).
5. **Other modules** keep their bytes (round 2's `check8.sh`): the
   installed and test dual readers, the physical root, the 24 Windows CE
   recipes and the CART lease reader; the CD music reader is check 2.
6. **The stage's replay** (this study's `stage_replay.sh`) accepts the
   build's two records, and 583 and 868 as before.
7. **The witness test's pins** (section 4), as round 3's check 7 read
   them.
8. **Room** within 3.12's stop rule.

VGA: no reader is built, and the reader's bytes are check 2's. So round
3's VGA check is not repeated [design].

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with the K-UI build:
`KUI-CD-Music-pd107r4-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>.zip`. It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui` and `CONTROL/KUI/runtime.kui`: K-UI
  `98e7183e1f40`, to go back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: the reader (`36dda6dc085a` stays on the card; STREAM.TXT names
the reader that ran), KUPs, banks, selection records, settings, cards,
saves, games, other modules. The inventory lists the reader as retained.

The README's first step: confirm that the Diagnostics page's first line
names the new K-UI build (no photo). Before packaging: `--verify-gui` of
the K-UI against the staged software with the installed reader,
`runtime_package verify` on that reader, and `check_gui_lines.py`, as in
round 3. Record the K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Godzilla Generations (J), if at hand | K-UI refused it | The game starts and the pad works. Music in play for a few minutes, past the first loading screen, into a stage if it can. The first family-7 call through a wrapper on a console |
| 2 | Monaco Grand Prix Racing Simulation 2 (J), if at hand | Refused | The same, into a race. The first family-7 row and the first D2 layout for family 5 on a console. Note the report's re-binds and dry rings |

- **The discs.** Whether the owner has them is not known. Run the ones at
  hand. A disc not at hand is not run, and the record says so.
- **No controls** [design]. AGENTS.md (13 December): a change that
  reaches only named programs needs no control when host checks show
  every other program's route, record and reader bytes unchanged.
  - Check 4 shows every other row of the 426 unchanged.
  - Checks 2 and 5 show every module's bytes unchanged; the reader is the
    accepted one.
  - The roadmap asks each round to run only what is new.
- **One round for both** [design]. AGENTS.md asks for one behaviour change
  per source commit, and for its console comparison before the next is
  stacked.
  - Here each change reaches only its own disc (check 4, per commit). So
    each disc is its own change's comparison.
  - The control K-UI is the exact way back from both.
  - The pd 1.07 plan names round 4 as one round.
  - If the owner wants the strict order instead: deliver commit 1 alone
    and run Godzilla, then commit 2 and Monaco. That is one more K-UI
    build and one more round.
- STREAM.TXT's CRC-32 names the program (section 2).
- End each run as in earlier rounds, and note where the console goes.

**The decision it answers:** do a syMalloc 1.01 start-up call through a
reviewed wrapper (Godzilla), and a reviewed row on syMalloc 1.01 with D2
for family 5 (Monaco), hold in play with the CD music reader beside the
game? If yes, all ten pd 1.07 programs are admitted.

**Expected** [inference]: both start, and the pad works. Monaco's music
may run some rings dry, as Monaco (US) and (PAL) do: their engine keeps
TMU1 for its own clock, so the reader streams without a spare timer
[record: the Monaco music study]. Godzilla's music depends on its sound
driver, which this study did not read.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal text before the bootstrap | No record admitted | Check the Diagnostics line and that the reader is in place; then K-UI's log. "SDK not recognized" means the form or the row did not match: diagnose 3.3, or 3.5 and 3.6, on the host |
| A stop page with only the build line, before the game | The hook's guard: the game's real R4, R5 or PR differ from the record | The page's values against 3.2 or 3.4. A diagnosis for the strongest model (ask first) |
| "NO MATCHING NATIVE CACHE - SCANNING", then page 2 | The stage's replay refused the record | Check the reader (STREAM.TXT names it); then 3.9 |
| Page 4, or page 6 with 62 | The pool's placement or identity, or the lease transaction | As round 3's table; step 0's lease checks |
| Page 10 with 6 or 7 | The table route at the call (the start order) | Step 0's start-order result; as round 2's table |
| A page from the transfer checks at the first controller read | Family 5's layout; for Monaco, the D2 root | The page's code names the check |
| Monaco's music stops for good after its intros, and the report shows streams not begun | A second set-up wrote the defaults over the route, and the re-bind did not bind it again | Read the report's re-bind count; a study |
| Monaco's music with some dry rings | No spare timer, as Monaco (US) and (PAL) [record] | Note the dry count; not this round's change |
| FAULT 0x30 during play | The release check refused a game's release | As round 3's |
| A hang with no page | A lease that starves the game (3.8); or the top block over RAM's first 32 bytes | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off: if it fails there too, it is the game's own |
| The Dreamcast menu where K-UI is expected | The exit pair's hook (family 21, plain scan) | Diagnose round 2's 3.5 |

## 8. The estimate

- **This round:** step 0 (host, about 1 to 2 hours' work), one build and
  one console round; 0 or 1 fix round [estimate]. The changes are small
  and in K-UI only, and on the host each passes every other gate.
- **Playable with CD music On after the round:** 2 more programs if it
  holds; with rounds 2 and 3, all 10 pd 1.07 programs [estimate].
- **After it** [design]: the pd 1.07 work is done. Dream Passport, outside
  the ten, stays refused at its driver.

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md).

| Step | Model and effort | Ultracode |
|---|---|---|
| Step 0, F-1's review on the model's memory | The build model, high | off |
| The build from this spec (commits 1 to 3, checks 1 to 8) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That uses the owner's limited usage of it: ask the owner first | off |
| Round 2's note 1 (the log names the failing check), if the owner asks for it | The build model, high | off |

## 10. Not established

- Nothing here was built or run on a console.
- Step 0: F-1's checks 2 to 5, on the model's memory, for both records.
- Requests after where the model stops: Godzilla's after its title
  screen; all of Monaco's after its start-up, since the model loads none
  of its files. Whether a race's loads fit beside the lease.
- Monaco's store-queue copy on a console: that the game fills its list
  first. The model cannot run it.
- Where the stores through marked values land (2 to 4 of them, in three
  of the twelve seeded runs) [count: `calls.txt`].
- Whether either game writes the last 16 or 24 bytes of its top block,
  and so RAM's first 32 bytes; and what the boot ROM leaves there (as in
  round 3).
- **Monaco's second set-up.** The US version sets its system up twice,
  and the reader binds the route again there [record]. Whether Monaco J
  does, on pd 1.07's table, and whether the re-bind's test holds there, is
  not known.
- **Monaco's low memory.** Monaco (US) and (PAL) fill the reader's low
  memory at start-up, and the put-back restores it [record: F-1's spec,
  7.8]. Up to where the model reaches, it saw no such write in Monaco J,
  apart from the copy above [count].
- How a family-7 call through a wrapper behaves on a console. The host
  says the hook sees a direct call's values.
- Whether the reader plays these games' CD tracks (20 and 18) through
  their sound drivers.
- What the console does at each game's exit.
- **Repeat launches.** Neither record is stored, so each launch builds it
  again. That time is not measured.
- The room figures are estimates.
- Whether the owner has the two discs.

## 11. Working names

- The wrapper form: `v101_wrapper()`; the helper
  `kui_vmu_native_heap_call_is_wrapper()`; the log line "Native reader:
  start-up call through a wrapper".
- D2 for family 5: `pd107_from_bound()`'s last pass;
  `kui_vmu_native_discover_layout_pd107(…, rules, rule)`.
- Monaco's row: in `start_rows[]`, "Monaco Grand Prix Racing Simulation 2
  (J, T17701M)".
- Controller wrapper A and B: pd 1.07's controller wrapper versions (round
  2), not Godzilla's start-up wrapper.
