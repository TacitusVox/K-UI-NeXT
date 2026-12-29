<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music rule E1: K-UI and the reader learn syMalloc 2.01 (spec)

Status: **written spec, 9 December 2026. Built and delivered 9 December,
07:01 CST: K-UI `2ef39f4e2f3c` and CD music reader `36d3b303a1cd`
([record](cdda-e1-round.md)). Not yet run on a console.**

The owner, 9 December 2026: "Write the spec for the first rule, and
estimate how many games that opens up to be playable with CD music active".
The first rule is E1 of the
[E and F sizing study](cdda-ef-sizing-study.md#e1-the-second-allocator-build-59-discs):
K-UI and the CD music reader learn the second allocator build, syMalloc
2.01 of 27 April 2000, which 59 discs carry.

Written on Opus at max effort, ultracode on (the owner's setting): five
host readers in one workflow (the build's code in the programs, K-UI's
consumers, the reader's consumers and room, the 28 discs, the console base
rates), then one review workflow of this document, on the session model
(not Fable): six read-only lenses (K-UI citations, reader citations,
consumer completeness, the 2.01 facts, the estimate, AGENTS.md and the
design), then three skeptics on every serious finding. Of 68 findings, 32
serious ones held and are fixed here; 4 were refuted; the 32 small ones
(line numbers and wording) are fixed too. No mutation testing, by the
owner's word of 8 December.

Baseline:
- K-UI `945f4e0a836c` (round D-1), installed. Its sources are unchanged at
  `8330abda` [code].
- CD music reader `201d5199b434` (H2-A), installed. Rebuilt at `8330abda`
  with H2-A's recipe (`docs/evidence/cdda-h2a/build.sh`), it gives the
  delivered bytes, SHA-256 `a9b589d4566782cd…` [count]. The reader's sources
  are unchanged since `b529c559` [code].
- Source: the working branch (`claude/hopeful-franklin-iw92h9`) at
  `8330abda`.

Tags:
- [program]: the owner's 426 startup programs, read on the computer (no
  game bytes are in the repository);
- [code]: this repository's source at `8330abda`;
- [count]: a host count or run;
- [record]: earlier docs;
- [console]: an owner's console run, as its record gives it;
- [design]: a choice this spec makes;
- [inference] and [estimate].

Evidence: [`evidence/cdda-e1-spec-2026-12-09`](evidence/cdda-e1-spec-2026-12-09/README.md).

## In short

- **What the rule opens.** 59 discs carry syMalloc 2.01 [program]. K-UI
  finds no allocator in them, so with CD music On it refuses all 59 before
  launch today [code]. With the rule, **28 of them (16 games)** pass
  K-UI's program checks for the CD music reader [count: the sizing study's
  trial scanner as a stand-in; check 1 counts the scan as specified]. At
  launch K-UI refuses one, Rogue Spear, on the reader's track map [record],
  so **27 discs (15 games)** reach the reader. The other 31 stay refused by
  later checks, with today's text.
- **The estimate** ([8](#8-the-estimate)):
  - **Playable with CD music On: about 9 games (6 to 13), about 16 discs
    (about 12 to 24).**
  - **Music you can hear: about 1 to 2 games at the first run, about 2 to 3
    after fixes (0 to 5).** Ms. Pac-Man Maze Madness is the most likely,
    then Freestyle Scooter, Speed Devils Online and Aqua GT.
  - Most of the rest have no game music on CD: one spacer track, or one
    track of 72 to 78 seconds. For them the gain is that CD music On no
    longer stops the launch.
  - Not expected to play: Rogue Spear (its 94 audio tracks are over the
    reader's track map, so K-UI refuses it), and the three other discs
    whose boot file is only a loader (Le Mans 24 Hours, Test Drive Le Mans,
    Looney Tunes Space Race).
- **Why it can work.** The heap is the same as the reviewed build's, the
  one K-UI knows: on a host model, 12,000 random calls left the same heap
  in both [count]. Only the code's shape differs: allocate starts 2 bytes
  later, release keeps the saved interrupt mask in R5 where the reviewed
  build uses R7, and the initializer calls release with a `jsr` through
  the table (PR = initializer+0x42), where the reviewed build tail-branches
  to it through a thunk [program].
- **The design** ([3](#3-the-rule)). A new allocator family and layout (5
  and 3), which every existing check refuses until it is taught. One switch
  keeps every other reader's bytes. The CD music reader publishes one new
  bit. K-UI runs the new scan only for a reader that publishes it, with
  Virtual VMU Off, and only where today's scan finds no allocator.
- **The reader's cost.** The release hook also writes the saved mask to R5:
  one instruction, in an existing pad, so the hook keeps its size. One more
  metadata row: about +4 bytes in the worker, which has 15 to spare
  [count, estimate]. The stage gets the new build's exact code tables and
  four small branches: about 0.5 to 1.2 KB of its 177 KB free [estimate].
- **Delivery.** A new K-UI with the new reader, in one manual-copy ZIP. The
  installed K-UI ignores the new bit, so the reader alone admits none of
  the 59 [code]. It still changes one thing for every game whose allocator
  it hooks (TAIL32 and DIRECT32): its release hook also writes the saved
  interrupt mask to R5, so after a free(NULL) R5 holds the mask, not the
  caller's value (3.6).
- **The biggest risk.** A mistake on the new code that the host checks
  missed would stop all 27 the same way. In the release hook's mask (the
  hook runs at every free): a hang or misbehaviour with no page, at the
  first free. In the stage's tables, budget or allocator steps: a page
  before play (6 with 0x60 to 0x64, or 9 with 5). Either is one fix round,
  not 27 losses.

## 1. The second build, read from the programs

### 1.1 Which programs

- 59 programs carry it: exactly the sizing study's E1 [program, count].
- The module, initializer +0x000 to +0x270, is the same in all 59, apart
  from 7 allocate literals, 2 release literals and one release pad
  halfword. The pad is 0000 in 58 programs and FFFF in UEFA Dream Soccer;
  nothing reads it [program].
- The canonical form is `v2-canonical.txt` in the evidence folder (SHA-256
  `caae4671…2de3cef`), derived from Ms. Pac-Man Maze Madness (765) by
  `v2tables.py` [count].
- Its tables match each of the 59 exactly once, and none of the other 367
  programs. The reviewed tables (`src/core/vmu_native_heap_bottom_code.inc:14-41`)
  match none of the 59, and each of the 175 reviewed programs once [count].

### 1.2 The module

Offsets from the initializer [program, 59 of 59]:

| Piece | syMalloc 2.01 | Reviewed build |
|---|---|---|
| Initializer | +0x000, 36 words | +0x000, 35 words |
| Set-table helper | +0x048 | +0x046 |
| Allocate thunks (table entry 0) | +0x0D0, +0x0DA | +0x0CE, +0x0D8 |
| Allocate | +0x0E4, 102 words | +0x0E2, 103 words |
| Allocate's seven literals | allocate+0x44 to +0x5F (initializer+0x128) | allocate+0x46 to +0x61, after a pad (initializer+0x128) |
| Release | +0x1B0, 90 code words; mask 0xFF0F at release+0xB4 | +0x1B0; mask at release+0xAE |
| Release's literals | dispatch cell +0xB8, cursor cell +0xBC | dispatch cell +0xB0, cursor cell +0xB4 |
| Module end | +0x270 | +0x268 |
| Default table | [0] allocate, [1] release, [2] +0x3F8, [3] +0x284 | the same order |

- The cells are the reviewed build's: cursor at sentinel+0x20, begin
  +0x24, bytes +0x28, copy +0x2C, the dispatch cell at sentinel−4
  [program, 59 of 59].
- All 59 initializers are 4-aligned [program].
- The calling convention is the reviewed build's [count: `sh4equiv.py`
  for R0 to R15, PR and SR; program for MACH, MACL and GBR, which no
  instruction in the module reads or writes]:
  - allocate takes R4 = bytes and returns R0; release takes R4 = a pointer
    or 0;
  - both change R0 to R7 and T, and keep R8 to R15, PR, MACH, MACL and
    GBR;
  - the interrupt mask goes to 15 inside, and the caller's comes back.

### 1.3 Allocate: the same heap

- 11 words differ from the reviewed allocate [program]:
  - two use R3 for a scratch value where the reviewed build uses R2;
  - nine have offsets shifted by the moved literals.
- A host model of the SH-4 ran Bangaioh's reviewed code (063) against Ms.
  Pac-Man's (765): 200 pools, 12,000 random allocate and release calls, 0
  differences in pointers, free list, cursor, cells, sentinel and table
  [count: `sh4equiv.py`].
- K-UI's own lease checks pass on all 59 with the new shape: discovery,
  metadata, the bottom transaction, `lease_valid` and the identity checks
  [count]. That ran a trial copy of K-UI's heap code on a synthetic pool
  with a 0x47000 lease. The reviewed code tables pass 0 of 59.

### 1.4 Release: one register

- The first ten words [program]:
  - 2.01: `0002 9357 4009 4009 c90f 6503 0002 2039 cbf0 400e`;
  - reviewed: the same, with `9354` and `6703` in the second and sixth.
- So two words differ. The second loads the mask from its new place,
  release+0xB4. The sixth is `mov r0,r5` where the reviewed build has
  `mov r0,r7`: the saved interrupt mask goes to R5.
- Both builds can be resumed at release+0x14 (the code's `release+20u`,
  decimal), as the reader's hook does [code:
  `vmu_native_passive_stage.inc:542`].
- From release+0x14, 2.01 reads R5 before writing it, and never reads R7 or
  R3 first. The reviewed build reads R7, and never R5 first [count:
  `liveness.py`].

### 1.5 The initializer

- It writes the same cells as the reviewed one [program].
- It reaches release by a `jsr` through the table: PR at release is the
  initializer+0x42, with 8 more bytes on the stack. The reviewed build
  tail-branches (`bra` at +0x42) to a thunk that jumps through the same
  table entry, so its release runs with the caller's PR [program].
- Its first six instructions are the reviewed six in another order
  [program]. The two literal loads keep their registers and targets
  (begin_cell into R3, begin_copy_cell into R2), but their displacements
  differ (`d348` and `d248` against the reviewed `d347` and `d249`), and
  `741f` moves from the third word to the fourth. H2-A's check of that
  order (`native_restart_init_holds`,
  `src/loader/native_heap_restart_stage.inc:37-53`) and step 3a's return
  check (`src/loader/native_heap_restart_worker.inc:111-112`) refuse this
  build [code].
- No restart row names a 2.01 program, so neither check matters for this
  rule [count]. They matter only for future 2.01 rows (section 8).

### 1.6 The reader's hook today

- The release hook (`src/loader/vmu_native_passive_hooks.S:354-368`)
  replays the first ten words with the saved mask in R7 only, then resumes
  the game's release at +0x14 (`release+20u`) [code].
- On 2.01 that leaves the interrupt mask wrong after a free. In the host
  model it was right in 15 of 300 calls, only where the caller's R5
  happened to hold it [count]. Adding `mov r0,r5` gives 300 of 300 on both
  builds [count].
- K-UI's `release_window` (`src/core/vmu_native_resolution_cache.c:226-237`)
  and the stage's `readonly_release_replay_valid`
  (`src/loader/vmu_native_passive_stage.inc:158-167`) both refuse `6503`
  today [code].

## 2. What K-UI does with the 59 today

[code]
- **CD music On, Background loading On - New (X), Virtual VMU Off:**
  - K-UI finds no allocator, so it builds no record. Its log says "Native
    reader: SDK not recognized; the stage would stop"
    (`src/apps/games_native_cache.inc:487-494`).
  - The launch is refused: "Only standalone New can take this game, but it
    has no CD music. Set CD music Off", or "… Set CD music Off and
    Background loading Off" when the standalone New reader is not installed
    (`games_native_cache.inc:203-211`, `src/apps/games_retail.c:1984-1999`).
    No reader starts.
- **CD music On, Virtual VMU On:** refused earlier, as for every game: the
  CD music reader has no virtual VMU.
- **CD music Off:** the standalone New reader takes them where it is
  installed.

So today none of the 59 can be played with CD music On.

## 3. The rule

### 3.1 One record form: family 5, layout 3

[design] A record names the allocator's family and layout
(`include/kui/vmu_native_heap.h:9-18`): families TAIL32 1, ARENA 2,
DIRECT32 3; layouts DISPATCH2 1, DIRECT 2. syMalloc 2.01 gets **family 5,
layout 3**.

Why this form:
- `metadata()` keeps its rule that `family + 1 == 2 × layout`
  (`src/core/vmu_native_heap.c:75`). Family 4 cannot meet it.
- Every check that asks for `family == TAIL32` refuses family 5 until it is
  taught. The checks that must learn it are listed below; every other one
  fails closed. Among those: the installed decoders (`heap_schema`), stage
  placement, the budget, the pool watch, `reclaimed_heap` and the reviewed
  second-heap-start check.
- The checks that ask only "not DIRECT32" or "not ARENA" treat family 5 as
  the reviewed build. That is right, because the cells are the same: the
  lifetime witnesses (`src/core/vmu_native_lifetime.c:67, 91`), the worker
  (`src/loader/vmu_native_passive.c:1070, 2084`), the identity checks
  (`vmu_native_heap.c:663, 681`) and `native_heap_restart_worker.inc:132`
  [code].

The alternative was TAIL32 with a new layout (one of the five readers
proposed it). It needs no change to the start-up call's kind. But every
check that tests only the family would then admit 2.01 without being
taught. Rejected.

**Never produce the trial's form.** The sizing study's trial used TAIL32
with layout DISPATCH2 and a looser metadata check. Installed decoders
accept that pair without a metadata check
(`vmu_native_resolution_cache.c:146-148`); only the stage's one
release-head word would stop it [code].

**The start-up call stays direct.** All 50 proved calls among the 59 are
direct; none uses the tail wrapper [count]. The rule keeps it so:
- `kui_vmu_native_heap_call_is_tail` (`vmu_native_heap.h:51-61`) lists
  family 5, so a tail-form call is named kind 4, never mistaken for kind 1;
- the family-5 branch of `heap_schema` refuses a tail-form call.

K-UI then builds no record for one, and every decoder refuses one. Both
decoders that learn family 5 build with `KUI_NATIVE_TAIL_HEAP_PROOF` 1
(`vmu_native_heap.h:43-47`), so the call test is live in each: K-UI's
resolution cache is a digest object (`Makefile.dc:270-272`) [code], and
the CD music stage is compact and dual [inference from its recipe; check 1
confirms it from the build].

### 3.2 The gate

[design] Modelled on round D-1's ([record](cdda-d1-round.md#what-changed)).

**The reader's bit.**
- `KUIXRL01` (payload 0x150) carries the exit-rule families as bits 0 to
  5 (`include/kui/native_exit_rule_capability.h:13-19`). The CD music
  reader publishes `0x3F` today (`src/loader/retail_entry.S:218-229`).
- With the new switch it publishes **`0x8000003F`**: bit 31 says "this
  reader takes syMalloc 2.01 records". The version stays 1.
- Every 16-byte header slot from 0x140 to 0x300 is in use, and `KUIHAP01`
  and `KUISDP01` are compared whole, so neither can carry a bit
  (`src/loader/retail_entry.ld:10-53`; `native_heap_capability.h:18-23`;
  `native_sdk_proof_capability.h:25-28`). A new `KUIXRL01` version would
  read as no record and lose families 12 to 17 [code].
- The header comment says that bit 31 is not an exit family, and that K-UI
  reads it with its own mask.

**What K-UI reads.**
- `kui_native_exit_rules_allowed` masks the word with K-UI's 0x3F
  (`native_exit_rule_capability.h:49-51`), so the exit rules never see
  bit 31. An existing test already publishes high bits and stays READY
  (`tests/test_games_native_cache.c:1350-1351`) [code].
- A new `kui_native_heap_v201_allowed(module, bytes, dual)` gives
  `KUI_NATIVE_HEAP_V201_ALLOWED && dual && (published & 0x80000000)`.
- The withdraw value `KUI_NATIVE_HEAP_V201_ALLOWED` defaults to 0 and is 1
  for `games_retail.o` only, as `KUI_NATIVE_DATA_WORD_PROOF` is
  (`native_exit_rule_capability.h:26-28`, `Makefile.dc:287`). K-UI can
  withdraw the rule with no new reader.

**The launch check** (`games_native_cache.inc`):
- `heap_v201 = kui_native_heap_v201_allowed(…) && !allow_persistent_cache`,
  beside `proof_allowed` (:341-342). So only the CD music reader, only with
  Virtual VMU Off.
- `heap_v201` goes to the builder as **its own argument**, not as a bit of
  `rules`. Several places treat every bit of `rules` but the data-word
  proof's as an exit rule (`vmu_native_resolution_cache.c:246-247` and
  `261-262`, `bits` at :294 with its uses at :297, :299 and :305, and
  :358). The other entry points (`build` :347, `validate_untrusted` :458)
  pass false.
- **Admission.** `kui_native_reader_admits_sdk_proof`
  (`include/kui/native_sdk_proof_capability.h:17-29`) refuses a family-5
  record unless `kui_native_heap_v201_allowed`. That one function already
  serves fresh records, the `.nvr` store (`games_native_cache.inc:511`),
  READER_TOO_OLD (:520-529) and the hints
  (`games_native_cache_hint.inc:32`) [code].
- **Key.** A family-5 record is stored under a repeat-launch key that adds
  the text "allocator syMalloc 2.01 1" after the proof text
  (`src/apps/games_native_repeat.inc:26-42`). K-UI reads the 2.01 key only
  when `heap_v201`, and the 2.01 key with the data-word proof only when
  `heap_v201 && proof_allowed`, so each withdraw value keeps working alone:
  admission never checks the proof, and not reading its key is the proof's
  only withdraw (`games_native_cache.inc:342, 391`). None of the 30 new
  records takes its layout from a rule [count: the trial's scanner]; a 2.01
  record whose layout came from rule D2 or D1 is not stored, since no read
  asks for its key [design]. The key already binds the reader's build and
  CRC. A separate key is what makes the withdraw value work: under the
  plain key, a stored family-5 record would still be read.
- **Log.** "Native reader: allocator syMalloc 2.01", next to the
  data-word and layout-rule lines (:536-543), before the pool rules
  (:552-573). For a game that starts, it cannot be seen on the console:
  the log of that boot ends at the launch. For a program refused after the
  scan (Jeremy McGrath, at the pool rule), it may show with the refusal on
  Diagnostics [inference; Diagnostics shows a refusal,
  `cdda-b2-round-1.md:236`].
- **`.nvr`.** Never stored (the guard at :501-512). It is redundant, since
  nothing is written to the card with Virtual VMU Off (:450).
- **No new epoch.** Epoch 8 stays. Record kind 6 was added the same way.

**Who sees what:**

| K-UI | Reader | Result for the 59 |
|---|---|---|
| Installed `945f4e0a836c` | any | Today's. It ignores bit 31 and refuses a family-5 record at `heap_schema` |
| New | any installed reader (no bit) | Today's. No 2.01 scan, no 2.01 key read. Measured stand-in: 426 of 426 decisions equal round D-1's `corpus-on.json` [count] |
| New, withdraw value 0 | new | Today's. Not scanned; the 2.01 keys are not read, so a stored 2.01 record is ignored. A family-5 record met under any other key would end READER_TOO_OLD (for the 59 the text still reads today's, `games_native_cache.inc:206-211, 524-526`); none is stored there |
| New | new, Virtual VMU On or CD music Off | Today's: not asked |
| New | new, CD music On, Virtual VMU Off | The 2.01 scan, only on the 89 programs where no allocator is found today. It finds the 59 and nothing else (the 2.01 tables match the 59 and none of the other 367, 1.1). Records 164 → 194 [count: K-UI's builder with the sizing study's trial scanner as a stand-in; check 1 counts the scan as specified] |

### 3.3 Shared code, under `KUI_NATIVE_HEAP_V201`

[design] K-UI and the CD music reader compile these. Without the switch
every touched source is the same code as before.

1. **`include/kui/vmu_native_heap.h`:**
   - `KUI_VMU_NATIVE_HEAP_V201 5u` (family) and
     `KUI_VMU_NATIVE_HEAP_LAYOUT_V201 3u` (layout);
   - `kui_vmu_native_heap_call_is_tail` (:51-61) lists family 5.
2. **`src/core/vmu_native_heap.c`, `metadata()`** (:70-99):
   - a third row in `heap_shapes`: extent 0x270, allocate +0xE4, release
     +0x1B0, initializer mask 3;
   - the layout bound becomes `layout - 1u > 2u` (:75);
   - the rest applies as for the dispatch layout: the 8-byte table in the
     image, the dispatch cell at sentinel−4, the cells.
   - The extent is the whole module, through release's literals.
3. **`src/core/vmu_native_heap_bottom_code.inc`:** the 2.01 tables, and a
   family-5 branch in `kui_vmu_native_heap_bottom_code_valid` (:55-117):
   - allocate: 102 halfwords, span 0xCC. Fixed at +0x00 to +0x43 (the mask
     0xFF0F at +0x42) and +0x60 to +0xCB. The seven literals at +0x44 to
     +0x5F are skipped as words and checked as roles, in the reviewed order
     (:87-88): begin_cell, begin_copy_cell, bytes_cell, sentinel,
     cursor_cell, dispatch_cell, dispatch_table;
   - release: span 0xC0. Fixed at +0x00 to +0xB5 (90 code words and the
     mask at +0xB4). +0xB6 is not read. `read_is` the dispatch cell at
     +0xB8 and the cursor cell at +0xBC;
   - the words are the `allocate` and `release` lines of
     `v2-canonical.txt`;
   - the comment lists 2.01's PC-relative consumers: allocate+06 → +42,
     +18 → +54, +72 and +96 → release+B4, +B8 and +C2 → release+B8;
     release+02, +20 and +A2 → +B4, +2A and +9C → +BC [program].
   - Only `bottom_code_valid` refers to the tables, so they link into the
     stage and K-UI, not the worker [count]. Today, of the reader's two
     modules, only the stage links it; K-UI links it through
     `direct_candidate` (`vmu_native_heap.c:144`).
4. **`src/core/vmu_native_resolution_cache.c`, `heap_schema`**
   (:132-149): a family-5 branch: layout 3, `metadata_valid`, an
   initializer slot, and not `call_is_tail`. All 30 new records have a slot
   [count].
5. **`include/kui/native_exit_rule_capability.h`:** the bit
   (`KUI_NATIVE_HEAP_V201_BIT 0x80000000u`), the withdraw value and
   `kui_native_heap_v201_allowed`, with the comment above.

### 3.4 K-UI only

Under the switch and `KUI_NATIVE_EXIT_RULES` (K-UI's objects only, as
`vmu_native_heap.h:79-87` does for the reviewed second heap start):

1. **The 2.01 scan,** `kui_vmu_native_heap_discover_v201` in
   `vmu_native_heap.c`. At each 4-aligned place, a candidate must have:
   - the initializer's fixed words, and the release head at +0x1B0 with
     `6503`;
   - the initializer's literal loads: begin_cell (+0x04, R3),
     begin_copy_cell (+0x08, R2), bytes_cell (+0x0E, R1), sentinel (+0x18,
     R4), cursor_cell (+0x1A, R2), dispatch_cell (+0x2C, R3), begin_cell
     again (+0x30, R2); the helper's dispatch_cell (+0x48, R5) and table
     (+0x50, R2);
   - allocate's own cursor load at initializer+0xFC (`de0e`, into R14)
     naming the same cell. The reviewed scan checks +0xFA
     (`vmu_native_heap.c:115`); the trial checked neither [code, program];
   - table entries 0 and 1 equal to initializer+0xE4 and +0x1B0;
   - family 5, layout 3, `metadata()`;
   - **the whole module against the 2.01 tables** (`bottom_code_valid`
     over the image), as `direct_candidate` does (:144). K-UI then refuses
     before launch what the stage would refuse after the bootstrap.
   - Then the slot and the call as for the reviewed build, with the same
     rules: more than one copy is ambiguous; of several slot words, exactly
     one proved call (:176-210). 11 of the 59 have two slot words, and the
     rule chose one in each [count]. NBA Hoopz's two discs have none and get
     no record.
2. **The builder** (`discover()`, `vmu_native_resolution_cache.c:238-311`):
   only when asked, and only where the plain scan and the reviewed second
   start found nothing (after the reviewed block's `#endif` at :265, before
   the arena branch at :266):
   `if(heap==NONE && heap_v201 && kui_vmu_native_heap_discover_v201(…)==FOUND) heap=FOUND;`.
   The 2.01 scan fills its own result, and the builder takes it only when
   FOUND: any other 2.01 answer leaves NONE, so the arena plan runs as
   today. `release_window` (:226-237) takes the family: `6503` for family
   5, `6703` otherwise.
3. **The plain scan stays as it is,** `kui_vmu_native_heap_discover`, for
   `vmu_native_exit.c`, `vmu_native_program.c`, `games_native_vmu.inc`,
   the readers and the reviewed second start.
4. **The launch check, key, log and `.nvr` guard** of 3.2
   (`games_native_cache.inc`, `games_native_repeat.inc`).
5. **`Makefile.dc`:** `KUI_NATIVE_HEAP_V201=1` on every K-UI object, as
   `KUI_NATIVE_EXIT_RULE_FORMS` is (:279), so that every object knows the
   record form; `KUI_NATIVE_HEAP_V201_ALLOWED=1` on `games_retail.o` only
   (beside :287).

### 3.5 The reader's stage

`src/loader/vmu_native_heap_probe_stage.c` and the files it includes:
1. **Decode:** the shared `heap_schema` and kind (3.3).
2. **The release head check,** `readonly_release_replay_valid`
   (`vmu_native_passive_stage.inc:158-167`): `op[5]` is `6503` for family
   5 and `6703` otherwise (:162). It runs before any patch (:231), in the
   replay (:329) and after arm (:584-586, page 9 with code 5) [code].
3. **`code_sha`** (`probe_stage.c:381-387`): 0x270 bytes for family 5,
   the row's extent. It hashes 0x1D0 for the reviewed build and 0x268 for
   DIRECT32. 0x1D0 would cover 2.01 only up to release+0x20; 0x270 covers
   the whole release and its literals.
4. **The budget,** `native_budget_prepare` (:573-589): family 5 takes the
   empty plan of the DIRECT32 branch (:579-583), with its metadata and
   slot check (page 6 with code 0x64 otherwise).
   - The reviewed private-pool plan "uses the dispatch layout" and is
     "non-authoritative" (:575-578). Its parent shape (at least 4 of 6
     anchors, `vmu_native_heap_budget.c:148-152`) appears in 0 of the 59
     [count].
   - Without this branch every 2.01 game would stop at page 6/0x64
     (`vmu_native_heap_budget.c:130-135` refuses all but TAIL32/DISPATCH2)
     [code].
5. **Placement,** `allocator_state_excludes_stage`
   (`src/core/vmu_native_stage_placement.c:29-39`): the pair (5, 3), with
   the reviewed build's footprint: 0x34 bytes from the sentinel−4, and the
   table's first 8 bytes, the two entries the worker reads.
6. **The code tables,** `bottom_code_valid` (:613-614, page 6 with 0x63;
   and :626-627, with 0x61): the shared 2.01 tables (3.3).
7. **The stage's own scan stays blind to 2.01.** A 2.01 record that does
   not replay ends with "NO MATCHING NATIVE CACHE - SCANNING"
   (`probe_stage.c:1056-1059`). The stage's scan then finds no allocator,
   and a phase-2 page follows before any patch, lease or allocator call
   (`probe_stage.c:1061-1069`, then `native_cold_discovery.inc:16-27`; the
   uncached twin at :1086-1104 is not built in this reader) [code].

### 3.6 The reader's worker

1. **The metadata row** (shared, 3.3). Measured on one compiled object:
   `metadata` −4 bytes, `heap_shapes` +8; net **+4** [count, not linked].
2. **The release hook** (`vmu_native_passive_hooks.S:354-368`), under the
   switch: `mov r0,r5` directly after the second `mov r0,r7` (:368, after
   `and #15,r0`), at hook+0x7C. Not after the first (:354): that one holds
   the whole inherited SR, so R5 would get the wrong mask, with the same
   size and the same `d204`, and the size checks would not catch it.
   - It fills the 2-byte pad at 0x8C10B902, so the hook stays 0xA8 bytes
     and its literals stay at 0x8C10B904. The load of the resume cell
     changes from `d205` to `d204` [count: scratch assembly].
   - Both registers then hold the saved mask. Each build reads only its own
     [count: `liveness.py`].
   - Compared with the game's own release, only caller-saved registers
     differ: R5 after a reviewed free(NULL), and R7 after a 2.01 free(NULL)
     [inference]. In the SH calling convention R0 to R7 belong to the
     callee, so no caller may rely on them. Not measured over callers.
   - The change reaches every program this reader hooks, not only the 59:
     the reviewed build (TAIL32, in 175 of the 426 programs) and DIRECT32.
     Of today's 164 CD music records, 99 are TAIL32 and 64 DIRECT32
     [count: D-1's `corpus-on.json`]. The hook is installed for every
     allocator but ARENA (`vmu_native_passive_stage.inc:601-603`) [code].
     No other reader gets the switch.
   - The comment at :351-353 ("R7 is overwritten by its prologue") names
     both registers.
3. **Nothing else.** The free check
   (`kui_vmu_native_readonly_release_check`, `vmu_native_passive.c:2067-2097`,
   calling `heap_restart_free_admitted`, `native_heap_restart_worker.inc:128-136`)
   needs no change: the heap format is the same [count], and it expects the
   resume at release+20 (:133), which 2.01 keeps [code]. Step 3a, the pool
   watch and the allocation-failure hook are not reached by 2.01 [code].

Design (b) of the reader's study, chosen over:
- (a) the stage rewriting the hook in place: no worker bytes, but a
  misidentified heap would then fail silently, with a wrong mask and no
  page;
- (c) a second hook in the auxiliary: 8 to 16 more worker bytes and a
  witness change.

### 3.7 The reader's entry and recipe

- **`retail_entry.S:228`:** the word becomes
  `KUI_NATIVE_EXIT_RULE_READER_BITS | KUI_NATIVE_HEAP_V201_BIT` under the
  switch: 0x8000003F.
- **`Makefile.vmu-native-toy-suite`:** a switch `TOY_HEAP_V201`:
  - default 0; any value but 0 or 1 is an error;
  - it requires `TOY_EXIT_RULE_FORMS=1` (the record that carries the bit)
    and `TOY_HEAP_START=1` (so it is built only on H2-A's reader, whose
    restart checks it is measured with);
  - it adds `-DKUI_NATIVE_HEAP_V201=1` to the stage's objects (FLAGS), the
    worker (NATIVE_FLAGS) and `entry_asm.o`;
  - it makes `entry_asm.o` depend on `toy-suite-config`, as the stage
    live-limit block does (:1150-1152). The general list (:1179) leaves
    `entry_asm.o` out [code];
  - its line in `toy-suite-config` appears only when it is set.
- **The CD music reader's recipe** (H2-A's `build.sh` line) adds
  `TOY_HEAP_V201=1`. No other recipe gets it.
- **The auxiliary** links no heap code: its sources (`RA_SRC`,
  `Makefile.vmu-native-readahead:12`, and the toy suite's additions) and
  its entry (`native_readahead_aux_entry.S`) never name the heap [code]. It
  needs no switch.

### 3.8 What stays the same

- **Without the switch,** every touched source preprocesses to the same
  code. The CD music recipe without `TOY_HEAP_V201` gives H2-A's bytes
  (`a9b589d4…`).
- **Other readers,** unchanged and not in the ZIP: the installed New
  `f8807cb16561`, Test 84's `4abc63b0cc58`, the Standard physical reader,
  the disc readers and the 24 Windows CE recipes. None carries `KUIXRL01`
  except the CD music reader, so none can publish the bit.
- **The other routes:** Virtual VMU On, CD music Off and the Standard route
  decide as today.
- **The CD music reader's other games:** as today, except that after a
  free(NULL) R5 holds the saved mask instead of the caller's value (3.6
  item 2), on TAIL32 and DIRECT32 programs alike. POD SpeedZone is the
  console control (7).
- **The 31 other E1 programs:** after the rule, the 2.01 scan finds their
  allocator, but a later check still refuses them, with today's text: 15
  at the exit check (group B), 2 at the pool rule (group C: Jeremy
  McGrath's 10 KiB pool), 5 at the controller check (group D: no layout
  rule), 9 at the start-up call or slot (group E) [count].
- **The restart rows** (UT, H1, H2-A, S): unchanged. No 2.01 program binds
  one.

### 3.9 Room

| Module | Free today | The rule | Rule |
|---|---|---|---|
| Worker code and constants | 15 bytes [count] | about +4 [estimate: one object] | Fits |
| Worker data, bss | 19 and 4 bytes [count] | 0 | – |
| Worker stack | 0x7C0, worst callback 1,608, margin 376 [count] | 0 | – |
| Stage | 177,624 bytes below 0x8CF00000 [count] | about 0.5 to 1.2 KB [estimate] | Fits |
| Auxiliary | 2,600 bytes in its front page | 0 | – |

- [count] The worker today: `.text` 0x8C100050 + 0xBF54, read-only data to
  0x8C10CA50, `.data` at 0xAC10CA60. A 32-byte move trips the link's
  assertion (`vmu_native_performance.ld:52`).
- **If the linked worker's `.data` moves, stop and ask the owner** before
  taking room anywhere. The fallback named by the reader's study: the stack
  from 0x7C0 to 0x7A0 (margin 344), with its own defsym as
  `DRIVER_RESTART`'s (toy suite :1119).
- The stage's growth changes nothing for K-UI: the highest 2.01 pool
  begins at 0x8CCDE420, and none meets the stage [count].

## 4. Commits

One behaviour change, in two source commits that are delivered only
together, then a record:
1. **The reader's side:** the shared record form (3.3, except K-UI's
   parts), the stage (3.5), the worker (3.6), the entry and recipe switch
   (3.7), with their host tests. Nothing produces a family-5 record yet.
2. **K-UI's rule:** the 2.01 scan, the builder's argument, the gate,
   admission, key, log, `.nvr` guard and `Makefile.dc` (3.2, 3.4), with
   their host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the evidence and the delivery record, in docs-only commits.

Before the build: run `python3 tools/check_gui_lines.py` from the clean
checkout and merge any line it names; merge current Main if it moved
(AGENTS.md, "VGA in native reader tests"); and check that the reader's
build inputs otherwise equal H2-A's.

## 5. Checks for the build

These and no more. No mutation testing, by the owner's word of 8
December. The originals are read in place, never committed.

1. **Records over the 426,** K-UI's production code in three states:
   - switch off, and switch on with a reader without the bit: 426 of 426
     equal round D-1's `corpus-on.json`;
   - switch on with the bit: records 164 → 194 (so far counted with the
     trial's scanner; this check counts them with the production code).
     The 30 new ones are E1's: 28 for the CD music reader and 2 refused by
     the pool rule; all kind 1, none tail, none with a rule layout; 2
     through the data-word proof (Test Drive Le Mans, Le Mans 24 Hours).
     Every other row is equal, record digest included;
   - each new record replays in the new decoder and encodes to the same
     wire. The decoders without the switch (the installed K-UI's and the
     readers') refuse each one at `heap_schema`;
   - the stage's own scan finds no allocator in each of the 59;
   - `KUI_NATIVE_TAIL_HEAP_PROOF` is 1 in both new decoders, read from the
     build (3.1).

   The runner is round D-1's `docs/evidence/cdda-d1-round/d1_gates.c`. In
   the switch-on states its `build_layout` call (:81-82) passes `heap_v201`:
   false without the bit, true with it. Its heap and release columns (:64
   and :70, with its copy of the reviewed release head, :24-36) keep
   today's values for the 59; only the record columns change.
2. **The 2.01 tables on the originals** (the production C):
   `bottom_code_valid` passes all 59 with them and none of the other 367;
   the reviewed tables still pass the 175. Four targeted refusals, each
   refused by K-UI's scan and by the stage: one changed fixed word in
   allocate, one in release, one role literal changed, and `6703` in a 2.01
   head.
3. **The allocator steps with each game's own code.** A 2.01 execution
   proof modelled on `tests/test_vmu_native_heap_direct_execution.py`: the
   stage's sequence (`probe_stage.c:611-634`) with the game's own allocate
   and release, for the 28 programs K-UI makes ready. The placeholder lands
   at begin + lease + 64 and the payload at begin + 32; the mask and the
   stack come back.
4. **The release hook, linked.** `tests/test_native_heap_restart.py` (its
   linked hook copy, `_load_worker` from :263, which asserts that the
   handler follows the hook) with `tests/native_heap_restart/harness.c`,
   extended:
   - a 2.01 release (Ms. Pac-Man's own code) through the linked hook, at
     mask 0 and 15, with a pointer and with 0: the mask comes back, and the
     free list equals the game's own release;
   - the reviewed cases as today. If a case compares R5 after a free(NULL),
     its expected value changes under the switch only;
   - as H2-A's check 5, with the originals as H2-A supplied them:
     `tests/test_native_heap_start.py` (H2-A's start rows) and
     `tests/test_native_heap_routine.py` (H1's routine rows), which run the
     release hook from the built worker, on the new build and on the
     control (the same recipe without `TOY_HEAP_V201`); and S's
     `make -f Makefile.vmu-native-toy-suite native-driver-restart-host-tests`
     as it stands (it does not run the release hook). None skipped.
5. **The worker's host build:** the row admits (5, 3), and refuses (5, 1),
   (1, 3), allocate at +0xE2, an unaligned initializer and a dispatch cell
   that is not sentinel−4. The free check accepts a 2.01 lease with the new
   hook.
6. **K-UI's gate** (`tests/test_games_native_cache.c`, an `allocator_tests`
   modelled on `layout_rule_tests`, :1526-1573):
   - no record: today's text;
   - a reader publishing 0x3F: not asked;
   - with the bit: READY, the log line, only the 2.01 key, read back;
   - withdraw value 0: no 2.01 scan, the 2.01 keys not read, today's result
     (as `layout_rule_tests`' switch-off case, :1549-1553); a family-5
     record planted under the plain key: READER_TOO_OLD;
   - Virtual VMU On: not asked;
   - Jeremy McGrath: the log line, then the pool rule;
   - the 2.01 key with the data-word proof: READY. It is not read with
     K-UI's proof switch off (`test_kui_data_word_proof=false`) or its rule
     bits dropped (`test_kui_exit_rule_bits=0`); each gives today's result,
     as the data-word and layout-rule tests do (:1463-1472, :1549-1559);
   - a 2.01 record whose layout came from a rule: READY, and no
     repeat-launch record written.
7. **Standing checks:**
   - room and stack from the linked maps (the stop rule in 3.9);
   - readers byte for byte: 3.8's list. The CD music recipe without the
     switch gives `a9b589d4…`;
   - K-UI's objects against `945f4e0a836c` rebuilt: only the objects this
     spec changes differ, besides the build text;
   - the existing tests. `tests/run_native_exit_rules.sh` gets a fifth state
     with the switch. The four existing states keep their counts
     [record: D-1's `host-tests.txt`]:
     - off: launch check 150,093, hints 1,688;
     - forms: launch check 150,093, hints 1,802;
     - rules: launch check 151,908, builder 12,070, exit rules 82,026,
       island proof 3,291, hints 1,802;
     - layout: launch check 152,120, layout rules 2,503, builder 12,608,
       exit rules 82,026, island proof 3,291, hints 1,802;
     - CD music routes 96 and 94.

     In the fifth state the high-bits test
     (`tests/test_games_native_cache.c:1350`, `0xffffffc0`) publishes bit
     31, so its key reads change in that state only;
   - also the heap, bottom-code, heap-bottom, codec, resolution-cache,
     builder and hint tests, and `stack_depth.py`;
   - the placement tests under the switch too: build
     `tests/test_vmu_native_stage_placement.c` and
     `tests/test_vmu_native_stage_bottom.c` a second time with
     `-DKUI_NATIVE_HEAP_V201=1` (a second line in
     `Makefile.vmu-native-compat`'s `native-placement-host-tests`). Each
     oracle then admits (5, 3) with the reviewed footprint (sentinel−4 for
     0x34 bytes, the table for 8). The boundary sweeps run also on a (5, 3)
     fixture whose sentinel and table are RAM addresses, so each byte of
     the sentinel−4 span and of the table crosses both stage bounds. The
     existing family sweeps keep their fixture, whose table is 0;
   - `tools/check_vmu_native_readonly.py` stays as it is: it checks only the
     read-only worker, which does not get the switch, and it refuses this
     reader's worker. Check 4 alone checks the changed hook;
   - `tests/test_native_stage_discovery_scope.py:290-293` pins
     `vmu_native_heap.c` and the bottom-code file. The heap pin is already
     stale [count]; refresh both with this change;
   - two tests already fail at `8330abda` and are not gates here:
     `tests/test_toy_test_switches.py`, for six shared sources; and
     `tests/test_vmu_native_heap_scan_work.py` (in `make test`), which wants
     one `struct kui_vmu_native_heap h={0};` in `vmu_native_heap.c` and
     finds two (:170, :889) [count]. A 2.01 scan written the same way adds
     a third;
   - the reader's VGA: `make test-game-vga` and
     `tools/check_native_test_vga.py`;
   - the reader's package, as H2-A's check 6:
     `python3 tools/runtime_package.py verify` on the new reader, and
     `tests/test_stage_hook_putback.py`, `tests/test_stage_tv60.py` and
     `tests/test_stage_memory_fit.py`, each with `--build` on the new build;
   - the record: `xrl.c` (`docs/evidence/cdda-data-word-round-2`, as H2-A's
     `build.sh:68` runs it), built with `-DKUI_NATIVE_HEAP_V201=1
     -DKUI_NATIVE_HEAP_V201_ALLOWED=1` and changed to expect: the new
     reader publishes 0x8000003F; K-UI allows it 0x3F as the combined
     reader and 0 as another module; `heap_v201` is true for the combined
     reader only;
   - production routing on the actual programs: K-UI's launch check built
     as `games_retail.o` is built (`Makefile.dc:279`, 282-287 and 291-294)
     plus `-DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_HEAP_V201_ALLOWED=1`, run
     over the 59 originals as the CD music route (combined reader, Virtual
     VMU Off) with the packaged reader: 28 READY and 31 with today's text.
     The count is over programs; the track map is separate (Rogue Spear).
     `make test-games-native-cdda-route CDDA_READER_MODULE=<packaged>`
     stays as today's synthetic route check: it builds with none of K-UI's
     rule switches, so it cannot reach the 2.01 path;
   - the K-UI package, as round D-1's `gui.sh` (:17-24):
     `python3 tools/runtime_package.py verify runtime.kui`; `boot.kui`
     byte-equal to `runtime.kui`; `python3 tools/stage_distribution.py
     --output <stage>`, then `--verify-gui runtime.kui --stage <stage>`,
     with every Standard manifest check passing; the inventory records
     engine revision 3;
   - `python3 tools/check_gui_lines.py` from the clean checkout;
   - the reader-inputs record (`tests/test_stage_distribution.py`).
8. **One independent review** of the diff, at medium effort, on the
   session model.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with the K-UI and reader
builds:
`KUI-CD-Music-Allocator-201-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`, the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `KUI/SURVEY/STREAM.TXT`, blank (100 slots, a new ID, from
  `tools/toy_survey.py blank`), as round D-1's (`cdda-d1-round.md:72`);
- `CONTROL/KUI/boot.kui` and `CONTROL/KUI/runtime.kui`: `945f4e0a836c`, to
  go back. From round D-1's delivered archive, or rebuilt at `945f4e0a` by
  its recipe, and checked against SHA-256 `61698c30…3eada6`
  (`docs/evidence/cdda-d1-round/package-INVENTORY.json:20`), with a copy
  kept in this round's evidence, as D-1 kept its control;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `201d5199b434`, to go
  back, from `docs/evidence/cdda-h2a/retail-native-cdda-201d5199b434.kui`
  (SHA-256 `a9b589d4…`);
- the README, the changed/retained inventory and the sums.

Not in it: KUPs, banks, selection records, settings, cards, saves, games,
and every other module.

The README's first step: confirm that the Diagnostics first line names the
new K-UI build (no photo). Both halves must be copied: either one alone
changes nothing for these games. Record the K-UI as `installed` in
`docs/gui-lines.json` when it is delivered.

## 7. Console round

Background loading On - New (X), CD music On, Virtual VMU Off, a cold boot.
A real VMU in port A if the game saves.

| Order | Disc | What to do | Why |
|---|---|---|---|
| 1 | Ms. Pac-Man Maze Madness (US) | Into a maze; play a few minutes; save the report while music plays | The cleanest of the 28: no restart, 15 tracks, MANATEE 2.02.04 (a build never run on the console) |
| 2 | Freestyle Scooter (PAL) or Speed Devils Online (PAL) | Into a run or a race; play a few minutes | AUDIO64 1.90f.2 with 8 or 9 tracks. Speed Devils Online also answers whether a race loads beside the lease |
| 3 | Star Wars Episode I: Jedi Power Battles (either) | Into a level; play five minutes or more | Its pool is the smallest of the 28 (5.58 MB), so the lease weighs most |
| 4 | POD SpeedZone, as the control | A race with music, as before | The reviewed TAIL32 allocator through the changed hook |
| 5 | KOF Dream Match 1999 (US, T3101N), the second control | A match with music, as before | The reviewed DIRECT32 allocator through the changed hook (the R5 change): a DIRECT32 record already heard playing [record]. Required: the owner's go-ahead, 9 December 2026 |
| Optional | Aqua GT (PAL) | Play until a page or a game over | When its whole start runs again |

Bring back `KUI/SURVEY/STREAM.TXT` as it is after the session: its slots
name the reader that ran, which is checked before any result is read.

Optional, if easy: `KUI/apps/games/launch-timing.txt` right after
Ms. Pac-Man's first launch, and again after its second. Only a first launch
runs the new scan; a repeat launch reads the 2.01 key. The file keeps the
last launch only.

**Expected** [inference]:
- each of 1 to 3 starts and plays with no page;
- Ms. Pac-Man's music plays (about an even chance at the first run, by the
  base rate in section 8);
- Jedi Power Battles plays silent: its one track is not game music;
- POD SpeedZone and KOF Dream Match 1999 as before;
- Aqua GT plays until its whole start runs again, then page 0x100.

**The decision it answers.** Do the reader's hooks hold on syMalloc 2.01
in play: the lease from the pool, the release hook with R5, the stage? If
yes, the rule stays, and each game that still fails is its own cause.

**Reading a stop:**
- **K-UI's text "Only standalone New can take this game…" before the
  bootstrap:** K-UI made no record. First check that the Diagnostics line
  names the new K-UI, and that the new reader file is in place. If the scan
  ran and a later check refused the game, Diagnostics may show the 2.01 log
  line with the refusal [inference, 3.2 Log].
- **"NO MATCHING NATIVE CACHE - SCANNING", then a phase-2 page:** the
  record did not replay, and the stage's own scan does not know 2.01.
- **Page 6 with 0x63 or 0x61:** the stage's code tables refused this
  game's allocator.
- **Page 6 with 0x64:** the budget step did not take the empty plan.
- **Page 6 with 0x60 or 0x62:** the allocator steps.
- **Page 9 with code 5:** the release head check after arm.
- **0x30 in play:** the free check, at a free.
- **0x100 at a heap start:** the game started its heap again: expected for
  Aqua GT and 102 Dalmatians when their whole start runs again.
- **A hang with no page:** first
  [lease-starves-pool.md](lease-starves-pool.md). Then the release hook's
  mask: a wrong mask hangs or misbehaves with no page.
- **Music stops but play goes on:** the playback page's reason, as before.

## 8. The estimate

### 8.1 The base rates

From the console records ([base-rates.md](evidence/cdda-e1-spec-2026-12-09/base-rates.md))
[count, record]:
- 27 discs were newly admitted by K-UI rules since Test 91 and run with
  CD music On. At the first run, 18 ran: 8 with music, 9 asking for no CD
  track, 1 silent. 9 stopped.
- Leaving out the stops of kinds this spec counts separately (a heap or
  driver restart: Heisei, Speed Devils US; UT PAL's stack at the top of
  RAM, from a routine in no other program; a launcher: UT US), **18 of 23
  ran at the first run (78%)**. The other five stops: the pool's placement
  and then the lease starving the pool (Sakatsuku 1 and 2), the lease at a
  race load (Speed Devils PAL), and games that fail with CD music Off too
  (Kanon, Monaco).
- Of the 17 not seen to ask for no CD track (27 less the 10 that asked
  none), **8 played at the first run (47%) and 11 in the end (65%)**. 8 of
  the 17 stopped at the first run before any request was seen (3 of them
  played later); of the 9 that ran, 8 played and 1 was silent for want of
  ports. Seven of the 8 first-run plays were MANATEE games; Toy Racer
  carries both drivers. The 9 stops took 16 more console runs.
- No disc of group A with one to three tracks or a short track has been
  heard playing (50 discs); 10 of them ran and asked for no CD track.
- No rule's own mechanism stopped a game in those rounds: every stop was
  outside the rule [record].

### 8.2 The 28, game by game

[count, record, program, inference]. The tracks, sectors and pools are in
the evidence's `discs-e1.json`; the sound drivers in
`docs/evidence/cd-audio-corpus-2026-11-20/games.json` (`driver_family`,
`driver_instances`). The other programs on each disc were read [program]
and are not stored.

| Game | Discs | CD audio | Sound driver | Known risk | Plays with CD music On | Music heard |
|---|---|---|---|---|---|---|
| Ms. Pac-Man Maze Madness | 1 (US) | 15 tracks | MANATEE 2.02.04 (unrun) | none known | Likely | Likely |
| Freestyle Scooter | 1 (PAL) | 8 tracks | AUDIO64 1.90f.2 | none known | Likely | Possible |
| Speed Devils Online | 1 (PAL) | 9 tracks | AUDIO64 1.90f.2 (MANATEE.DRV also on the disc)<br>*Corrected 25 December 2026:* the disc that ran was the US one, T17718N. This file is only its launcher. The game itself is `SDO.BIN`, with a pool of 13,590,112 bytes and the MANATEE driver, and K-UI refuses it today ([study](cdda-speed-devils-online-study.md)). | Speed Devils, its forerunner, is shelved: fix 5b cleared the lease at a race load, but its second mode change wiped the reader's SCI entries (no music), and its Select pictures were garbled. This program shows no controller restart; whether it wipes the SCI entries is not read | Uncertain | Possible |
| Aqua GT | 1 (PAL) | 7 tracks | AUDIO64 1.90f.2 | the whole start runs again (shape 3), with no 2.01 row | Until that start | Possible until then |
| Soldier of Fortune | 1 (PAL) | 2 tracks (20,780 sectors) | AUDIO64 | its boot names a 1.8 MB `SOF.BIN`: perhaps a loader | Uncertain | Uncertain |
| Alone in the Dark: The New Nightmare | 3 | one track (78 s; US: spacer) | MANATEE 2.02.04 | none known | Likely | No |
| Army Men: Sarge's Heroes | 3 | one track (78 s; US: spacer) | AUDIO64 | none known | Likely | No |
| Chicken Run | 3 | one track (72 s; US: spacer) | AUDIO64 beside the MIDI/DA hybrid | none known | Likely | No |
| Frogger 2: Swampy's Revenge | 1 (US) | one track (78 s) | AUDIO64 | none known | Likely | No |
| MTV Sports: Skateboarding | 2 | one track (78 s; US: spacer) | MANATEE 2.02.04 | none known | Likely | No |
| Star Wars Episode I: Jedi Power Battles | 2 | one track (78 s; US: spacer) | AUDIO64 | none recorded; its pool is the smallest, 5.58 MB (lease 5.2% of it) | Likely | No |
| The Grinch | 2 | spacer | AUDIO64 | none known | Likely | No |
| 102 Dalmatians | 3 | spacer | AUDIO64 | the whole start runs again (shape 3) | Until that start | No |
| Le Mans 24 Hours / Test Drive Le Mans | 2 | spacer | AUDIO64 and the hybrid on the disc (loader) | the boot file is a Ginsu loader | Not expected | No |
| Looney Tunes Space Race | 1 (PAL) | 13 tracks | AUDIO64 and the hybrid on the disc (loader) | the boot file is a Ginsu loader | Not expected | No |
| Rogue Spear | 1 (PAL) | 94 tracks | AUDIO64 on the disc (loader) | over the reader's track map; also a loader | Refused before launch | No |

Notes:
- **One track of 72 to 78 seconds.** A track of the same length, 5,875
  sectors, is on six discs of five games: the PAL discs of Alone in the
  Dark (two), Army Men, MTV Skateboarding and Jedi Power Battles, and
  Frogger 2's US disc. Chicken Run's two PAL discs carry 5,392 sectors. The
  US discs of the first four, and of Chicken Run, have a 451-sector spacer
  in its place [count]. That points to layout padding rather than game
  music [inference], though a lone track can be music (Sakatsuku's one 70 s
  track plays in its opening). Earlier records counted Frogger 2's as real
  audio (`library-compat-table.md:118`); either way, no record says a game
  plays it.
- **Loaders.** Each boot file is a 105 to 165 KiB Ginsu program, beside a
  `GINSU.INI` and a 2.2 to 3.2 MB program on the disc (`LEMANS24.BIN`,
  `SPACERACE.BIN`, `RELEASE.BIN`) [program]. Le Mans is a recorded loader
  (`library-compat-table.md:72, 121-128`) [record]; Looney Tunes and Rogue
  Spear show the same signs [inference]. K-UI's proofs see only the
  loader, and the reader's binding goes stale at the hand-over [record].
  Their pools begin above each loader, at 8C054180 to 8C0541A0 (Rogue
  Spear: 8C096160) [count], so a 2.2 to 3.2 MB main program loaded to the
  same address would cover the lease at the pool's bottom, as UT US's
  launcher did [inference]. On the console, UT US's launcher restarts the
  game, and Quake III fails even with CD music Off [console].
- **Rogue Spear.** Discs with more than about 80 tracks do not fit the
  reader's track map, and K-UI refuses them before launch (Test 91's README;
  Yamazaki on the console, `cdda-data-word-round-2.md:162-163`) [record].
  Not run again under `945f4e0a836c`.
- **Shape 3.** With the 2.01 initializer known, the stops study's
  detectors find the whole start again, heap included and with no guard,
  in Aqua GT and 102 Dalmatians [count]. The sizing study's "shape 2" for
  these four is corrected here. When those starts run in play is not
  known: Doraemon's needed a soft reset, UT's ran at each level change.
- **Sound drivers.** Every disc that a rule admitted and that played at
  its first run carries MANATEE (Toy Racer carries AUDIO64 too); the US Toy
  Commander (AUDIO64) played at its first run only with its own slot rule.
  AUDIO64 games took several rounds (the PAL Toy Commander eight, Spec Ops
  US two) [record]. Chicken Run's discs, Le Mans and Looney Tunes
  carry the MIDI/DA hybrid beside AUDIO64 [program]; if the hybrid is the
  one that runs, the reader stays silent [inference].
- **Whether each game asks for CD audio** could not be settled from the
  programs: in every one the play calls are reached only through the disc
  library's shared function table [program].
- **No console record exists** for any of the 16 games under any reader
  [record].

### 8.3 The count

| | Games | Discs | Basis |
|---|---:|---:|---|
| Pass K-UI's program checks with CD music On | 16 | 28 | [count: the trial's scanner, a stand-in until check 1] |
| Refused at launch on the track map: Rogue Spear | −1 | −1 | [record] |
| Loaders, not expected to play | −2 | −3 | [record, inference, console] |
| Left | 13 | 24 | |
| Of them, no recorded failure cause | 9 | 18 | at 78%: about 7.0 games, 14.1 discs |
| Of them, an open risk (Speed Devils Online, Soldier of Fortune) | 2 | 2 | at 78% × ½: about 0.8 game, 0.8 disc |
| Of them, shape 3 (Aqua GT, 102 Dalmatians) | 2 | 4 | at 78% × ½ (when its start runs is not known): about 0.8 game, 1.6 discs |

Method: the rows with no recorded failure cause at 18 of 23; the
open-risk and shape-3 rows at 18 of 23 times one half. 7.0 + 0.8 + 0.8 =
8.6 games; 14.1 + 0.8 + 1.6 = 16.4 discs.

**Playable with CD music On: about 9 games (6 to 13), about 16 discs
(about 12 to 24)** [estimate].
- Low end: 6 games and about 12 discs (9 to 15, by which games stop).
  Three of the nine stop, as a third of the 27 did at the first run (at
  78%, a one-in-three case: P = 0.31), and the four risky games all fail.
- High end: 13 games, 24 discs: all that launch.
- Counting Le Mans 24 Hours and Test Drive Le Mans as two games, the count
  that passes K-UI's checks is 17.

**Music you can hear: about 1 to 2 games at the first run, about 2 to 3
after fix rounds (0 to 5)** [estimate].
- The five candidates with game music on CD: Ms. Pac-Man, Freestyle
  Scooter, Speed Devils Online, Aqua GT and Soldier of Fortune.
- By the base rate, 47% at the first run and 65% in the end, with the
  three risky candidates (Speed Devils Online, Soldier of Fortune, Aqua GT)
  at one half, as in the playable count: about 1.6 and 2.3. Every
  first-run play in the base was on a disc that carries MANATEE, and four
  of the five candidates are AUDIO64, so the first-run figure leans low.
  Ms. Pac-Man is the most likely.
- The discs heard playing would go from 24 to about 25 or 26 after the
  first runs, and to about 26 or 27 in the end.

**The rest have nothing to play.** Of the 9 games expected to run, about 7
carry no game music on CD. For them the rule saves turning CD music Off
before each launch; it adds no music.

**What the estimate leaves out:**
- **The round-wide risk:** a mistake the host checks missed would stop all
  27 the same way: in the release hook's mask, with a hang and no page; in
  the stage's new steps, with a page (6 with 0x60 to 0x64, or 9 with 5).
  That costs one fix round, not 27 losses. Earlier rule rounds never
  stopped on their own rule [record], but this rule, unlike them, changes a
  hook that runs at every free.
- **Follow-up rounds** for the known risks:
  - 2.01 restart rows for Aqua GT and 102 Dalmatians, if their starts run
    in play. That needs a 2.01 order in `native_restart_init_holds` and a
    return of initializer+0x42 in step 3a, then a row per program;
  - Speed Devils Online, if a race stops: first
    [lease-starves-pool.md](lease-starves-pool.md); if races run with no
    music, whether its mode change wipes the reader's SCI entries. Speed
    Devils, its forerunner, stopped as each race loaded for the lease until
    fix 5b let its races load; it is shelved for another cause: its
    second mode change wipes the reader's SCI entries, so no music plays
    ([shelved.md](shelved.md));
  - MANATEE 2.02.04, if Ms. Pac-Man is silent: the report's rows first;
  - the loaders: no lever today.
  - By the base rate, about 1 to 3 rounds after this one.

## 9. Not measured

Left unmeasured, by the owner's rule on usage:
- **Any console run** of the 16 games, with any reader, or with CD music
  Off.
- **Per game:** whether it asks for CD audio at all; whether a 72 to 78 s
  track is music; which driver runs where AUDIO64 and the MIDI/DA hybrid
  sit together.
- **The discs of several programs:** what `GINSU.INI` names; what
  Soldier of Fortune's `SOF.BIN` and Army Men US's `AMDEMO.BIN` are.
- **When** Aqua GT's and 102 Dalmatians' whole starts run in play.
- **Speed Devils Online's** race load against the lease, and whether its
  mode changes wipe the reader's SCI entries.
- **The records of the 2.01 scan as specified** (family 5, layout 3,
  whole-module tables, the +0xFC load): the 30 records and the 28 for the
  reader were counted with the sizing study's trial scanner (TAIL32 and
  DISPATCH2 shapes, no whole-module check). A stricter scan can only find
  fewer; check 1 counts them with the production code.
- **The R5 change on a DIRECT32 program:** no console control in this
  round (64 of today's 164 CD music records), unless the owner adds the
  optional row in section 7.
- **The allocator, beyond what section 1 read:**
  - whether any 2.01 program installs its own table through the helper at
    +0x48, starts its heap again, or frees from an interrupt;
  - its calloc and realloc (table entries 2 and 3), read in one program of
    each build only.
- **The worker's real link:** the +4 bytes come from one object.
- **The R5 change after a reviewed free(NULL),** argued from the calling
  convention, not measured over callers.
- **The time of K-UI's extra scan** at a first launch, and of the up to two
  extra key reads at each launch that misses today's keys (a repeat launch
  of the 28 included).
- **MANATEE 2.02.04:** never run on the console.
- **Rogue Spear's refusal:** from Test 91's README and Yamazaki, not run
  again under `945f4e0a836c`.
- **The host model** is a minimal SH-4 interpreter; K-UI's lease checks
  ran in a trial copy on a synthetic pool. The build's checks run the
  production code.
- **This document has one review workflow** (see the status at the top);
  no other independent review.

## 10. Model and effort for each next step

| Step | Model and effort | Ultracode |
|---|---|---|
| This spec | Done on Opus at max effort | On (the owner's setting) |
| The build: two source commits and checks 1 to 8 | Opus (the session model), high effort | Off |
| Package and records | Opus, medium effort | Off |
| Reading the console result | Opus at medium effort if as expected; the strongest model at max if it fails. **That runs on Fable and uses the owner's Fable usage: ask first** | Off |
| Optional: when Aqua GT's and 102 Dalmatians' starts run, then 2.01 restart rows | The read: Opus, medium. The design: the strongest model at max, **on Fable, using the owner's Fable usage: ask first**. The build: Opus, high | Off |
| Optional: an independent review of this spec beyond the one done | The strongest model at max, one reviewer, **on Fable, using the owner's Fable usage: ask first** | Off |
