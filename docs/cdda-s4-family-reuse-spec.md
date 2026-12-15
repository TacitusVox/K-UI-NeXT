<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: fix S4, the waiting route reuses the discovery's family

Written 14 December 2026, about 19:30 CST (15 December UTC), from the round 3
console diagnosis
([diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md),
sections 2.3 and 3.2, row S4). **Not built. Not run on a console.** For a
build at high effort. The evidence is in
[`evidence/cdda-s4-family-reuse-spec/`](evidence/cdda-s4-family-reuse-spec/README.md),
with the prototype as `proto.patch`. It follows the S1 spec
([cdda-s1-zero-tail-cache-spec.md](cdda-s1-zero-tail-cache-spec.md)) in form.

Tags: [code] this repository's source at `04cab01c` (its `src/`,
`include/`, `tests/`, `tools/` and Makefiles equal `75805fbd`, the reader's
source); [linked] read in our own linked builds (no game bytes); [proto]
the prototype (`proto.patch`), built and run on the host; [record];
[console]; [count] a host count; [program] the owner's programs, read in
place with `python3 -I` (only ids, results, addresses and counts kept);
[estimate] arithmetic on counts and stated rates; [inference]; [design] a
choice made here.

## In short

- **The cost** [code; diagnosis 2.3]. At the game's first heap call
  ("COLD 40 SDK ROUTE BIND BEGIN" to "COLD 41"), the CD music reader's
  stage runs two whole-image searches of the SDK interrupt family for a
  late program: the structural discovery
  (`kui_native_sdk_sci_route_discover`), which refuses because the live
  table is not filled yet, then, on the waiting route,
  `kui_native_sdk_sci_family_find` over the same image.
- **The change** [design, proto]. One behaviour change, in the CD music
  reader's stage only, under a new switch `KUI_NATIVE_SDK_SCI_FAMILY_REUSE`
  (recipe flag `TOY_LATE_FAMILY_REUSE`):
  - the discovery, renamed `kui_native_sdk_sci_route_discover_family`
    under the switch, keeps its image half's answer (result and the four
    roles) in a 20-byte record in the bind's frame;
  - the waiting route uses that record and calls the finder only when the
    discovery refused before its image half (never, on this reader: 5.3).
  - The discovery's return value and plan do not change. Nothing else
    changes.
- **Same answer** [code, proto, program]. The image half is the finder's
  code, check for check (5.1). On the five late records the reused family
  equals the second search's, under every live model, and under 5,000
  mutations of their images (5.5). **One finding:** in today's reader the
  finder is compiled without the pd 1.07 and pd 1.09 initializer shapes
  that the discovery has (a makefile ordering, 5.2). The two can therefore
  differ, but only for an image holding one of those exact initializers or
  syInt 1.02's stub. No late row does, on the originals or under mutation.
- **Which readers** [count]. Only the CD music reader compiles the waiting
  route. Every other installed recipe runs at most one search at this
  point (4.1). Inside the reader S4 covers every record that takes the
  waiting route, not named titles.
- **Step 0** (host, run, section 8's list):
  - switch off: the prototype tree gives `75805fbde542`'s bytes
    (`b284a4a3…361443dd`);
  - switch on: the stage's answers on all 195 READY records are unchanged,
    at the base end `8CED8188` and at the prototype's end `8CED8268`;
  - the five late records' family is unchanged; across all 426 programs,
    the discovery's return and plan are unchanged in 1,278 of 1,278 cases.
- **Saving** [estimate]. COLD 40 to 41 is 8 image scans today, not the
  diagnosis's 10 (5.2). S4 removes 3 of 8 for Dave Mirra and Suzuki and 2
  of 4 for F1 Racing Championship:
  - Dave Mirra PAL and US: 0.39 to 0.65 s;
  - Suzuki: 0.11 to 0.18 s;
  - F1 Racing Championship: 0.16 to 0.26 s.

  That is less than the diagnosis's 0.6 to 1.1 s.
- **Room** [proto]: the stage grows by 224 bytes. Stop above 384.
- **Console** (section 10): on video, COLD 40 to COLD 41, with the baseline
  and the new reader in the same session, first and repeat launches. The
  games are Dave Mirra PAL and F1 Racing Championship, with Suzuki PAL if
  the owner adds it. One control, Vigilante 8: Second Offense PAL.
- **Estimate**: one build at high effort, one console round, 0 or 1 fix
  round.

## 1. Baseline and scope

- **The base** [record: [cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md),
  the A1 console record `evidence/cdda-disc-check-a1/console-2026-12-15/`]:
  - K-UI `24e67e824a4c`, with the CD music reader `75805fbde542`;
  - the reader: 376,232 bytes, SHA-256
    `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd`,
    payload CRC32 `F3DC12C1`, word `0xFF8003FF`, lease 0x47000, stage end
    `8CED8188`; source `75805fbd`;
  - accepted for Dave Mirra ×2, each with `CD RL ST 1` (the late route
    bound) and music; Suzuki US and F1 Racing Championship played on it as
    controls.
- **The base may change before S4 is built.** S1 and round 2b are being
  built from this same base. Section 11 rebases S4 on whichever is
  accepted first, by a short amendment.
- **The recipe**: A1's (`docs/evidence/cdda-disc-check-a1/build.sh new`)
  plus `TOY_LATE_FAMILY_REUSE=1`.
- **Kept as it is:** K-UI; the CART lease reader `be05b52800ec`; every
  other reader and module; the delivered native candidate `f8807cb16561`
  (AGENTS.md's measurement checkpoint; check 8).
- **Conditions before commit 1:**
  1. The owner approves this spec (section 12, decision 1), and its base is
     accepted (section 11).
  2. Verify remote Main's head and merge it if it moved. This is a
     module-only delivery: `python3 tools/check_gui_lines.py --installed-has
     40a75f06` (the late route's K-UI side, in `24e67e824a4c`).
  3. The build's step 0 (section 8).
- **In scope:** the discovery's record (3.2), the stage (3.3), the recipe
  switch (3.4), host tests (section 7).
- **Not in scope:** K-UI; every other reader (section 4); S1, S2, S3;
  the finder's code and flags; the late rule at take-over; menus,
  start-up, branding, the updater.
- **By the owner's standing request of 5 December:** the build's step 0 and
  the checks in section 8, and no more. One independent read.

## 2. The behaviour change

| Launch | Today (`75805fbde542`) | With S4 |
|---|---|---|
| A late record (the five rows of `native_sdk_sci_late.h`) at its heap call | The discovery scans the image and refuses (-1, the table is not filled). Then `family_find` scans it again | The discovery scans once and refuses as before. The waiting route takes the family from its record; no second scan |
| Any record that binds through the discovery ("SDK SCI ROUTE READY / LEVEL 1") | One search | The same search, the same answer and plan; the record is written and not read |
| Any record that binds through the exact owners, or refuses with another detail | As today | As today: the waiting route is not taken |
| A late record whose discovery refused before its image half (its arguments) | — | The finder runs, as today. Unreachable on this reader (5.3) |

[code: `vmu_native_sdk_sci_route_stage.inc:69-78`, `:136-162`;
`native_sdk_sci_late.h:131-136`]

Screen lines, the report, the record the stage leaves for the front page
and everything after "COLD 41 SDK ROUTE WAITS" do not change. Only the time
between "COLD 40" and "COLD 41" changes, and only for late records.

## 3. The design

### 3.1 Where the two searches run today

[code; linked: `outputs/linked.txt`, `outputs/room.txt`; the switch-off
build, byte-identical to `75805fbde542`]

- `native_sdk_sci_route_bind` (`8CE03E34`, 1,072 bytes) runs at the game's
  first heap call, on the stage stack, with the game's CCR (both caches on
  in the start-up model, diagnosis 2.3).
- An identity the exact owners do not know (`admitted==0`) goes to the
  discovery (`8CE210E8`, 3,780 bytes):
  1. its argument check;
  2. its image half: the vector-prefix scan, then the early family
     (`early_family`, three or more scans) or the full family (one
     initializer scan);
  3. its live half (the copied vector, the handlers, the SCI slots, read
     through `native_read`).

  A late program fails at step 3: -1.
- `kui_native_sdk_sci_late_waits()` then holds for the five late rows
  (an unknown identity, -1, a listed image, a valid VBR, MD and IMASK 15).
- `native_sdk_sci_route_wait` (`8CE0215C`, 436 bytes) calls `family_find`
  (`8CE2339C`, 2,588 bytes) on the same image, then
  `kui_native_sdk_sci_late_wait()` with the family or NULL. That writes the
  record (four roles, the mark of the vector's fixed words) and the saved
  words.

### 3.2 The discovery keeps its image half's answer

[design, proto: `proto.patch`, `src/core/native_sdk_sci_route.c` and
`include/kui/native_sdk_sci_route.h`]

In the header, under `#if KUI_NATIVE_SDK_SCI_FAMILY_REUSE` (the `#else`
keeps today's declaration):

```c
#include "kui/native_sdk_sci_family.h"
#define KUI_NATIVE_SDK_SCI_FAMILY_NOT_RUN 2
struct kui_native_sdk_sci_route_family {int result;struct kui_native_sdk_sci_family roles;};
int kui_native_sdk_sci_route_discover_family(/* the discovery's nine arguments */,
    struct kui_native_sdk_sci_route_family *family);
```

In the discovery, under the switch, at three points:

1. **After its argument check passes**, before the vector-prefix scan:
   `keep = family`, unless `family` is NULL or overlaps the image
   (then NULL). If `keep`, set it to `{-1, {0,0,0,0}}`. From here every
   `return -1` of the image half leaves -1, as the finder's do.
2. **After `early_family()`**, before `if(found!=1)return found;`: if
   `keep`, `result = found`. If `found == 1`, also
   `roles = {early.stub, early.common, early.nesting ? early.nesting :
   early.common, early.original}`. These are the finder's own expressions
   (`native_sdk_sci_family.c:42`).
3. **After the helper-window loop** of the full family, before the live
   reads: if `keep`, `result = 1`, `roles = {vector, raw_normal, raw_fpu,
   original}` (the finder's `:102`).

Details:

- Under the switch the function is named
  `kui_native_sdk_sci_route_discover_family`, and the plain name is not
  defined. The reader has one caller (the bind). The host tests build
  without the switch.
- Without the switch, each change is inside `#if`. The preprocessed text
  is today's (check 2), and the bytes are too (check 1, step 0).
- The return value and `*out` are computed exactly as today. `*family` is
  written only after the arguments pass and only when it is disjoint from
  the image, so it cannot change a byte the scans read.
- The record lives in the bind's frame, next to the `plan` that the
  discovery already clears at its entry. That is the same kind of write as
  today.

### 3.3 The stage

[design, proto: `src/loader/vmu_native_sdk_sci_route_stage.inc`]

- **Guard:** `#error` if the switch is set without `KUI_NATIVE_LATE_ROUTE`
  (which itself needs the structural route).
- **The bind:** under the switch, `struct kui_native_sdk_sci_route_family
  proved = {NOT_RUN, {0}}`; `admitted = discover_family(..., &plan,
  &proved)` in place of the discovery; the waiting route gets `&proved`.
- **The waiting route:** under the switch,

  ```c
  struct kui_native_sdk_sci_family f=proved->roles;
  const bool found=(proved->result==KUI_NATIVE_SDK_SCI_FAMILY_NOT_RUN?
      kui_native_sdk_sci_family_find((const void *)(uintptr_t)load,exec_bytes,load,&f):
      proved->result)==1;
  ```

  The rest of the waiting route is today's:
  `kui_native_sdk_sci_late_wait(..., found?&f:NULL, ...)`, the screen line,
  detail 0x0D when no family is found.
- **Linked** [proto, `outputs/linked.txt`]:
  - the bind calls only `_kui_native_sdk_sci_route_discover_family`;
  - the waiting route copies the 16 roles, tests `result == 2`, and only
    then calls `_kui_native_sdk_sci_family_find`;
  - otherwise it compares the result with 1.
- **Kept on purpose: the finder in the fallback** (decision 4). It runs
  only if the discovery refused its arguments, which the waiting route's
  own conditions and the reader's callback exclude (5.3). It makes the
  equality hold by construction in that case too.
  - Dropping it would let the recipe leave `native_sdk_sci_family.c` out of
    the stage (the finder is 2,588 bytes of code; its own tables were not
    counted).
  - It would also make NOT_RUN mean "no family" (page 0x0D). Not proposed.

### 3.4 The switch and the recipe

- `Makefile.vmu-native-toy-suite`:
  - `TOY_LATE_FAMILY_REUSE ?= 0`, after `TOY_LATE_ROUTE ?= 0`;
  - a block after the `TOY_LATE_ROUTE` block, naming this spec: with 1 it
    needs `TOY_LATE_ROUTE=1` (an error otherwise) and adds
    `-DKUI_NATIVE_SDK_SCI_FAMILY_REUSE=1` to `FLAGS`; any other value is an
    error;
  - the configuration stamp's line gains `TOY_LATE_FAMILY_REUSE=1`.
  - `NATIVE_FLAGS` is not needed: the worker, the auxiliary and the low
    reader do not see the switch. The prototype's worker, auxiliary and
    low reader are byte-identical with the label replaced (3.6).
- The reader's recipe: A1's `build.sh new <label>` plus
  `TOY_LATE_FAMILY_REUSE=1`. Every later CD music recipe carries it, as
  the recipes carry every earlier round's flag. No title selects it.
- `tests/test_games_native_witness.py`: its pins unchanged, plus one
  statement: `KUI_NATIVE_SDK_SCI_FAMILY_REUSE` appears in the makefiles
  only on the toy suite's flag line.

### 3.5 Report row, screen lines, word, K-UI

[design]
- No report row, no screen line, no capability bit. The word stays
  `0xFF8003FF`, so K-UI `24e67e824a4c` admits the reader as it admits
  `75805fbde542` (check 6).
- The late route's existing report row (`CD RL ST`) is the console's
  witness that the reused family was right. The front page binds only when
  the live table matches the record's roles and mark
  (`kui_native_sdk_sci_late_rule`).
- K-UI does not change. This is a module-only round.

### 3.6 Room

[proto: `outputs/room.txt`, `outputs/step0.txt`]

- **Size:**
  - stage `.text` +224 bytes (149,616 → 149,840);
  - `.rodata` unchanged;
  - stage end `8CED8188` → `8CED8268`, 163,224 bytes below `8CF00000`;
  - reader file +224 bytes (376,232 → 376,456).
- **What changed** (`sh-elf-nm -S`): the discovery 0xEC4 → 0xF78 bytes
  (+180), the bind +28, the waiting route +20, and the compiler now keeps
  one out-of-line copy of the discovery's `overlap` test (0xB0). Other
  functions shrank, for a net +224 bytes.
- **Unchanged:** the worker, the auxiliary, the front page (2,236 of 4,096)
  and the low reader are byte-identical with the label replaced. The low
  hook object is byte-identical.
- **Stack:** the bind's frame grows 120 → 144 bytes and the discovery's
  172 → 176. The deepest search path grows by 24 bytes, to 348, of the
  stage's 64 KiB stack.

**Stop rule:** stop and ask if any of these happens:

- the stage grows by more than 384 bytes;
- the worker, the auxiliary, the front page, the low reader or the low
  hook change at all (label replaced);
- an existing stack audit's bound has to change.

## 4. Reach

### 4.1 Which installed readers have the waiting route

[count: `outputs/recipes.txt`, dry runs (`make -n -B`) at `04cab01c` of the
S1 spec's recipe list: every build step of the source inventory of 11
December, A1's CD music recipe and the CART lease recipe;
`outputs/modules.txt`, the module files kept in this repository]

| Recipe (installed module) | Stage with `KUI_NATIVE_LATE_ROUTE` | Searches at the heap call | S4 |
|---|---|---|---|
| CD music reader, A1's recipe (`retail-native-cdda.kui`, `75805fbde542`) | yes (96 compile lines carry the switch) | the discovery (with the pd 1.07/1.09 shapes), then the finder (without them) on the waiting route | **yes** |
| CART lease reader (`be05b52800ec`) | no | the discovery only (structural route, pd 1.09 shape) | no: one search |
| Duals `retail-native-dual.kui` and `-a1`, the inventory's own CD music recipe | no | the discovery only | no: one search |
| Standard `retail-boot.kui`, Smash native menu, physical-disc VMU readers | no | no structural discovery | no |
| Standalone New, Smash menu, swirl, VC2 | no | the finder only, in their own routes (the standalone reader's second call checks the restored executable on purpose) | no: not this route |
| Every other recipe (CE, physical root, ZSO, LZO, MDK2, toy pilots, probes, diagnostics, stage 1, `native-disc.kui`) | no | none | no |
| K-UI (`runtime.kui`, `boot.kui`) | the switch on two objects, `games_retail.c` and `vmu_native_heap.c` (its admission of late rows), no stage | the finder once, in its own launch code | no |

- The module files agree: of 118 kept, only `75805fbde542` and
  `40a75f064390` (round 3) hold the line "SDK SCI ROUTE WAITS / LEVEL 0";
  90 hold "SDK SCI ROUTE READY / LEVEL 1" [count].
- So the CD music reader is the only launch family with a second search at
  this point, and S4 covers every record that takes its waiting route.
  AGENTS.md's shared-performance rule is met: no other family pays this
  cost, and no title opts in.

### 4.2 Which launches take the waiting route

[code: `native_sdk_sci_late.h:16-37`, `:131-136`]
- Exactly the images the late table lists, by size and SHA-256:
  - F1 Racing Championship PAL;
  - Suzuki PAL and US;
  - Dave Mirra PAL and US (their zero-tail prefixes).
- Each must also have an unknown identity, a discovery that refused with
  -1, a valid VBR, and SR with MD and IMASK 15.
- No other record reaches the changed waiting route. Every structural
  bind runs the renamed discovery, with the same answer and plan (5.5).

## 5. Why the reused family is the second search's answer

### 5.1 The same checks on the same bytes

[code: `outputs/same-text.txt`; `native_sdk_sci_family.c:24-104`;
`native_sdk_sci_route.c:141-268`]
- **Inputs.** The waiting route's search and the discovery read the same
  image: `KUI_RETAIL_EXEC_ADDRESS`, `exec_bytes`, load `8C010000`.
  - Nothing writes `exec_bytes` between the two points.
  - The finder's own refusals (no image, size outside 2..12 MiB, overflow,
    wrong load) are implied by the discovery's argument check passing.
  - Its output overlap test cannot fire: the stage's `f` lies on the stage
    stack, outside the image (which ends below `8CC10000`).
- **The vector-prefix scan**: the same 319 characters of source in both
  (whitespace removed). If it finds more than one candidate, both return
  -1.
- **The full family** (one prefix found): the same 3,243 characters of
  source in both, from the size check to the end of the helper-window
  loop. Every `return -1` is the same check in the same order. The finder
  returns `{vector, raw_normal, raw_fpu, original}` where the discovery
  records them (3.2, point 3).
- **The early family** (no prefix): both call
  `early_family(p, image_bytes, load, &early)` from the same included
  `native_sdk_sci_family.inc`. They record the same result and the same
  role expressions (3.2, point 2). A 0 from the early family is a 0 in
  both. The discovery then returns 0 itself, so the waiting route is not
  taken.

### 5.2 One difference in today's reader: the finder's early shapes

[code: `Makefile.vmu-native-toy-suite:1322`, `:1342`, `:1403`;
count: `outputs/recipes.txt`, `outputs/family-reuse-426.txt`]

**The cause.** The early shapes are added as
`$(STAGE_OBJ): private FLAGS += -DKUI_NATIVE_SCI_EARLY_LOOP=1` (and
`_UNROLLED`). Make expands `$(STAGE_OBJ)` when it reads that line. The
late route adds `native_sdk_sci_family.c` to `STAGE_SRC` 60 lines later.
So in `75805fbde542`:
- the discovery is compiled with syInt 1.05's loop initializer (pd 1.09),
  syInt 1.02/1.03's unrolled initializer (pd 1.07) and syInt 1.02's EXPEVT
  stub;
- the finder is compiled without them.

The dry run shows it: `native_sdk_sci_route.c` carries both switches and
`native_sdk_sci_family.c` neither. The linked finder holds none of those
tables.

**Where the two answers can differ** (and only here):
- an early-family image whose table initializer is the loop or the
  unrolled shape: the discovery finds the family; the finder returns -1;
- one with the reviewed initializer and also a loop or unrolled match: the
  discovery returns -1; the finder finds it;
- one whose EXPEVT stub is syInt 1.02's: the discovery accepts it; the
  finder refuses.

The full-family path has no such switch.

**Across the 426 programs:**
- 41 images differ: the reader's finder -1, the flagged search 1. Each is
  a pd 1.07 or pd 1.09 program.
- None of them is a late row. All five late rows use the reviewed shape.
  On their files the two searches agree (5.5).

**Why this does not change S4's answer for a late record:**
- A late record is keyed by the SHA-256 of its file, so the bytes K-UI
  loaded are those five files.
- For the answers to differ at the heap call, the game would have to
  write into its own image, before that call, a byte-exact copy of one of
  those SDK routines: 0x32 or 0x54 bytes matching a SHA-256 fingerprint,
  or the 0x34-byte stub. The mutation sweep (5.5) changes bytes in the
  family's own regions and elsewhere, and copies blocks. It produced no
  case where they differ.

**What it means:** S4's record is the discovery's proof, which is the more
complete one. A future late row with a pd 1.07 or pd 1.09 initializer would
get its family with S4. Today it would stop with page 0x0D. No late row is
such a program today.

### 5.3 The arguments: why the fallback never runs here

[code, linked: `outputs/linked.txt`]
- The discovery's argument check requires:
  - a VBR in `8C000000..8CFFF900`, aligned to 256;
  - SR with MD and IMASK 15;
  - an even callback in `8C004000..8C007BA0`;
  - plus non-null pointers and the size bounds.
- The waiting route needs `kui_native_sdk_sci_vbr_address(vbr)`, which is
  the same VBR set, and the same SR test.
- The callback is the low reader's export: `8C0072E4` in `75805fbde542`
  (its descriptor at `8C007DE8`), even and in range.
- So whenever the waiting route is taken, the discovery reached its image
  half, and NOT_RUN does not occur.
- The fallback stays for robustness (3.3). Check 5 reads the callback in
  the built reader again.

### 5.4 Memory between the two points

[code, inference]

Today the image is read at two times:
- t1, by the discovery's image half;
- t2, by the finder.

With S4 only t1 counts. The answers differ only if the bytes changed
between t1 and t2. Every possible writer:
- **The CPU.** Between t1 and t2 the stage runs:
  - the discovery's live half (`native_read`: reads only);
  - its store of `*out` (the stage stack);
  - `kui_native_sdk_sci_late_waits()` (pure);
  - the call into the waiting route (the stage stack).

  No store reaches `8C010000..` + `exec_bytes`.
- **Interrupts.** The waiting route requires SR with IMASK 15 (read before
  the discovery). The stage does not change SR at this point, so no game
  handler runs.
- **The reader.** The bind has just refused any active engine, pending
  service, receiver, loan or stream state (`:119-127`). Its GD and SD
  transfers are idle.
- **The game's own drivers.** A late program has not set its SDK
  interrupt table up at this call; that is why it waits. So no SDK driver
  that would program DMA from interrupts is running [inference].
- **Other hardware DMA.** A transfer started by the game into its own
  image before the heap call is not excluded by a measurement.
  - It would equally upset every other proof this stage makes of the
    image.
  - Today it would make the waiting decision (t1) and the record (t2)
    disagree. With S4 both come from t1.
  - The front page re-checks at take-over: the live table against the
    image's words and the record's mark (`kui_native_sdk_sci_late_rule`:
    STUB, COMMON or MARK_LOST). The mark is read in
    `kui_native_sdk_sci_late_wait()` after the search, as today.
  - So a changed vector cannot be bound with S4 any more than without it.
- **Caches.** With the game's CCR `0x909` the operand cache is
  write-through. Both searches read through P1, and neither writes the
  image. A stale line could arise only from such a DMA, the case above.

### 5.5 Host evidence (step 0)

[proto, program: `outputs/family-reuse-426.txt`,
`outputs/family-reuse-mutations.txt`; `family_reuse.c`]

`family_reuse.c` links four builds:
- the prototype's discovery with the switch and both early shapes, as the
  stage compiles it;
- the base's discovery, compiled the same way;
- the base's finder without the early shapes (today's second search);
- the same finder with them.

**The cases.**
- All 426 programs (Dave Mirra with its late-row prefixes), each under
  three live models:
  - Z: every live word reads 0, as at a late program's heap call;
  - F: every live read fails;
  - L: a live table copied from the image's own family, as after the
    SDK has set it up.
- The five late images, with 1,000 deterministic mutations each, under Z:
  - one byte in the vector, stubs or common handler;
  - one byte in the default;
  - one byte or one word anywhere;
  - the vector or stub copied elsewhere (a second candidate);
  - the default copied elsewhere.

**Results.** Each run was made twice, with byte-identical outputs. The
5,015 are the five unmutated late images under the three models (15) and
the 5,000 mutations.

| | Cases | Result |
|---|---|---|
| The discovery's return, prototype against base | 1,278 + 5,015 | all equal |
| The discovery's plan | 1,278 + 5,015 | all equal |
| Record NOT_RUN | — | 0 |
| Record against the same search with the early shapes | 1,278 + 5,015 | all equal |
| Record against today's finder, all 426 | 1,278 | 1,155 equal; 123 differ: the 41 pd 1.07/1.09 images × 3 models (5.2) |
| Record against today's finder, the five late rows, Z, F and L | 15 | all equal (table below) |
| Record against today's finder, mutated late images | 5,000 (the finder answered -1: 1,981; 0: 37; 1: 2,982) | all equal |

The five late rows, model Z (the heap call): the discovery returns -1
(waiting route taken), and the record equals the finder's [program]:

| Program | Family | vector | normal | fpu | original |
|---|---|---|---|---|---|
| Dave Mirra PAL (206), prefix 3,712,448 | early (nesting) | `8C045B68` | `8C045B9C` | `8C045CE8` | `8C045E7C` |
| Dave Mirra US (207), prefix 3,755,200 | early (nesting) | `8C045B68` | `8C045B9C` | `8C045CE8` | `8C045E7C` |
| Suzuki PAL (1284) | early (nesting) | `8C100FA0` | `8C100FD4` | `8C101120` | `8C1012B4` |
| Suzuki US (1285) | early (nesting) | `8C100E68` | `8C100E9C` | `8C100FE8` | `8C10117C` |
| F1 Racing Championship (425) | full | `8C1DA1D4` | `8C1DA260` | `8C1DA3C8` | `8C1DA0A4` |

**The stage's answers** [proto, program: `outputs/stage-compare.txt`]:
- A1's `check6.sh` (round 3's stage check, through round 1b's
  `stage_f2b.sh`) ran with K-UI's records of the 426 for the prototype
  reader's file (the same word), at `8CED8188` and at `8CED8268`.
- There are 195 records at each end. Each has the same record digest and
  the same stage answers as fix A1's check 7 for `75805fbde542`:
  - replay, release head, coherence and placement true for all 195;
  - the five named late records' lines (the start-up model's stack
    pointer at the heap call) are equal at both ends and to A1's.
- The stage check does not contain the route bind. Its answers move only
  with the stage end, which is why it ran at both ends.

## 6. The saving

[estimate: `outputs/bounds-s4.txt`, the diagnosis's method, assumptions and
gcov counts: 200 MHz; 0.7 to 1 instruction per cycle; 30 to 60 cycles per
line fill; vector scan 29 instructions a pass, stub scan 20, halfword
scans 12 to 16]

**A correction to the diagnosis.** Its host count compiled both searches
with the early shapes. The delivered finder has none (5.2), so for an
early-family program the second search is 3 scans, not 5:
- the vector prefix;
- the stub;
- the reviewed initializer.

COLD 40 to 41 is therefore 8 scans today, not 10, and S4 removes 3 of them.
For the full family (F1 Racing Championship) both searches are 2 scans,
and S4 removes half.

| Program | COLD 40 to 41 today | S4 removes | Left |
|---|---|---|---|
| Dave Mirra PAL | 1.04 to 1.78 s | 0.39 to 0.64 s (3 of 8 scans) | 0.65 to 1.14 s |
| Dave Mirra US | 1.05 to 1.80 s | 0.40 to 0.65 s | 0.66 to 1.15 s |
| Suzuki PAL, US | 0.29 to 0.49 s | 0.11 to 0.18 s | 0.18 to 0.32 s |
| F1 Racing Championship | 0.31 to 0.53 s | 0.16 to 0.26 s (2 of 4) | 0.16 to 0.26 s |

- The diagnosis's figures were 1.30 to 2.27 s for Dave Mirra and 0.36 to
  0.63 s for Suzuki. Its S4 row (0.6 to 1.1 s, 0.2 to 0.3 s) is too high
  for the same reason.
- The saving comes on every late launch, first or repeat: the stage keeps
  nothing between launches.
- Every other launch: no change in time. A structural bind writes the
  20-byte record: a few instructions.
- These bounds assume the operand cache is on at the heap call (the
  start-up model's CCR `0x909`). If it were off on the console, COLD 40
  and the saving would both be several times larger (diagnosis 2.3).
- Not touched: K-UI's time before the bootstrap (S2, S3); the zero-tail
  check (S1); the replay's SHA-256.

## 7. Commits

One behaviour change in one source commit, then a record, as A1 and S1:
1. **S4:** the header and the discovery (3.2), the stage (3.3), the switch
   (3.4), with host tests (below).
2. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the build's evidence and the delivery record, in docs-only commits.
`docs/gui-lines.json` does not change: no K-UI is delivered.

**Host tests** [design]:
- **A new `tests/test_native_sdk_sci_family_reuse.c`**, built twice by a
  `run_native_exit_rules.sh` state or a make target: the switch-on
  discovery as the stage compiles it (both early shapes), against the
  switch-off discovery built the same way, both finders, and `hash.c`
  (this spec's `family_reuse.sh` shows the renames). Authored fixtures, no
  game bytes:
  - the full and early fixtures of `test_native_sdk_sci_route_discovery.c`
    and `test_native_sdk_sci_late.c`: return and plan equal to the
    switch-off discovery under a refusing, a zero and a matching live
    table; the record equal to the flagged finder;
  - NOT_RUN on each refused argument (VBR, SR, callback, NULL read);
  - a `family` that overlaps the image is not written, and the return is
    unchanged;
  - with `ORIGINALS=<corpus>` (optional, skipped and said so when absent):
    this spec's 426 and mutation runs, with their outputs equal to
    `outputs/family-reuse-*.txt` apart from the `built:` line.
- **The witness test** (3.4).
- **Stack audits**: the recipe's existing stage-stack audits pass with
  their bounds unchanged.
- **Known failures at the base** (those A1's build record names) must fail
  the same way, and no other test may fail.

## 8. Checks for the build

These and no more. Only check 4 needs the originals, read in place with
`python3 -I` as this step did.

**Step 0** (host, before commit 1):
- Rebuild the base reader from the merged head by its recipe: for
  `75805fbde542`, A1's `build.sh new 75805fbde542` gives `b284a4a3…361443dd`.
- This spec's `recipes.sh` on the build's tree gives the same
  `outputs/recipes.txt`.
- **Stop rule:** if either differs, stop and ask.

1. **Switch off** (the deciding check). At commits 1 and 2, the base recipe
   without `TOY_LATE_FAMILY_REUSE` gives the base reader's bytes exactly.
2. **Preprocessing, switch off.** A1's `check2.sh`, with this spec's
   `recipes.sh` dry runs and the changed files `native_sdk_sci_route.c`,
   `native_sdk_sci_route.h` and `vmu_native_sdk_sci_route_stage.inc`.
   - Every translation unit of the installed recipes and K-UI,
     preprocessed without the switch in the new and the base tree, must be
     equal (line markers and blank runs aside).
   - Count the units that open a changed file. This covers the CART lease
     reader, the duals, Standard and every other stage without building
     them.
3. **Host cases:** section 7's tests. The existing route tests
   (`test_native_sdk_sci_route.c`, `test_native_sdk_sci_route_discovery.c`,
   `test_native_sdk_sci_late.c`, `run_native_exit_rules.sh`) pass
   unchanged.
4. **The family, on the originals:** this spec's `family_reuse.sh` with
   PROTO = commit 1's tree and BASE = the base tree. Outputs must equal
   `outputs/family-reuse-426.txt` and `outputs/family-reuse-mutations.txt`
   apart from the `built:` line:
   - mismatches 0, NOT_RUN 0;
   - the five late rows SAME;
   - 5,000 mutations, none differs.
5. **Linked:** this spec's `linked.sh` on the base and new builds:
   - the bind names only `_kui_native_sdk_sci_route_discover_family`;
   - the waiting route calls `_kui_native_sdk_sci_family_find` only behind
     the `result == 2` test;
   - the low reader's callback is even and in `8C004000..8C007BA0`.
6. **K-UI's answers with the actual file:** A1's `check4.sh` (round 3's
   `route_run.sh`, route E) with K-UI `24e67e824a4c`'s tree and the new
   reader.
   - Every row equals `check4-route-E-a1.jsonl`, the module's digest
     aside. READY 195.
   - The production admission of the packaged reader on the CD music route
     passes.
7. **The stage's answers at both ends:** A1's `check6.sh` at the base end
   and at the new end, with this spec's `stage_compare.py` against A1's
   check 7. All 195 records must have the same record and the same
   answers, and the named lines must be equal.
8. **Other modules keep their bytes:**
   - A1's `check5.sh` between the base commit and commit 2: the earlier CD
     music recipe, the installed and Test 84 duals, the physical root, the
     24 Windows CE recipes;
   - the CART lease reader, rebuilt, equals `be05b52800ec`'s packaged
     bytes (it compiles `native_sdk_sci_route.c` without the switch).
9. **VGA:** `make test-game-vga`; `tools/check_native_test_vga.py` on the
   new reader: the handoff, the catalog and the packaged boot stage.
10. **Room** within 3.6's stop rule (this spec's `room.sh` on the base and
    new builds).
11. **gui-lines:** `python3 tools/check_gui_lines.py --installed-has 40a75f06`
    before the build and again before packaging.

One independent read of commit 1.

## 9. Delivery

A manual-copy ZIP, named in America/Chicago time with the builds:
`KUI-CD-Music-s4fam-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the base reader, the
  baseline for the timed runs and the way back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: K-UI (module-only), the CART lease reader, KUPs, banks,
selection records, settings, cards, saves, games. The README's first step:
confirm that the Diagnostics page's first line names the base's K-UI build
(no photo). Before packaging: `runtime_package verify` on both modules.

## 10. The console round

**Settings.** Background loading New (X), CD music On, Virtual VMU Off. Use
the same images, card and settings for every run. Do a cold CD boot from
the copied root before each launch (not Restart K-UI). The owner records
each launch on a phone video. End each launch with the report gesture once
the game plays, so `STREAM.TXT` names the reader's build, the program's
CRC-32 and the late route's row.

**Order.** Part A first, on the baseline; then Part B.
- **Part A, baseline:** copy
  `CONTROL/KUI/apps/games/retail-native-cdda.kui` and the blank
  `KUI/SURVEY/STREAM.TXT`. Runs A1 to A4.
- **Part B, S4:** copy `KUI/apps/games/retail-native-cdda.kui`. Runs B1
  to B4, then C1.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Launch |
|---|---|---|---|---|
| A1, A2 | base | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | first, repeat |
| A3, A4 | base | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | first, repeat |
| B1, B2 | new | Dave Mirra Freestyle BMX (PAL) | `94735121` | first, repeat |
| B3, B4 | new | F1 Racing Championship (PAL) | `69A8D955` | first, repeat |
| (A5, A6; B5, B6) | base; new | Suzuki Alstare Extreme Racing (PAL, T17703D-50), only if the owner adds it (decision 2) | `5EF8662C` | first, repeat |
| C1 | new | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | once |

**Marks to time.** A video gives all of them.
- M0: the owner starts the game in K-UI;
- M1: the reader's first screen ("LOADING OWNER IP AND EXECUTABLE");
- M2: "COLD 40 SDK ROUTE BIND BEGIN";
- M3: "COLD 41 SDK ROUTE WAITS";
- M4: the game's first picture.

Record per run:
- K-UI to bootstrap (M1 − M0);
- bootstrap to game (M4 − M1);
- the route bind (M3 − M2);
- the report's `CD RL ST` row;
- if the game plays, a few seconds of play, music, and the report gesture.

**Why these games:**
- Dave Mirra PAL has the largest saving and is the owner's complaint
  (early family, nesting handler).
- F1 Racing Championship is the other family kind (full family, 2 scans
  of 4 removed).
- Suzuki PAL is a small early-family image with a saving near the video's
  resolution. It adds four launches for little more evidence.
- All three played on the late route on `75805fbde542` or round 3's reader.

**Why first and repeat:** AGENTS.md's measurement checkpoint. The stage
keeps nothing between launches, so M3 − M2 should be the same each time.
K-UI's own phase differs (it stores the record for F1, not for Dave Mirra).

**Why the baseline runs:** no console timing of COLD 40 exists (diagnosis
4). The checkpoint asks for a measured baseline with the same settings.

**Why C1, the one control:**
- Every structural bind now runs the renamed discovery, which writes the
  record. Every address after the change moves by up to 224 bytes.
- Vigilante 8 PAL is an early-family program that is not a late row. It
  binds through the discovery at its heap call ("SDK SCI ROUTE READY /
  LEVEL 1") and was accepted with music on this line (round 1b).
- It shows that an ordinary structural bind is unchanged.
- Host checks 4 to 8 cover every other program's route, record and the
  other readers' bytes. No second control.

**Not run:** Dave Mirra US and Suzuki US. They take the same code path
(4.2), and check 4 shows their records unchanged.

**The decision it answers:** does COLD 40 to COLD 41 shorten by about 0.4
to 0.65 s on Dave Mirra and by about half on F1 Racing Championship, with
both games still binding their late route (`CD RL ST 1`) and playing with
CD music, and does Vigilante 8 play as before?

**Expected** [estimate]:
- M3 − M2: about 1.0 to 1.8 s on A1 and A2, and 0.65 to 1.15 s on B1 and
  B2; about 0.3 to 0.5 s on A3 and A4, and 0.16 to 0.26 s on B3 and B4;
- M4 − M1 shorter by the same;
- M1 − M0 the same within the owner's spread;
- all play, with `CD RL ST 1` on the late games.

| Result | Meaning | Next |
|---|---|---|
| M3 − M2 shorter by about the estimate on both games; `CD RL ST 1`; all play | S4 works | Accept S4 |
| M3 − M2 the same (within about 0.1 s) | The new reader did not run, or the scans cost less than assumed | Check the report's build line first. Otherwise read check 5's linked waiting route against the console. Diagnosis at medium effort |
| M3 − M2 several seconds on A runs | The bound is wrong (most likely the operand cache was off at the heap call, diagnosis 2.3). S4's saving is then larger, not smaller | Record it; no new change |
| A page 0x0D (no family) on a B run | The record's result was not 1 | A build defect in the record's points (3.2). Diagnosis at high effort; check 4's harness names the path |
| `CD RL` shows a refusal (ROLES, STUB, COMMON or MARK_LOST) on B runs only | The record's roles differ from the finder's | Run the same disc on CONTROL. Diagnosis at high effort: compare check 4's record with the page |
| C1 differs from its earlier accepted run, or stops | The moved stage or the renamed discovery reached it | Stop. Run it on CONTROL |
| M1 − M0 differs between A and B runs | Not S4 (K-UI is the same): the owner's spread or the card | Note it; do not attribute it to S4 |

## 11. Rebasing on S1 or round 2b

Both are being built now from `75805fbde542` with K-UI `24e67e824a4c`. S4
stacks on whichever is accepted first, then on the next. A short amendment
does it, at medium effort, as a new section 0 before commit 1.

**No overlap with their code** [code; the two specs]:
- **S1** changes `native_proof_cache_scope.inc`, the zero-tail select in
  `vmu_native_passive_stage.inc`, `check_vmu_native_cache_gateway.py`, the
  toy suite's makefile and the witness test.
- **Round 2b** changes `native_heap_restart.h`,
  `native_heap_restart_stage.inc`, the restart handler and worker, K-UI's
  heap and admission files, `Makefile.dc`, the toy suite's makefile and the
  witness test.
- **S4** changes `native_sdk_sci_route.c`, `native_sdk_sci_route.h` and
  `vmu_native_sdk_sci_route_stage.inc`, which neither touches. No spec
  names the route bind, the discovery, the finder or the late header.
- **Shared files:** only the toy suite's makefile (each adds its own flag
  block and one entry on the stamp line) and the witness test (each adds
  one statement). Both are textual merges that keep each side's lines.
- **No behaviour interaction:**
  - S1 acts at COLD 05; S4 at COLD 40.
  - Round 2b acts in the heap restart handler, after start-up, and adds
    no late row. Its three new programs are not in the late table.

**The amendment names and checks:**
1. **The base:** the accepted reader's identities (bytes, SHA-256,
   payload CRC32, word, lease, stage end), its recipe and its K-UI (round
   2b changes K-UI and the word to `0xFFC003FF`).
2. **The recipe:** the base's plus `TOY_LATE_FAMILY_REUSE=1`.
3. **Untouched route code:** `native_sdk_sci_route.c`,
   `native_sdk_sci_family.c`, `native_sdk_sci_family.inc`,
   `native_sdk_sci_route.h`, `native_sdk_sci_family.h`,
   `native_sdk_sci_late.h` and `vmu_native_sdk_sci_route_stage.inc` are
   unchanged from `04cab01c` (`git diff --stat`).
   - If so, `proto.patch` applies as it is, and checks 3 to 5 need no new
     expected outputs.
   - If one changed, the amendment re-runs this step's
     `family_reuse.sh` and `same_text.py` first.
4. **Check 1's bytes:** the base recipe without the flag gives the base's
   bytes.
5. **Checks 6 and 7's counts:** the base K-UI's READY count (195, or 198
   with round 2b's K-UI and word). Check 7 runs at the base's end and at
   the new end, against the base's own stage-check output.
6. **Room:** 3.6's stop rules, measured from the base.
7. **The console round:** CONTROL becomes the base's reader; the README
   names the base's K-UI build.
8. **Main and the GUI lines:** verify remote Main and merge it if it
   moved; run `check_gui_lines.py` (with `--installed-has` for the base's
   K-UI change).

## 12. Owner decisions

1. **Approve S4** as specified:
   - the discovery's record reused on the waiting route;
   - the finder kept as the fallback;
   - the CD music reader only (the only reader with the route);
   - recipe flag `TOY_LATE_FAMILY_REUSE`;
   - built at high effort, after its base is accepted (section 11).

   S4 is last in the diagnosis's order (after S1, S3 and S2). The owner
   says when.
2. **Two games or three:** recommended two (Dave Mirra PAL, F1 Racing
   Championship), eight timed launches and one control. Adding Suzuki PAL
   makes twelve.
3. **The baseline runs** in the same session: recommended. They cost four
   launches (six with Suzuki). Without them the comparison rests on the
   estimate only, which AGENTS.md's checkpoint does not allow.
4. **The fallback:** keep it (recommended). Dropping it saves at least
   2.6 KB of stage, but turns an argument refusal into "no family". That
   refusal is unreachable today (5.3).
5. **Video:** needed. The change is 0.1 to 0.65 s inside the bootstrap,
   visible only between the COLD 40 and COLD 41 lines.

## 13. Not established

- Nothing here was built for delivery or run on a console. The prototype
  was built on the host only, for step 0.
- **Every time is an estimate.** COLD 40 has never been timed on the
  console. The per-pass costs and the cache state at the heap call are
  the diagnosis's assumptions.
- **The linked SH-4 searches on the originals:** not executed in an
  emulator. Their answers rest on the same source compiled for the host
  (5.5) and the linked reads (check 5).
- **The memory at the heap call:** the five images were checked as files
  and under 5,000 mutations, not on the start-up model's memory at that
  call. A hardware DMA into the image between the two points is excluded
  by reasoning (5.4), not by measurement.
- **The finder's missing early shapes** (5.2): a finding, not a fault that
  affects an accepted program. S4 does not change the finder. Other uses of
  the finder (K-UI, the standalone reader, the Smash children) were not
  reviewed for it.
- Vigilante 8 PAL has not yet run on `75805fbde542` (S1's round runs it on
  that reader). If S4 is built after S1, its result is the comparison.

## 14. Effort per later step

Under AGENTS.md's 14 December rule. The strongest model is used only with
the owner's go-ahead, and only after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| The rebase amendment (section 11) | medium | off |
| The build from this spec (step 0, commits 1 and 2, checks 1 to 11) | high (reuses the discovery's own checks; no new proof) | off |
| The one independent read | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading a console result that is as expected | medium | off |
| A result with no saving | medium | off |
| A page or a `CD RL` refusal on a B run | high | off |
| A stop whose cause the page does not show | max; the strongest model only with the owner's go-ahead | off |

## 15. Working names

- **S4:** the waiting route reuses the discovery's family.
- **Switch:** `KUI_NATIVE_SDK_SCI_FAMILY_REUSE`; recipe flag
  `TOY_LATE_FAMILY_REUSE`.
- **Discovery under the switch:** `kui_native_sdk_sci_route_discover_family`;
  record `struct kui_native_sdk_sci_route_family`; `NOT_RUN` = 2.
- **The finder:** `kui_native_sdk_sci_family_find`, unchanged.
- **Marks M0 to M4:** section 10.
