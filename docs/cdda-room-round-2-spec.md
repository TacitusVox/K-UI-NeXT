# Room round 2 (spec): room in the CD music reader's worker

Status: **spec, written 9 December 2026. Nothing built for delivery,
nothing run on the console.** Documentation only: no source file changed,
nothing committed by this step. It is step 1.2 of the
[roadmap](cdda-finish-roadmap.md) (Room round 2). The owner approved it on
Opus at max effort, ultracode off. The reader is
`KUI/apps/games/retail-native-cdda.kui`. The installed K-UI is
`2ef39f4e2f3c` ([gui-lines.json](gui-lines.json)).

Labels: [build] measured in this study's rebuild of the reader
`116aa23527c4`, which matched the delivered file byte for byte; [code] read
in the source; [count] arithmetic on measured numbers; [record] taken from
another record; [estimate]; [inference] reasoned, not measured.

Evidence: [evidence/cdda-room-round-2/](evidence/cdda-room-round-2/), the
scripts and their outputs (listed at the end). No game bytes, no module
bytes.

## Short answer

- **The worker has 4 bytes of room** [build]. Its variables end 4 bytes
  below its stack. Its code can grow 11 bytes before its data moves. Its
  stack is 4 bytes over its floor [record].
- **The move: three buffers that are never alive at the same time share
  one 4 KiB block** [code, build]:
  - `captured`, 4,096 bytes: the worker's copy of the game's Maple chain.
    Only `chain()` uses it, during play.
  - `issued_chain_storage`, 4,096 bytes: the report's workspace. Only the
    report uses it, once play has ended for good.
  - `protected_ranges`, 512 bytes: a list that arm hands to one check.
    Only arm uses it, before any hook is in place.
- **Room after it: 4,612 bytes, 4,608 more than today** [count: today's
  link map placed again without the two objects; the build confirms it].
- **Worker only.** One switch (`TOY_CDDA_SHARE`), one source file
  (`src/loader/vmu_native_passive.c`), the worker's variables only. The
  stage's code, the auxiliary, both low readers and K-UI keep their bytes.
  The map, the shared state and the lease keep their places [inference
  until built].
- **No page moves this round.** Test 103 moved a page to give the
  auxiliary room. The auxiliary still has 2,600 bytes free in that page
  [build]. The worker gets more from this one move than a page would give
  it, and nothing crosses between parts.
- **It covers the planned rules** as estimated: about 1.0 to 2.6 KB of
  worker bytes for Phase 3 [estimate]. About 2 KB is left for stops and
  fixes.
- **One console round, controls only:** POD SpeedZone (US), KOF Dream
  Match 1999 (US) and Toy Commander (PAL). Nothing is expected to change.

## Baseline

| Part | Build | File | Source |
|---|---|---|---|
| CD music reader | `116aa23527c4` (low keep) | 363,232 bytes, SHA-256 `43bc1b89ed69…`, payload CRC `CFA8F7E1` | [record](freestyle-low-keep-spec.md) |
| Its worker | E1's `36d3b303a1cd` with the build label changed | | [record](freestyle-low-keep-spec.md), as built, item 6 |
| K-UI | `2ef39f4e2f3c` | | [gui-lines.json](gui-lines.json) |

**Why `116aa23527c4`.** Every report of the class launch (9 December)
names it [record: [class launch](cdda-class-launch-result.md)], so it is
the reader the card ran last. Its worker is E1's. This study rebuilt it and
matched it byte for byte. E1's file was not rebuilt here. The owner may
prefer E1's file now that Freestyle is shelved ([shelved.md](shelved.md)).
Then the same commit builds on E1's recipe without `TOY_LOW_KEEP=1`, and
`CONTROL/` holds `36d3b303a1cd`. The worker's bytes are the same either way,
label aside [record].

**How it was measured** [build]:
- The source at `0f1b986c`, this branch's head at the time, exported with
  `git archive`. Its build inputs equal `116aa235`'s: `git diff --stat
  116aa235 HEAD -- include src Makefile* tools` is empty.
- The SH toolchain in the tree (`.deps/sh-elf`, gcc 15.2.0).
- E1's make line plus `TOY_LOW_KEEP=1`, at `BUILD_ID=116aa23527c4`
  (`build.sh`).
- The result: 363,232 bytes, SHA-256 `43bc1b89ed6928e9…a7363031`. That is
  the delivered file.
- Then `sh-elf-readelf`, `sh-elf-nm` and `sh-elf-objdump` on
  `native-worker.elf` and `native-ra-aux.elf`, and the link maps
  (`measure.txt`).
- One detail: an export has no `.git`, and `tools/record_build.py` asks git
  for the head. A shim answered with the exported revision
  (`git-shim.sh`). That script writes a side record, not module bytes.

## The worker today [build]

The worker's span is 0x11000 bytes (69,632) at the lease's start. It is
linked at 0x8C100000 (code) and 0xAC100000 (data). The stage relocates it.

| Part | From | To | Bytes | Room before something moves |
|---|---|---|---:|---|
| Exports | AC100000 | AC100050 | 80 | — |
| Code | 8C100050 | 8C10BFA0 | 49,488 (0xBF50) | — |
| Read-only data | 8C10BFA0 | 8C10CA54 | 2,740 (0xAB4) | 11 bytes; then the data moves 32 |
| Data | AC10CA60 | AC10CA6C | 12 | 19 bytes; then the variables move 32 |
| Variables | AC10CA80 | AC110840 | 15,808 (0x3DC0) | 4 bytes: the last object ends AC11083C |
| Stack | AC110840 | AC111000 | 1,984 (0x7C0) | none (below) |

- The code is 180 functions. The largest are
  `kui_vmu_native_layout_bind_checked` (3,740 bytes),
  `kui_toy_cdda_output_heartbeat` (3,296), `kui_vmu_native_runtime_check`
  (2,644), `kui_vmu_native_passive_complete` (2,400),
  `kui_vmu_native_passive_arm` (2,260) and `report` (1,784).
- The variables are reached at uncached addresses (AC…); the code and the
  stack at cached ones (8C…) [build, code].
- Code, data and variables draw on one pool. If the code grows more than
  11 bytes, the variables pass the stack's start and the link stops on its
  own assertion [code: `src/loader/vmu_native_performance.ld` line 52,
  which the worker's script `toy_cdda_page_worker.ld` includes through
  `vmu_native_background_compact.ld`].

**The variables, largest first** (`refs.txt`):

| Object | Bytes | Code that names it |
|---|---:|---|
| `captured` | 4,096 | `chain` only |
| `issued_chain_storage` | 4,096 | `report`, `toy_report_format`, `kui_vmu_native_persistent_sd_transaction` |
| `config` | 2,368 | 15 functions; arm copies the stage's config into it |
| `kui_toy_cdda_mail` | 1,312 | the card heartbeat, the report |
| `chain_frames` | 640 | `chain`, the completion |
| `lifetime_plan` | 616 | arm, the release and restart checks |
| `protected_ranges` | 512 | `kui_vmu_native_passive_arm`, `protect_range` |
| `live_plan` | 456 | arm, the submit, the completion |
| `hook_witness` | 384 | arm's hook check, `installed_hooks_valid` |
| `kui_toy_cdda_output` | 348 | the CD music output |
| 18 others and alignment | 980 | |

**The stack** [record, build]:
- 1,984 bytes. The stage writes 16 guard words (64 bytes) at its bottom.
- The deepest path is the split submit down to
  `kui_vmu_native_layout_bind_checked`: 1,608 bytes as `stack_depth.py`
  counts it on this build (`stack-depth.txt`). Unreal round 2's record
  counts the indirect callback too: 1,660
  ([record](cdda-unreal-round-2-delivery.md)).
- 1,984 − 1,660 − 64 = 260 bytes above the guard words. The floor is 256,
  so it passes by 4 bytes [record: [D1-S](cdda-d1-s-delivery.md)].
- So the stack gives nothing. A rule that makes that path deeper needs
  stack first.

**How the room went** [record]. Test 103 left 1,728 bytes. Later rounds
also took 1,088 bytes from the stack: 0xC00 to 0x900 in Unreal round 2, and
0x900 to 0x7C0 in D1-S. H2-A left none
([record](cdda-h2a-delivery.md)). That is about 2.8 KB in about ten
rounds. Two rounds left things out for room: the DRIVER RESTARTS row, and
Unreal round 3's grouped refusal codes.

## The auxiliary and the stage today [build]

| Part | Used | Free |
|---|---:|---:|
| Auxiliary front page (8C420000, 4,096 bytes) | 1,496 | 2,600 |
| Auxiliary header page (exports, context, variables) | 4,064 | 32 |
| Auxiliary main code (up to its stack at 8C427900) | | 348 |
| Auxiliary stack (0x700) | deepest 1,044; 1,100 with the gate; 1,776 usable | (`stack-bound.txt`) |
| Stage (ends 8CED4E88, under 8CF00000) | | 176,504 |

The stage runs only at start-up. Nothing that runs during play can live in
its room.

## What the later rules need [estimate]

Roadmap Phase 3, items 3 to 5 and 11. Each figure is the worker's part
only.

| Later work | Worker part | Bytes | Basis |
|---|---|---:|---|
| B rules: seven programs with exit code of their own; the seventh exit rule | rows in the worker's exit-shape check | 100–300 | B2 round 1 took 96 bytes for six families and a 17-row table [record: [B2 round 1](cdda-b2-round-1.md)]. The group B study: "a few dozen bytes in the stage and in the worker" [record] |
| D rules: D3, D4, D6 (W and S if taken) | layout acceptance in `kui_vmu_native_layout_bind_checked` | 150–500, and stack | The C/D study: D3 and D6 need a new reader, because its binding (that function) checks what they change; D4 is D3 plus a second root [record: [C/D study](cdda-groups-c-d-study.md)]. The function is on the deepest stack path [build] |
| Stream ports: Toy Ranger, the PAL MDK2, then the eight silent-port discs | a port rule beside the output's heartbeat; a table per program | 300–800 | Test 100's `slots()` for one program was 212 bytes, plus an accessor. A census (156) and a report row were dropped to fit it [record: [Test 100](cdda-background-test-100.md)] |
| Measuring Ms. Pac-Man's silence (a level row) and Heisei's dry ring | report rows and kept counters | 200–500 for both | Test 105's EDC row took 96 bytes of worker room [record: B2 round 1] |
| The track map over 80 tracks | none in the worker | 0 | The map is its own block after the worker [code]. It needs a layout change and K-UI's map record [record] |
| Stops and fixes met on the way | | a few hundred | About 280 bytes a round since Test 103 [record, arithmetic] |
| Fable designs F-1 and F-2 | not known | — | Their briefs ask them to state it [record] |

Phase 3 total: about 1.0 to 2.6 KB [estimate]. This round gives 4.6 KB.

Two limits that room alone does not lift:
- **Stack.** The D rules work inside the deepest path. If a rule makes it
  deeper, the stack must grow first. That is a change of its own: the
  stack's size is in the stage's checks too [code:
  `include/kui/vmu_native_passive.h`, `vmu_native_passive_stage.inc`]. Its
  bytes would come from this round's room [inference].
- **The track map.** The map is 2,172 bytes for 160 slots. It sits between
  the worker's end and the shared state, and K-UI refuses a disc that does
  not fit [code: `include/kui/vmu_native_background.h`; record]. A larger
  map needs that block to grow. One way is a later page move of the
  worker's end, as Test 103's. That would spend 4,096 of this round's bytes
  and needs a new cache check, since Test 103's cache rule fixes the
  worker's end [code]. It is roadmap item 11 (optional, 3 discs). The owner
  chooses later.

## Where room can come from

| # | Move | Worker bytes | What it touches | Risk | Verdict |
|---|---|---:|---|---|---|
| 1 | One block for `captured`, the report's workspace and `protected_ranges` (SHARE) | 4,608 | the worker's variables; one file; one switch | the three lives must never overlap; shown below from the source and the linked worker. If wrong: a stop at a chain check, or a damaged report | **chosen** |
| 2 | As 1, without `protected_ranges` | 4,096 | as 1 | as 1 | part of 1 |
| 3 | The report's workspace cut to what it uses: text 1,024, check 512, controller 1,056 (2,592 in all) | 1,504 | the variables and the report's offsets | the report's and the card write's offsets change | not needed with 1 |
| 4 | A stand-in for `config.durable`: 1,272 of the config's 2,368 bytes; arm only checks it is zero [code: lines 2014–2019] | about 1,270 | the stage-to-worker config, arm's copy, 15 users of `config` | the config is a fixed ABI (2,368 bytes, asserted) | reserve |
| 5 | Arm's own code to the stage: 10 functions, 4,092 bytes, reached only from arm (`callgraph.txt`) | about 4,000 | stage and worker: arm's work would run in the stage and write the worker's objects | the worker's own check of its inputs goes; `kui_vmu_native_lifetime_prepare`'s rule (prepare only in the final worker object) would need re-reading | reserve: the "page to the stage" form |
| 6 | Report code into the auxiliary's front page | up to about 2,600 | worker, auxiliary, new exports | calls between parts inside the report; spends the auxiliary's room | no |
| 7 | A thinner report ([room note](cdda-reader-room-note.md)) | about 3,000 | the report's format, the owner's tools | changes what the owner sends back | reserve |
| 8 | Three assembly routines nothing names (`kui_native_return_enter` 96, `kui_native_session_invalidate` 56, `kui_vmu_native_trace_irq` 14) | 166 | the hook assembly | must be proved unreached, by address too | small; no |
| 9 | The stack | 0 | — | 4 bytes over its floor | no |
| 10 | Another page from the worker's end | gives room away | layout, cache rule, low readers | for the map or the auxiliary, not for the worker | later, for the track map if wanted |
| 11 | A larger lease | any | K-UI's lease record; every game's pool | a lease already starves pools ([lease-starves-pool.md](lease-starves-pool.md)) | no |
| 12 | A page from the arena (the ring and buffers) | 4,096 | the stream's buffers | audible | no |

**Why no page move this round.** Test 103's pattern was stand-ins, then a
page moved to the auxiliary. That page was for the auxiliary, which had 15
bytes left; the worker gave up 4,096 bytes for it. Today the worker is the
part that needs room. A page toward the worker would have to come from the
auxiliary (its front page holds 1,496 bytes of code that its main code,
with 348 free, cannot take back), from the arena (audible), or from a larger
lease (K-UI and every pool). Moving code out of the worker (moves 5 and 6)
crosses between parts. Move 1 gives more than a page, inside one part.
Moves 4, 5 and 7 stay in reserve for a later round.

## The chosen move: SHARE

### The three buffers and their lives [code, build]

| Buffer | Bytes | Written by | Read by | Alive |
|---|---:|---|---|---|
| `protected_ranges` | 512 | `protect_range`, called only from arm | arm, which passes it to `kui_vmu_native_lifetime_prepare` | inside arm only |
| `captured` | 4,096 | `chain(bank,false)` at each submit | `chain(bank,true)` at the matching completion; the frames `chain` builds | from the first submit to the last completion |
| `issued_chain_storage` | 4,096 | the report: its text at +0, the card write's check at +1,024, the controller's Maple buffers at +2,048 | the same | from the report's start; the report never returns |

Why the lives never overlap:
1. **Arm comes before any hook.** The stage calls arm, checks, and only
   then patches the submit and completion slots
   (`src/loader/vmu_native_passive_stage.inc` line 578, then 622 to 631).
   `chain` runs only under those hooks. Arm refuses a second arm
   (`state.armed`) [code].
2. **Nothing keeps the ranges.** `kui_vmu_native_lifetime_prepare` clips,
   sorts and merges them into `lifetime_plan`, keeps no pointer to them,
   and requires the plan to lie apart from its inputs
   (`src/core/vmu_native_lifetime.c` lines 57 to 130). `lifetime_plan`
   stays outside the block [code].
3. **`chain` runs only during play.** Its linked callers are
   `kui_vmu_native_passive_submit`, `kui_vmu_native_passive_complete` and
   `controller_suspended`. These run only from the submit and completion
   hooks [build: the disassembly]. A completion with no pending submit
   stops (fail 8, line 2819), so a compare always follows a capture
   [code].
4. **The report is the end.** `report()` is noreturn. It is reached only
   from `fail()` and from the terminal stub. `fail()` is called only from
   code under the submit, completion, release and restart hooks [build].
   Those four entries and the terminal stub raise the interrupt mask to 15
   before any C runs (`src/loader/vmu_native_passive_hooks.S` lines 28,
   207, 306, 425, 518); the restart entry holds it to its last step
   [code]. So no hook can run `chain` after the report has begun.
5. **The card write uses the block only for the report.**
   `kui_vmu_native_persistent_sd_transaction` writes from it only when its
   context is the report's (`&config.toy_report`). In this build it
   returns −1 for anything else (lines 947 to 965) [code].
6. **No other linked code names the three** (`refs.txt`) [build].
7. **No DMA touches `captured`.** The game's Maple DMA runs on the game's
   own list; `captured` is a copy for the compare. The controller buffers
   at +2,048 are a DMA target only inside the report, as today [code].

A stop inside `chain` (the copy half made) goes to the report, which then
writes over the copy. The report never returns, so nothing reads the copy
again [inference].

These hold only where `reader_only()` is the constant true (line 372, the
suite builds). In the VMU builds, `issued_chain` is the Maple chain the
worker issues, alive beside `captured` during play (for example
`persistent_storage_guard`, lines 2282 to 2292). So the switch is refused
outside those builds, as SLIM is (line 281).

### The change in the source

**`Makefile.vmu-native-toy-suite`:** `TOY_CDDA_SHARE ?= 0`. At 1 it passes
`-DKUI_TOY_CDDA_SHARE=1` to the worker's objects only (`NATIVE_FLAGS`), as
SLIM does. It needs `TOY_CDDA_SLIM=1` (an `$(error)` otherwise). Any other
value is an error. It is written into `toy-suite-config` only when it is 1.
It does not change the test number: the report still says TEST 105.

**`src/loader/vmu_native_passive.c`:** `captured` and `protected_ranges`
become members of the report's existing union, which keeps its name and its
place. A sketch:

```c
#if !KUI_TOY_CDDA_SHARE
static uint32_t captured[TX_WORDS];
#endif
...
#if KUI_TOY_SUITE_MODE
static union {
    uint8_t bytes[ISSUED_CHAIN_BYTES];
    struct {
        uint8_t reserved[2048];
        struct kui_native_return_controller_workspace controller;
    } terminal;
#if KUI_TOY_CDDA_SHARE
    /* Room round 2 (SHARE): arm's ranges, then play's chain copy, then
     * the report's workspace (docs/cdda-room-round-2-spec.md). */
    uint32_t chain_copy[TX_WORDS];
    struct kui_vmu_native_lifetime_range arm_ranges[KUI_VMU_NATIVE_LIFETIME_RANGES];
#endif
} issued_chain_storage;
...
#if KUI_TOY_CDDA_SHARE
#if !KUI_TOY_CDDA_SLIM
#error "KUI_TOY_CDDA_SHARE needs the builds in which reader_only() is the constant true"
#endif
#define captured issued_chain_storage.chain_copy
#define protected_ranges issued_chain_storage.arm_ranges
_Static_assert(sizeof(captured)==ISSUED_CHAIN_BYTES &&
    sizeof(protected_ranges)<=ISSUED_CHAIN_BYTES &&
    offsetof(__typeof__(issued_chain_storage),terminal.controller)==2048u,
    "Room round 2: the three share the terminal's block as laid out today");
#endif
...
#if !KUI_TOY_CDDA_SHARE
static struct kui_vmu_native_lifetime_range protected_ranges[KUI_VMU_NATIVE_LIFETIME_RANGES];
#endif
```

- The two macros keep every line that uses the names as it is. Today the
  names appear only in the declarations, in `chain` (lines 2148 to 2186),
  in `protect_range` and in `protect_sdk` [code]. Elsewhere in the file and
  its headers, "captured" occurs only in comments. The worker's source as
  this build preprocesses it, with every header and `.inc` file, shows the
  same 13 uses and no others [build: `names.txt`].
- Every changed line is under the switch, with Main's text in the other
  branch (`make test-toy-test-switches`; the pattern `KUI_TOY_CDDA_\w+`
  already covers the new name [code: `tests/toy_test_switches.py`]).
- The union stays where `issued_chain_storage` is, 32-byte aligned as
  today. Declared anywhere else, alignment could change the room by up to
  28 bytes [inference].

### What moves, and what does not [inference until built]

- Every variable from `controller_pair` on moves down 512 bytes, and every
  one from `state` on 4,608 (`share-layout.txt`). They are reached at
  uncached addresses, so no cache line of data moves.
- The code: the same instructions. Literal words that hold a moved
  variable's address change. No function should change its size or its
  place, so the instruction cache sees the same layout.
- The worker's fix-up table: the same positions. Its header's hash of the
  worker changes.
- The stage's code: the same. The stage carries the worker's image
  (`.incbin`, `vmu_native_passive_stage.inc` line 45), so that copy
  changes with the worker. The stage's end stays at 8CED4E88 while the
  image keeps its length.
- The same bytes: both low readers, the auxiliary and its fix-up table,
  the VMU profile, the small worker.
- K-UI's admission reads the lease's size, the dual descriptor, the map
  record and the mode record, not the worker's inside [record]. So
  `2ef39f4e2f3c` admits the file as it admits `116aa23527c4`.

### Room after it [count]

From `share-layout.txt`, which first places today's variables again and
gets the map's own addresses:

| | Today | After SHARE |
|---|---:|---:|
| Variables | 0x3DC0 (15,808) | 0x2BC0 (11,200) |
| Their end (aligned) | AC110840 | AC10F640 |
| Free below the stack | 4 | 4,612 |
| `issued_chain_storage` | AC10D660 | AC10D460 |

Code, data and variables draw on those 4,612 bytes together. The stack
stays 1,984 bytes, 4 bytes over its floor.

## The commits

One behaviour change, in one source commit. Tests and records in commits
of their own (AGENTS.md).

1. **Code: SHARE.** The switch and the union above. Recipe: E1's make line
   (`docs/evidence/cdda-e1-round/build.sh`) plus `TOY_LOW_KEEP=1
   TOY_CDDA_SHARE=1`, at this commit's label.
2. **Tests only: the linked lifetime check.**
   `tests/test_toy_cdda_share_linked.py`, run by `toy-wire-linked-check`
   when `TOY_CDDA_SHARE=1`. On the linked worker it checks:
   - no `_captured` or `_protected_ranges` symbol; `_issued_chain_storage`
     is 4,096 bytes at a 32-byte boundary;
   - the code that names `_issued_chain_storage` is exactly `chain`,
     `kui_vmu_native_passive_arm`, `protect_range`, `report`,
     `toy_report_format` and `kui_vmu_native_persistent_sd_transaction`
     (with any `.constprop` or `.isra` suffix);
   - callers: `chain` only from `kui_vmu_native_passive_submit`,
     `kui_vmu_native_passive_complete` and `controller_suspended`;
     `protect_range` only from arm; arm from no function, only the exports
     table; `report` only from `fail` and `kui_vmu_native_passive_report`;
     that one only from the terminal stub;
   - the submit, completion, release and restart hook entries and the
     terminal stub each set the mask to 15 (`or #0xf0,r0` then
     `ldc r0,sr`) before their first call.

   `--self-test`: the same check refuses a doctored table, for example one
   more function that names the block, or `chain` called from arm. No
   module byte changes.
3. **The record and its evidence**, after the build; then the console
   result, in a later commit.

Before building: merge current Main if it has moved (AGENTS.md, VGA in
native reader tests). This is a module-only round, so:
`python3 tools/check_gui_lines.py --installed-has
2ef39f4e2f3c15a50a6e04d36e649d839ee41f9b`.

## What the build must show

None of this is a console result. Evidence goes to
`docs/evidence/cdda-room-round-2/`, beside this study's files.

**Switch off**
- The low-keep recipe at label `116aa23527c4` gives the delivered file,
  byte for byte (`43bc1b89…`). That rebuild is also `CONTROL/`'s file.
- `make test-toy-test-switches` passes.
- The installed New reader's recipe (`f8807cb16561`), Test 84's and the
  Standard physical reader: the same bytes before and after, as E1's
  `build.sh` checks them.

**Switch on beside switch off, one build label**
- The same bytes: both low readers, the VMU profile, the small worker, the
  auxiliary's image and its fix-up table.
- `objcmp.py` (`docs/evidence/cdda-b2-round-1/`): two objects differ.
  `native/src/loader/vmu_native_passive.o`: expected with its function
  sections equal, only its relocations and variables differing.
  `stage/src/loader/vmu_native_heap_probe_stage.o`: only the section that
  carries the worker's image and fix-up table (`__native_worker_blob_begin`
  to `__native_worker_reloc_end`, 0xCA80 and 0x1BA8 bytes today [build]).
- The worker's sizes: code, read-only data and data as today; variables
  0x2BC0; their end AC10F640. A different figure is explained before
  packaging.
- A function-by-function comparison of the two linked workers, in which a
  word that names the same variable or function in both counts as equal.
  Expected to differ only in the literal words that named `captured` or
  `protected_ranges` and now name the block: two in `chain`, one in
  `kui_vmu_native_passive_arm`, one in `protect_range` [build: today's
  literal loads, `names.txt`]. Any other function is named and explained from its
  source, or the build is not delivered.
- The worker's fix-up table: the same entries. The stage's code sections:
  the same. The stage's end: 8CED4E88.

**On the new reader**
- `toy-wire-linked-check`, with its stack audits, Test 103's relocation
  check through the production loader, and the new lifetime check (and
  its `--self-test`).
- `stack_depth.py` (`docs/evidence/cdda-unreal-round-2/`): the worst path
  still 1,608 bytes.
- E1's standing checks on the new reader: the CD music route
  (`make test-games-native-cdda-route CDDA_READER_MODULE=…`),
  `tools/check_native_test_vga.py`, `make test-game-vga`, the stage's
  put-back, TV 60, memory-fit and low-keep tests, and the restart, start
  and routine tests on the supplied programs as E1 ran them. The same
  results are expected. A different count is explained before delivery.
- `python3 tools/runtime_package.py verify` on the file. The installed
  K-UI's admission of the new file and of `CONTROL/`'s.
- E1's standing host tests (its `build.sh`: heap, placement, exit rules,
  launch cache and hints, driver restart), with their recorded results.
  The host models compile the worker without SLIM
  (`TOY_SURVEY_MIXED_PAD_HOST_FLAGS` has no `KUI_TOY_CDDA_SLIM` [code]), so
  none of them can have SHARE.

**One independent read** of commits 1 and 2 against this spec, before
packaging.

**Stop rules.** Stop and report before packaging if any part other than
the worker (and the stage's copy of it) changes, if a function's size
changes, or if the linked lifetime check finds another user of the block.

## Package

- Manual-copy, module-only ZIP (AGENTS.md). Name:
  `KUI-CD-Music-Room-2-<DDMONYYYY>-<HHMM>-CST-<build>.zip`, America/Chicago
  time.
- `KUI/apps/games/retail-native-cdda.kui`: the new reader.
- `KUI/SURVEY/STREAM.TXT`: a new blank report file, as E1's.
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `116aa23527c4`, SHA-256
  `43bc1b89…`, the file to put back.
- `README.txt`, `INVENTORY.json` (each file's path, build, SHA-256, bytes
  and payload CRC), `SHA256SUMS.txt`.
- No K-UI, no KUP, no banks, no selection records, no settings, saves or
  games.
- The README asks the owner to confirm, before copying and before every
  run, that the Diagnostics first line reads `Running K-UI 3.0 RC1 SD
  runtime build 2ef39f4e2f3c`. No photo of it.

## The console round

**Settings** (as E1's round): Background loading On - New (X), CD music On,
Virtual VMU Off. A cold boot of the K-UI CD every time, never Restart K-UI
from the menu. A real VMU in port A only if a game saves.

**The runs**, one launch each. Each: play as the line says, then save the
report while the music plays: controller in port A, both triggers and
A+B+X+Y for about three seconds. The two report pages say REPORT SAVED TO
SD. Press Start: the console restarts into K-UI.

1. **POD SpeedZone (US):** a race with music.
2. **KOF Dream Match 1999 (US):** a match with music.
3. **Toy Commander (PAL):** a few minutes with music.
4. Optional: **Ms. Pac-Man Maze Madness (US):** into a maze, a few minutes.

Why these:
- Two of them played on this worker on 9 December. POD SpeedZone played
  on this reader, `116aa23527c4`: 91.6 s of music, no ring run dry
  [record: [class launch](cdda-class-launch-result.md), slot 007]. KOF
  played on E1's `36d3b303a1cd`, the same worker label aside: 93.3 s, none
  dry [record: [E1](cdda-e1-round.md), slot 003].
- Toy Commander last played on 8 December, on Fix A's `1d54e56020a9`:
  29.2 s of music, "fine" [record: [Fix A's result](cdda-fix-a-result.md)].
  H2-A and E1 changed the worker after that, and no run since is recorded.
  So this round is also its first run on their code. If it stops, a run
  with `CONTROL/` tells SHARE's part from theirs.
- They differ where the reader differs: POD's allocator is TAIL32, KOF's
  DIRECT32, and in Toy Commander the reader also holds two slots of the
  game's own port table (Test 100) [record].
- Every launch runs all three lives: arm at the start, `chain` at every
  Maple frame, the report at the save and at the Start restart [code].

**What to send back:** `KUI/SURVEY/STREAM.TXT`; one line per game (did it
start, did it play its music, did the controller work, what stopped it if
anything); for a stop page, a photo of that page. No times.

**What counts as a pass:**
- Each game starts, plays its music as before to the owner's ear, and the
  controller works. No stop page.
- Each report is saved: both pages say REPORT SAVED TO SD, and Start
  restarts into K-UI.
- Each report names the new build and TEST 105. No ring run dry, no play
  refused or lost, no first error. Toy Commander's table holds slots 62 and
  63 reserved.
- The card's rates are of the same size as each game's earlier sessions.
  SHARE does not touch the card's code, so the rates only show that
  nothing else moved. Blocks read again a second, overruns a second, and
  blocks rebuilt:

  | Game | 9 December, this worker | 8 December, Fix A | 7 December, `1d6ac3d0ead4` |
  |---|---|---|---|
  | POD SpeedZone (US) | 0.63, 2.52, 6.45% | — | 0.39, 1.62, 6.45% |
  | KOF Dream Match 1999 (US) | 0.40, 1.84, 6.52% | — | 0.33, 1.44, 6.46% |
  | Toy Commander (PAL) | — | 2.71, 17.1, 7.9% | 2.32, 14.72, 8.05% |

  [count, 9 December: the class launch's slot 007 (POD: 58 read again and
  231 overruns in 91.6 s of music; 2,032 of 31,483 blocks rebuilt) and
  E1's slot 003 (KOF: 37 and 172 in 93.3 s; 2,092 of 32,109). Record, the
  rest: [Fix A's result](cdda-fix-a-result.md) and Unreal round 3's
  `rates.txt`.] Older sessions are in the Test 102 to 105 records.

**What follows:**

| Result | Next |
|---|---|
| Pass | The room is the worker's. Record the built figure in `accepted-progress.md`. Phase 3's rounds can spend it |
| A stop page on a control | Put `CONTROL/` back. Code 6 or 0x42 points at the chain copy. Read the report and the page. For Toy Commander, one run with `CONTROL/` (the owner's choice) tells SHARE's part from H2-A's and E1's |
| No report saved, a damaged report, or Start does not restart | Put `CONTROL/` back. The report's side of the block is suspect (+0, +1,024, +2,048) |
| It plays, but the owner hears a change or a rate is far from those sessions, with no page | One run of that game with `CONTROL/` (the owner's choice) before any conclusion |
| K-UI refuses the reader | Not expected: admission does not read the worker's inside. Check the route test's result for this file |

## Model and effort for each step

| Step | Model and effort | Ultracode |
|---|---|---|
| This study and spec | Opus, max (done) | Off |
| Build: commits 1 and 2, the checks, the build record | Opus, high | Off |
| The independent read of the two commits | Opus, high, one pass | Off |
| Packaging and the delivery record | Opus, medium | Off |
| Reading the console result, if it is as expected | Opus, medium | Off |
| A failure's diagnosis | Opus, max, first, as the roadmap asks. The strongest model only after Opus has read the same fault twice without finding its cause. That step would run on Fable and use the owner's Fable usage: ask the owner first | Off |

## Not established

- **Nothing was built with the switch.** The 4,612 bytes are the link
  map's arithmetic (`share-layout.txt`). The compiler's code for the union
  is expected to be the same; the build shows it.
- **Nothing ran on the console.** Whether the controls play as before is
  the round's question.
- **Toy Commander (PAL) has not run on H2-A's or E1's code** [record]. Its
  last run was Fix A's, on 8 December, with 29 s of music. A stop in this
  round may come from their changes, not from SHARE's.
- **The lives were read, not run.** They come from the source and the
  linked worker's reference table. No host model runs arm, play and the
  report with the shared block. The new linked check reads the call
  structure; it does not run it.
- **The later rules' bytes are estimates** from earlier rounds. The
  stream-port rule and the D3, D4 and D6 changes are not designed. The
  groups B and D study being written now was not read; its figures may
  differ.
- **F-1's and F-2's worker bytes** are not known.
- **The track map** needs a layout change and a K-UI change. Neither is
  designed. This room helps it only through a later page move, which would
  spend most of it.
- **The reserves** (moves 4, 5, 7) are not designed or sized beyond the
  counts above. The 4,092 bytes of arm's own code follow literal and branch
  references only.
- **E1's file `36d3b303a1cd` was not rebuilt here.** Its worker equals
  `116aa23527c4`'s, label aside [record]. Which of the two the round
  builds on is the owner's choice; this spec takes `116aa23527c4`.
- **Timing:** launch and start-up times were not measured. The variables
  are reached uncached, and the code is expected not to move [inference].
- **The three unnamed assembly routines** (166 bytes) were not proved
  unreached.

## Scope (AGENTS.md)

- The Games loading path only: the CD music reader's worker. No K-UI,
  menu, start-up, branding or updater change. The CD music reader stays
  manual-copy only, with no updater catalog entry.
- The other readers keep their bytes: the switch is set only in the CD
  music recipe, and the build compares the installed New reader
  (`f8807cb16561`), Test 84's and the Standard physical reader.
- One behaviour change in one source commit. The test commit and the
  records are separate.
- Delivery: a manual-copy, module-only ZIP for the installed K-UI
  `2ef39f4e2f3c`; the README asks for the owner's Diagnostics check, with
  no photo.
- Only the three controls (and the optional fourth) run on the console. No
  settled matrix is repeated.

## Evidence: this study's files

In [evidence/cdda-room-round-2/](evidence/cdda-room-round-2/):

| File | What it is |
|---|---|
| `build.sh`, `git-shim.sh` | The measurement rebuild and the shim it needs in an export |
| `measure.txt` | The rebuilt file's hash against the delivered one; the worker's and the auxiliary's sections and map lines; function sizes; the stage's end |
| `refs.py`, `refs.txt` | Each worker variable and the code that names it |
| `names.txt` | Where `captured` and `protected_ranges` occur in the preprocessed worker source, and the literal words that name the three buffers today |
| `callgraph.py`, `callgraph.txt` | Code reached only from arm, and only from the terminal |
| `share_layout.py`, `share-layout.txt` | The variables placed again: today's (it must match the map), then without `captured` and `protected_ranges`, then without `captured` alone |
| `config_sizes.sh`, `config_sizes.c`, `readconst.py`, `config-sizes.txt` | The worker's config and its members' sizes, compiled with the worker's own flags |
| `stack-depth.txt` | `stack_depth.py` on the rebuild |
| `stack-bound.txt` | `tests/test_toy_cdda_stack_bound.py` on the rebuild (the auxiliary's stack) |
