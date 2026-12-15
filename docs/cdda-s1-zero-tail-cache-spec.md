<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: fix S1, the stage's zero-tail check in a guarded cached scope

Written 15 December 2026 (CST), from the round 3 console diagnosis
([diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md),
sections 2.2 and 3.2, row S1). **Not built. Not run on a console.** For a
build at high effort. The evidence is in
[`evidence/cdda-s1-zero-tail-cache-spec/`](evidence/cdda-s1-zero-tail-cache-spec/README.md).
It follows the A1 spec ([cdda-disc-check-a1-spec.md](cdda-disc-check-a1-spec.md))
in form.

Tags: [code] this repository's source at `3b6a3017`; [linked] read in the
delivered reader's own bytes (our build, not a game); [record]; [console];
[count] a host count; [estimate] arithmetic on counts and stated rates;
[inference]; [design] a choice made here. No game file was read for this
spec.

## In short

- **The cost** [code, linked; the diagnosis 2.2]. On a zero-tail launch the
  CD music reader's stage checks the file's tail before it replays K-UI's
  record (`native_zero_tail_select`, `vmu_native_passive_stage.inc:330-338`).
  The relay runs with the operand cache off (CCR `0x908`,
  `retail_stage.S:356`, `:435`). The check is called directly, so its image
  reads, literal loads and stack accesses are all uncached: about 3 to 5 s
  for each of the six zero-tail programs [estimate]. The extent, CRC,
  discovery and replay proofs already run in guarded cached scopes
  (`native_proof_cache_scope.inc`).
- **The change** [design]. One behaviour change, in the CD music reader's
  stage only, under a new switch `KUI_NATIVE_CACHED_ZERO_TAIL` (recipe flag
  `TOY_ZERO_TAIL_CACHED`):
  - a new entry `kui_vmu_native_cached_zero_tail` in
    `native_proof_cache_scope.inc`: the extent scope's 54 instructions and 8
    literals exactly, with its proof literal naming
    `kui_vmu_native_program_zero_tail` instead of
    `kui_vmu_native_program_extent`;
  - `native_zero_tail_select` calls that entry instead of the proof.
  - The proof's code, its arguments and its answer do not change.
- **The guard** is the extent scope's, unchanged: run through P2; only when
  CCR reads `0x100` enable `0x909`; call the proof; purge all 16 MiB of RAM
  (OCBP); restore `0x808|0x100`. Any other CCR calls the proof with no
  change. The extent scope runs just before, in the same relay, on every
  CD music launch, and is accepted on the console.
- **Which readers** [code, count]. Only the CD music reader compiles the
  zero-tail check: every other installed recipe (28 inventory steps, the CART
  lease reader) compiles the stage without `KUI_NATIVE_ZERO_TAIL`. K-UI has
  its own copy of the check, in its own code, not in a stage (section 4). So
  S1 reaches every launch family that has this pass. Inside the reader it
  covers every zero-tail record, not named titles.
- **Saving** [estimate]: about 1.6 to 4.5 s per zero-tail launch (Dave Mirra
  1.8 to 4.5 s). **Room** [estimate]: the stage grows by 140 bytes; stop
  above 192.
- **Step 0 of this spec** (host, run): the reach above; the delivered reader's
  linked proof writes only its own 60-byte stack frame, calls only
  `direct()` (no stores), and is the same code as round 3's, where the
  diagnosis counted it; the baseline records give zero-tail answers for
  exactly the six programs.
- **Console** (section 9): the owner times Dave Mirra PAL and Star Wars
  Demolition PAL, first and repeat launches, on the CONTROL reader
  `75805fbde542` and then on the new one; one control, F1 Racing
  Championship (PAL).
- **Estimate**: one build at high effort, one console round, 0 or 1 fix
  round.

## 1. Baseline and scope

- **The base** [record: [cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md),
  `accepted-progress.md`]: K-UI `24e67e824a4c` with the CD music reader
  `75805fbde542` (376,232 bytes, SHA-256
  `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd`,
  payload CRC32 `F3DC12C1`, word `0xFF8003FF`, lease 0x47000, stage end
  `8CED8188`), source `75805fbd`. Accepted 15 December for Dave Mirra ×2;
  Suzuki and F1 Racing Championship played on it again as controls. Star
  Wars Demolition ×2 and Vigilante 8 ×2 were accepted on this line's
  earlier readers (rounds 1 and 1b) and have not run on `75805fbde542`.
  The owner reports zero-tail games slow to reach the bootstrap and slow
  to leave it [console].
- **The recipe**: A1's (`docs/evidence/cdda-disc-check-a1/build.sh new`,
  round 3's recipe with `TOY_DISC_CHECK_PASS=1`) plus
  `TOY_ZERO_TAIL_CACHED=1`.
- **Kept as it is:** K-UI `24e67e824a4c`; the CART lease reader
  `be05b52800ec`; every other reader and module; the delivered native
  candidate `f8807cb16561` (AGENTS.md's measurement checkpoint: S1 does not
  touch it, check 5).
- **Conditions before commit 1:**
  1. The owner approves this spec (section 10, decision 1).
  2. Verify remote Main's head and merge it if it moved. This is a
     module-only delivery: `python3 tools/check_gui_lines.py --installed-has
     40a75f06` (the late route's K-UI side, in `24e67e824a4c`; A1 used the
     same).
  3. The build's step 0 (section 7).
- **In scope:** the scope entry (3.2), the call (3.3), the recipe switch
  (3.4), host tests (section 6).
- **Not in scope:** K-UI; every other reader (section 4); S2, S3 and S4
  (section 12); the extent, CRC, discovery and replay scopes' bytes; menus,
  start-up, branding, the updater.
- **By the owner's standing request of 5 December:** the build's step 0 and
  the checks in section 7, and no more. One independent read.

## 2. The behaviour change

| Launch | Today (`75805fbde542`) | With S1 |
|---|---|---|
| A zero-tail record (K-UI's record names fewer bytes than the file, and the extent proof gave the whole file) | The zero-tail check runs with the operand cache off: about 3 to 5 s between "COLD 05 NATIVE RESOLUTION BEGIN" and "VERIFIED ZERO TAIL" | The same check, the same arguments, the same answer, with the operand cache on: about 0.7 to 1.2 s |
| Any other record | `native_zero_tail_select` returns before the call (`named>=exec_bytes`, or `whole_bytes` 0) | Unchanged: the scope is never entered |
| The relay's CCR is not `0x100` (an unknown profile) | The check runs uncached | The check runs uncached, CCR untouched (the guard's other branch) |
| A zero-tail record whose tail fails the check | No line; the stage replays nothing for the prefix and scans the whole file | The same, sooner |

[code: `vmu_native_passive_stage.inc:330-338`;
`vmu_native_heap_probe_stage.c:1222-1230`; the extent scope
`native_proof_cache_scope.inc:366-448`]

Screen lines, the report and everything after "VERIFIED ZERO TAIL" do not
change. The six zero-tail programs are the only launches that reach the
changed call on round 3's route (4.2).

## 3. The design

### 3.1 Where the check runs today

[code, linked: `outputs/linked-read.txt`; `75805fbde542`'s payload run at
`8CDFE000`]
- The relay (`kui_retail_game_resume`, `retail_stage.S:334-377`) purges RAM,
  sets CCR `0x908` (instruction cache on, operand cache off; it reads back
  `0x100`), moves to the stage stack `8CFF0000`
  (`KUI_RETAIL_STAGE_STACK`) and calls `kui_retail_stage_relay`.
- `kui_retail_stage_relay` calls the extent proof through
  `kui_vmu_native_cached_extent` (COLD 03 to 04,
  `vmu_native_heap_probe_stage.c:1190-1206`), then, for the whole file,
  `native_zero_tail_select()` (COLD 05, `:1222-1226`), then the replay
  through `kui_vmu_native_cached_resolution_replay`. Only display lines and
  `exec_bytes` stores lie between the extent scope's return and the select.
- In the linked reader: the extent scope at `8CE241C0` (140 bytes with its
  literals; proof literal `8CE0D5E8`); `native_zero_tail_select` at
  `8CE016B8` to `8CE01724` calls the seed reader `8CE209FC`, then the proof
  `8CE0D370` with R4 = R6 = `8C010000`, R5 = `exec_bytes`, R7 = the named
  prefix, then `retail_display_line` `8CE0B0D8` with the line.

### 3.2 The scope entry

[design] In `src/loader/native_proof_cache_scope.inc`, after the extent
block's `#endif`:

```asm
#if KUI_NATIVE_CACHED_ZERO_TAIL
#if !KUI_NATIVE_CACHED_EXTENT || !KUI_VMU_NATIVE_CACHED_CODE
#error "The zero tail's cache scope is the extent scope's (docs/cdda-s1-zero-tail-cache-spec.md 3.2)"
#endif
/* docs/cdda-s1-zero-tail-cache-spec.md 3.2: the extent scope, unchanged,
 * around the zero-tail proof. Same four register arguments and bool result,
 * same CCR guard, same whole-RAM publication before CCR is restored. */
    .align 2
    .global __kui_native_cached_zero_tail
    .set __kui_native_cached_zero_tail,1
    .global C(kui_vmu_native_cached_zero_tail)
    .type C(kui_vmu_native_cached_zero_tail),@function
C(kui_vmu_native_cached_zero_tail):
    ... the 54 instructions of kui_vmu_native_cached_extent, labels renamed
        .Lzero_tail_* ...
.Lzero_tail_proof: .long C(kui_vmu_native_program_zero_tail)
    ... the other seven literals as the extent scope's ...
    .size C(kui_vmu_native_cached_zero_tail),.-C(kui_vmu_native_cached_zero_tail)
#endif
```

- The body is a copy, not a macro shared with the extent scope, so every
  build without the switch preprocesses `native_proof_cache_scope.inc` as
  today (check 2), and the extent scope keeps its bytes in every reader.
- The linked body must equal the extent scope's pinned body
  (`check_extent_scope`, `tools/check_vmu_native_cache_gateway.py:652-698`):
  the same 54 halfwords; literals: its own P2 continuation, `FF00001C`,
  `0x100`, `0x909`, the zero-tail proof, `8C000000`, `8D000000`, `0x808`.
- The arguments are not inspected: the scope forwards R4 to R7 untouched,
  as the extent scope does. The fourth is a size here, not a pointer; the
  extent scope does not read it either.

### 3.3 The call

[code: `vmu_native_passive_stage.inc:330-338`; design] In
`native_zero_tail_select()`, the existing pattern of the extent call
(`vmu_native_heap_probe_stage.c:1190-1198`):

```c
#if KUI_NATIVE_CACHED_ZERO_TAIL
    /* docs/cdda-s1-zero-tail-cache-spec.md 3.3: the same pure proof in the
     * extent scope's operand-cache scope. */
    extern bool kui_vmu_native_cached_zero_tail(const void *,size_t,uint32_t,size_t);
#define native_zero_tail_proof kui_vmu_native_cached_zero_tail
#else
#define native_zero_tail_proof kui_vmu_native_program_zero_tail
#endif
    if(named>=exec_bytes || !native_zero_tail_proof((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
       exec_bytes,KUI_RETAIL_EXEC_ADDRESS,named)) return;
#undef native_zero_tail_proof
```

- Without the switch the macro expands to today's name, so the
  preprocessed text is today's (check 2).
- Guards, new, at the top of the `#if KUI_NATIVE_ZERO_TAIL` block: `#error`
  for the switch without `KUI_NATIVE_ZERO_TAIL`, `KUI_NATIVE_CACHED_EXTENT`
  or `KUI_VMU_NATIVE_CACHED_CODE`, and with `KUI_NATIVE_PHYSICAL_DISC`.
- `retail_display_line("VERIFIED ZERO TAIL")` and the two stores stay after
  the scope's return, with the operand cache off as today.

### 3.4 The switch and the recipe

- `Makefile.vmu-native-toy-suite`: `TOY_ZERO_TAIL_CACHED ?= 0`. With 1 it
  needs `TOY_ZERO_TAIL=1` (an error otherwise) and adds
  `-DKUI_NATIVE_CACHED_ZERO_TAIL=1` to `FLAGS` and `NATIVE_FLAGS`, with a
  comment naming this spec, as `TOY_ZERO_TAIL` does. Any other value is an
  error. Add it to the configuration stamp's line (`:1506`).
- The reader's recipe: A1's `build.sh new <label>` plus
  `TOY_ZERO_TAIL_CACHED=1`.
- `tests/test_games_native_witness.py`: its pins unchanged, plus one
  statement: `KUI_NATIVE_CACHED_ZERO_TAIL` appears in the makefiles only on
  the toy suite's two flag lines.
- The default is 0 only so that the A1 recipe without the flag rebuilds
  `75805fbde542` (check 1). Every later CD music recipe carries it, as the
  recipes carry every earlier round's flag. No title selects it.

### 3.5 Why the check is safe in the scope

The cold cache rule asks that a proof in a cached scope be pure: it reads
the immutable image, writes only its private stack (and its own output), and
the scope publishes RAM before the operand cache goes off again
([shared-native-cold-cache.md](shared-native-cold-cache.md);
`native_cold_cache_policy.h`).

- **What it reads** [code, linked]. `kui_vmu_native_program_zero_tail`
  (`vmu_native_program.c:126-170`) reads the image's bytes `[0, n)` through
  `p` (R11, P1 `8C010000`), its own literals (constants and the address of
  `direct()`) and its own stack. `direct()` reads only its literals.
- **What it writes** [linked: `outputs/linked-read.txt`]. Its 277
  instructions hold 16 stores, all through R15: seven pushes, `sts.l pr`, and
  eight stores into its 28-byte local area. Its frame is 60 bytes. It calls
  only `direct()` (twice, `8CE0D08C`), which has no store and no call. It
  returns a bool in R0. No output object, no global, no hook, no SDK or
  card call. The scope adds its own 12-byte frame (R8, R9, PR), written
  before the cache goes on. So the scope's whole write set is 72 bytes of
  the stage stack below `8CFF0000`.
- **The same code as counted** [linked: `outputs/same-proof.txt`]. The proof
  in `75805fbde542` equals round 3's `40a75f064390` (where the diagnosis read
  and counted its loops), 632 bytes to its literal pool's end, apart from
  one relocated word (the address of `direct()`, at the same offset from
  the proof); `direct()` is byte-identical.
- **The game's memory is unchanged** [code, inference]. The image is only
  read. The stack lies at the top of RAM, above the stage (`8CED8188`) and
  far above any image end (at most `8C010000` + 12 MiB by the proof's own
  bound). Nothing else is written. With the scope, memory holds the same
  bytes afterwards as without it.
- **Write-back and purge** [code]. CCR `0x909` turns on the operand cache
  with CB = 0, so P1 is write-through, and with OCI = 1, which invalidates
  every line on entry. The relay had the operand cache off and had purged
  RAM, so no line was dirty to lose. Every access in the scope is P1 (image,
  stage literals, stack), so no line becomes dirty either. At exit the
  scope still purges all 16 MiB (OCBP, `8C000000` to `8D000000`) before
  writing `0x808|0x100`, so no stale line survives into a later cached
  phase. This is the extent scope's contract; `ExtentGateway`
  (`check_vmu_native_cache_gateway.py:561-650`) models it more strictly (a
  cached write is unreadable uncached until the purge).
- **The guard** [code]. Reused, not new: the extent scope's. Through P2 it
  reads CCR; only an exact `0x100` (instruction cache on, operand cache off,
  normal index, the relay's profile) is changed to `0x909`, with eight NOPs
  after each CCR write; any other value calls the proof with CCR untouched
  and no purge. The extent scope does not test SR, MMUCR, the source bounds
  or the stack, as the CRC and discovery scopes do. It relies on the
  relay's state, which is the same at the select as at the extent call
  (3.1). The stronger CRC-scope guard is not used: it would be a new scope
  shape for this proof.
- **Not in the scope**: the seed read, the screen line, the stores to
  `exec_bytes` and `native_zero_tail`, the replay. They run as today.

### 3.6 Report row, screen line, entry word, K-UI

[design]
- No report row, no screen line, no capability bit. The word stays
  `0xFF8003FF`, so K-UI `24e67e824a4c` admits the reader as it admits
  `75805fbde542` (check 4).
- K-UI does not change. A module-only round: the README names the K-UI
  build the Diagnostics page's first line must show, `24e67e824a4c`.

### 3.7 Room

[estimate] The entry is 54 halfwords and 8 literals, 140 bytes, 4-byte
aligned. The select's call changes one literal; its size does not change.
Stage about +140 bytes (+144 with alignment), end about `8CED8214`, about
163,300 bytes below `8CF00000`. Worker, auxiliary, front page, low reader
and low hook: no change (the switch is read only by the stage's two files).
Base (A1's `check7-room.txt`): stage end `8CED8188`; front page 2,236 of
4,096; file 376,232.

**Stop rule:** stop and ask if the stage grows by more than 192 bytes, or
the worker, the auxiliary, the front page, the low reader or the low hook
change at all (label replaced).

## 4. Reach

### 4.1 Which installed readers have the pass

[count: `outputs/recipes.txt`, dry runs (`make -n -B`) at `3b6a3017` of
every build step of the source inventory of 11 December
(`source-inventory-2026-12-11.json`), A1's CD music recipe and the CART
lease recipe; `outputs/modules.txt`, the module files kept in this
repository's evidence]

| Recipe (installed module) | Stage with `KUI_NATIVE_ZERO_TAIL` | Extent scope | S1 |
|---|---|---|---|
| CD music reader, A1's recipe (`retail-native-cdda.kui`, `75805fbde542`) | yes (stage and `retail_stage.S`; 96 compile lines carry the switch) | yes | **yes** |
| CART lease reader (`be05b52800ec`) | no | yes | no: no pass |
| Standard `retail-boot.kui`, duals `retail-native-dual.kui` and `-a1`, Smash native menu | no | yes | no: no pass |
| Physical-disc VMU `native-disc-vmu.kui` and `-a1` | no (and `KUI_NATIVE_PHYSICAL_DISC`) | yes | no: no pass |
| Physical root, ZSO, LZO, standalone New, native CDDA raw, cooked, MDK2, Smash menu, swirl, VC2, the CE readers, probes, diagnostics, stage 1, `native-disc.kui` | no | no | no: no pass |
| The inventory's own CD music recipe (11 December flags, before round 1) | no | yes | no: superseded by A1's recipe on the card |
| K-UI (`runtime.kui`, `boot.kui`) | its own check on 3 objects (`games_retail.c`, `vmu_native_heap.c`, `vmu_native_program.c`), not a stage | no | no: not this phase (S2, S3) |

- The module files agree: of 118 kept, only the CD music readers since round
  1 (`005d600b1889`, `ccc4bb8af0f3`, `76ed0379abc9`, `40a75f064390`,
  `75805fbde542`) hold the line "VERIFIED ZERO TAIL"; 90 hold the extent
  scope's linked body [count].
- So the CD music reader is the only launch family with this pass, and S1
  covers it whole. AGENTS.md's shared-performance rule is met: no other
  family has the cost, and inside the reader the scope covers every
  zero-tail record, not named titles.
- K-UI's own zero-tail check (`start_row_extent`,
  `vmu_native_heap.c:1431-1450`) runs in K-UI, before the bootstrap. Its
  cost is the diagnosis's 2.1 (about 0.7 s, with a second SHA-256 and
  discovery around it), S2 and S3's phase, not this one.

### 4.2 Which launches reach the scope

[count: `outputs/zt-baseline.txt`, from A1's check 7 output: K-UI
`24e67e824a4c`'s records of the 195 READY programs for `75805fbde542`'s
actual file, through round 1's `stage_check.c` with the reader's stage
switches, at stage end `8CED8188`]
- Six of 195 records take the zero tail, the same six in the base and the
  prototype columns: Star Wars Demolition PAL and US, Vigilante 8: Second
  Offense PAL and US, Dave Mirra PAL and US. Each replays. Every tail is
  131,044 bytes (131,040 zero bytes and `DEADDEAD`).
- The other 189 keep their whole file and never call the check: K-UI names
  fewer bytes than the file only for a reviewed zero-tail row
  (`games_native_cache.inc:607-619`), and the select returns before the call
  when `named>=exec_bytes` [code].
- So S1 changes the timing of exactly these six launches, and no launch's
  answer.

## 5. The saving

[estimate: `outputs/bounds-s1.txt`; the diagnosis's method and assumptions:
200 MHz; 15 to 30 cycles per uncached read, 10 to 20 per uncached write; 0.7
to 1 instruction per cycle; 30 to 60 cycles per operand-cache line fill]
- Loop passes by the proof's own bounds: tail `n-4-prefix+1`, words
  `prefix/4+1`, halfwords `prefix/2+1`. These give exactly the diagnosis's
  gcov counts for Dave Mirra (131,041; 928,113; 1,856,225).
- Per pass, from the linked loops: tail 7 instructions and 1 read; word 36
  instructions, 8 reads and 4 writes; halfword 53 instructions and 11
  reads. In the scope every literal and stack access hits; the image is
  read once by each of the three loops, one line fill per 32 bytes.
- The scope's own cost: the whole-RAM OCBP loop (524,288 passes of 4
  instructions) runs from P2, so its instructions are fetched uncached:
  taken as 20 to 60 cycles a pass, 0.05 to 0.16 s (not measured).

| Program | Today | With S1 | Saving |
|---|---|---|---|
| Star Wars Demolition PAL / US | 2.9 to 5.2 s | 0.75 to 1.17 s | 1.8 to 4.4 s |
| Vigilante 8: Second Offense PAL / US | 2.7 to 4.8 s | 0.69 to 1.09 s | 1.6 to 4.1 s |
| Dave Mirra PAL | 2.95 to 5.23 s | 0.75 to 1.18 s | 1.8 to 4.5 s |
| Dave Mirra US | 2.98 to 5.29 s | 0.76 to 1.19 s | 1.8 to 4.5 s |

- On every zero-tail launch, first or repeat: K-UI stores no zero-tail
  record (round 1 spec 3.5), and the stage keeps nothing between launches.
- Every other launch: no change (the scope is not entered).
- On the screen: the interval from "COLD 05 NATIVE RESOLUTION BEGIN" to
  "VERIFIED ZERO TAIL" is almost all this check (the seed read before it is
  1,120 bytes). It should drop from about 3 to 5 s to about 1 s.
- What it does not touch: K-UI's time before the bootstrap (S2, S3), the
  replay's SHA-256 of the prefix (about 1.7 s, already cached), COLD 40 to 41
  (S4).

## 6. Commits

One behaviour change in one source commit, then a record, as A1:
1. **S1:** the scope entry (3.2), the call (3.3), the switch (3.4), with host
   tests (below).
2. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the build's evidence and the delivery record, in docs-only commits.
`docs/gui-lines.json` does not change: no K-UI is delivered.

**Host tests** [design]:
- **The scope, linked** (`tools/check_vmu_native_cache_gateway.py`, a new
  `check_zero_tail_scope(stage, self_test)` beside `check_extent_scope`,
  and a runner `tests/test_native_zero_tail_scope.py --elf STAGE
  [--old-elf OLD_STAGE] --report REPORT`):
  - pin the new entry's linked body: the extent scope's 54 halfwords and its
    literal layout, the proof literal naming `_kui_vmu_native_program_zero_tail`;
  - execute it with `ExtentGateway`, given the entry and proof names as
    parameters whose defaults are today's (so `check_extent_scope` behaves
    as now), and no output write: 24 seeds × 16 SR masks × 8 CCR profiles ×
    both results, 6,144 cases. R4 to R7 reach the proof unchanged, R0
    returns unchanged, R8 to R15 and PR are restored, CCR goes `0x909` then
    `0x908` only from `0x100`, the purge precedes the restore, and no write
    lies outside the 12-byte scope frame and the proof's frame;
  - the self-test: the extent scope's mutations (profile `0x909`→`0x908`,
    restore `0x808`→`0x809`, the purge removed, the proof literal changed,
    each NOP after a CCR write replaced) must all be rejected;
  - the select: in the stage ELF, `native_zero_tail_select`'s call literal
    names `_kui_vmu_native_cached_zero_tail`, and no literal outside the
    entry names `_kui_vmu_native_program_zero_tail`; with `--old-elf` (the
    switch-off build), the marker `__kui_native_cached_zero_tail` is absent
    and the select names the proof directly.
- **The witness test** (3.4).
- **Stack audits**: if an existing stage stack or route audit that the
  recipe's tests run names the select's callee, add the entry as a node of
  12 bytes over the proof. Do not loosen any bound.
- **Known failures at the base** (those A1's build record names) must fail
  the same way, and no other test may fail.

## 7. Checks for the build

These and no more. No game file is needed except for check 6's stage
check, which reads the originals in place as A1's did.

**Step 0** (host, before commit 1):
- Rebuild `75805fbde542` from the merged head by A1's recipe
  (`build.sh new 75805fbde542`): SHA-256 `b284a4a3…361443dd`.
- This spec's `recipes.sh` on the build's tree: the same
  `outputs/recipes.txt` (the dry runs do not set the new flag).
- **Stop rule:** if either differs, stop and ask.

1. **Switch off** (the deciding check). At commits 1 and 2, A1's recipe
   without `TOY_ZERO_TAIL_CACHED` (label `75805fbde542`) gives
   `b284a4a3…361443dd` exactly.
2. **Preprocessing, switch off.** A1's `check2.sh`, with this spec's
   `recipes.sh` dry runs and the changed files `native_proof_cache_scope.inc`
   and `vmu_native_passive_stage.inc`: every translation unit of the
   installed recipes and K-UI, preprocessed without the switch in the new and
   the base tree, equal (line markers and blank runs aside). The units that
   open a changed file are counted: `retail_stage.S`,
   `disc_vmu_stage_asm.S`, `vmu_native_heap_probe_stage.c`,
   `disc_vmu_stage.c`. This covers Standard, the duals, the Smash native
   menu, the physical-disc VMU readers, the CART lease reader and every other
   native stage without building them.
3. **Host cases:** section 6's, plus the existing host tests of the proof
   (`tests/test_vmu_native_program.c`, `tests/test_vmu_native_heap_start_row.c`)
   unchanged and passing.
4. **The linked answers, unchanged.**
   - `same_proof.py` between `75805fbde542` and the new reader: SAME PROOF
     and `direct()` equal.
   - `linked_read.py` on the new reader: the select's bytes equal the base's
     apart from its call literal (now the entry) and relocated words.
   - With check 3's execution of the entry, these show the six answers do
     not change. The proof itself is not run on the originals in the
     emulator (about 130 million instructions each); it is the same code.
5. **K-UI's answers with the actual file:** A1's `check4.sh` (round 3's
   `route_run.sh`, route E) with K-UI `24e67e824a4c`'s tree and the new
   reader: every row equal to `check4-route-E-a1.jsonl`, the module's digest
   aside. READY 195. The production admission of the packaged reader on the
   CD music route passes.
6. **The stage's answers at both ends:** the stage end moves, so A1's
   `check6.sh` at `8CED8188` and at the new end: 195 records, the same
   records and answers; `zt_baseline.py` on the new output gives the same
   six zero-tail records.
7. **Other modules keep their bytes:** A1's `check5.sh` between `3b6a3017`
   and commit 2 (the CD music reader `2169b7ca8619` recipe, the installed and
   Test 84 duals, the physical root, the 24 Windows CE recipes), and the CART
   lease reader rebuilt equal to `be05b52800ec`'s packaged bytes.
8. **VGA:** `make test-game-vga`; `tools/check_native_test_vga.py` on the
   new reader: the handoff, the catalog and the packaged boot stage.
9. **Room** within 3.7's stop rule (A1's `room.sh`, with the base build
   `75805fbde542` and the new one).
10. **gui-lines:** `python3 tools/check_gui_lines.py --installed-has 40a75f06`
    before the build and again before packaging.

One independent read of commit 1.

## 8. Delivery

A manual-copy ZIP, named in America/Chicago time with the builds:
`KUI-CD-Music-s1zt-<DDMMMYYYY>-<HHMM>-CST-24e67e824a4c-<reader build>.zip`.
It holds:
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `75805fbde542`, the
  baseline for the timed runs and the way back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: K-UI (module-only), the CART lease reader, KUPs, banks,
selection records, settings, cards, saves, games. The README's first step:
confirm that the Diagnostics page's first line names K-UI `24e67e824a4c`
(no photo). Before packaging: `runtime_package verify` on both modules.

## 9. The console round

Background loading New (X), CD music On, Virtual VMU Off; the same images,
card and settings for every run; a cold CD boot from the copied root before
each launch (not Restart K-UI). The owner times each launch with a stopwatch
or a phone video. End each launch with the report gesture once the game
plays, so `STREAM.TXT` names the reader's build and the program's CRC-32.

**Order.** Part A first, on the baseline; then Part B.
- **Part A, baseline:** copy `CONTROL/KUI/apps/games/retail-native-cdda.kui`
  (`75805fbde542`, the reader already on the card) and the blank
  `KUI/SURVEY/STREAM.TXT`. Runs A1 to A6.
- **Part B, S1:** copy `KUI/apps/games/retail-native-cdda.kui`. Runs B1 to
  B6, then C1.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Launch |
|---|---|---|---|---|
| A1, A2 | `75805fbde542` | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | first, repeat |
| A3, A4 | `75805fbde542` | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | first, repeat |
| B1, B2 | new | Dave Mirra Freestyle BMX (PAL) | `94735121` | first, repeat |
| B3, B4 | new | Star Wars Demolition (PAL) | `ED2B99ED` | first, repeat |
| A5, A6 | `75805fbde542` | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | first, repeat |
| B5, B6 | new | Vigilante 8: Second Offense (PAL) | `8B124A00` | first, repeat |
| C1 | new | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | once |

**Marks to time** (a video gives all of them; a stopwatch at least M0, M1
and M4):
- M0: the owner starts the game in K-UI;
- M1: the reader's first screen ("LOADING OWNER IP AND EXECUTABLE");
- M2: "COLD 05 NATIVE RESOLUTION BEGIN";
- M3: "VERIFIED ZERO TAIL";
- M4: the game's first picture.

Record per run: K-UI to bootstrap (M1 − M0), bootstrap to game (M4 − M1),
and the zero-tail check (M3 − M2). If the game plays: a few seconds of play
and the report gesture.

- **Why these two games:** the accepted zero-tail set has three titles. Dave
  Mirra PAL is the largest prefix (3.71 MB), the owner's complaint and a
  late-route program (heap 3/2, exit family 7). Star Wars Demolition PAL is
  the other heap family (5, exit family 4) with no late route. Vigilante 8
  is heap 3/2 like Dave Mirra (decision 3 adds it).
- **Why first and repeat:** AGENTS.md's measurement checkpoint. No
  zero-tail record is stored, so both launches should take the same time:
  together they give the spread of the owner's timing.
- **Why the baseline runs:** no console timing of this phase exists
  (diagnosis 4). The checkpoint asks for a measured baseline with the same
  settings. The baseline module is `75805fbde542`, in the ZIP's CONTROL
  folder.
- **Why C1 (the one control):** every address in the stage after the new
  entry moves (about 140 bytes), and every launch runs the moved stage.
  F1 Racing Championship is a whole-file, late-route program that does not
  reach the scope and played on `75805fbde542` (58.9 s, none dry). It
  shows that an ordinary launch is unchanged on the new reader. Host checks
  5 to 7 cover every other program's route, record and the other readers'
  bytes. No second control.
- **Not run:** Star Wars Demolition US, Vigilante 8 US and Dave Mirra US:
  the same code path (4.2); check 6 shows their answers unchanged.

**The decision it answers:** does the stage's zero-tail check take about 1 s
instead of about 3 to 5 s, with Dave Mirra and Star Wars Demolition still
starting and playing with CD music; and does F1 Racing Championship play as
before.

**Expected** [estimate]: M3 − M2 about 3 to 5 s on A1 to A4 and about 1 s
on B1 to B4; M4 − M1 shorter by about the same; M1 − M0 the same within
the owner's spread (K-UI is unchanged). All five play.

| Result | Meaning | Next |
|---|---|---|
| M3 − M2 shorter by 1 s or more on both games; all play | S1 works | Accept S1; then S3, S2, S4 by the diagnosis's order, each its own spec |
| M3 − M2 the same (within about 0.5 s) | The scope did not engage, or uncached reads cost less than assumed | Check the report's build line: `75805fbde542` means the old reader ran. Otherwise read the linked scope (check 3's model) against the console's CCR. Diagnosis at medium effort |
| No "VERIFIED ZERO TAIL" on B1 to B4; "NO MATCHING NATIVE CACHE - SCANNING" | The entry returned false | A build defect: the scope's forwarding. Diagnosis at high effort (check 3's model names the path) |
| A page, a fault or a hang after "VERIFIED ZERO TAIL" on B runs only | Something after the scope differs | Run the same disc on CONTROL. A page that names its check: high effort; a hang with no page: [lease-starves-pool.md](lease-starves-pool.md) first, then max effort |
| C1 differs from its A1 result | The moved stage reached it | Stop. Run it on CONTROL |
| Star Wars Demolition stops on A3 or A4 (the baseline) | Not S1: its first run on `75805fbde542` (it was accepted on round 1's reader) | Stop; note the page. A1's reach (exit family 4, `entries[1]` unhooked) is the first suspect; diagnosis by the page |
| M1 − M0 differs between A and B runs | Not S1 (K-UI is the same): the owner's timing spread, or the card | Note it; do not attribute it to S1 |

## 10. Owner decisions

1. **Approve S1** as specified: the extent scope's copy around the
   zero-tail check, in the CD music reader only (the only reader with the
   pass), recipe flag `TOY_ZERO_TAIL_CACHED`, built at high effort.
2. **The baseline runs** (A1 to A4) in the same session: recommended. They
   cost four launches; without them the comparison rests on the estimate
   only, which AGENTS.md's checkpoint does not allow.
3. **Two games or three:** recommended two (Dave Mirra PAL, Star Wars
   Demolition PAL), eight timed launches and one control. Adding Vigilante 8
   PAL makes twelve.
4. **Video or stopwatch:** a phone video gives M2 and M3, the interval S1
   changes. A stopwatch alone gives only K-UI to bootstrap and bootstrap to
   game, where S1's 2 to 4 s sit inside a longer phase.
5. **The scope's purge** stays the extent scope's (all 16 MiB, about 0.05 to
   0.16 s, estimated). A purge of the stack frame only, as the CRC scope
   does, would be a new scope shape; not proposed.

**The owner's choices (15 December 2026):** asked to approve decisions 1
to 5 with two games, the owner answered "Add Vigilante 8". Recorded: S1
approved as specified; the baseline runs in the same session; three games
(Vigilante 8: Second Offense PAL added, runs A5, A6, B5, B6: twelve timed
launches and one control); video; the extent scope's purge. The build
waits for round 2b's console result and is then rebased on its reader by a
short amendment (the CONTROL reader becomes round 2b's).

## 11. Not established

- Nothing here was built or run on a console. The design was not
  prototyped; the room is an estimate.
- **Every time is an estimate.** The uncached read and write costs, the
  P2 instruction-fetch cost of the purge loop and the cached line-fill cost
  are assumed, not measured on this console. No console timing of this
  phase exists.
- **How much of the owner's "slow to leave the bootstrap" this is.** The
  replay's SHA-256 (about 1.7 s, cached) and COLD 40 to 41 (S4) also lie in
  that phase.
- **The linked proof on the originals**: not executed in the emulator; its
  answers are carried by identical code (check 4) and the host stage check
  (check 6).
- The extent scope's guard does not test SR or MMUCR; S1 relies on the
  relay's state, as the extent scope does (accepted on the console, not
  separately proved here).
- K-UI's phase before the bootstrap: unchanged by S1 (S2, S3).

## 12. Later

The diagnosis's other speed fixes, each its own behaviour change, spec and
console comparison (diagnosis 3.2). Not part of this round.

| | Change | Saves [estimate] |
|---|---|---|
| S2 | K-UI: the prefix's SHA-256 from the pass that hashes the whole file | about 1.7 s per zero-tail launch |
| S3 | K-UI: store zero-tail records under a key the next launch asks for | 4 to 9 s on every repeat launch |
| S4 | The stage's waiting route reuses the first proof's family | 0.6 to 1.1 s (Dave Mirra), 0.2 to 0.3 s (Suzuki) |

The diagnosis's order after S1: S3, then S2, S4 last.

## 13. Effort per later step

Under AGENTS.md's 14 December rule. The strongest model is used only with
the owner's go-ahead, and only after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| The build from this spec (step 0, commits 1 and 2, checks 1 to 10) | high (reuses the accepted extent scope for one more pure proof) | off |
| The one independent read | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading a console result that is as expected | medium | off |
| A result with no saving (the scope did not engage) | medium | off |
| A page that names its check after S1 | high | off |
| A stop whose cause the page does not show | max; the strongest model only with the owner's go-ahead | off |
| S2, S3, S4, each spec and build | high | off |

## 14. Working names

- **S1:** the stage's zero-tail check in the extent scope's cached scope.
- **Switch:** `KUI_NATIVE_CACHED_ZERO_TAIL`; recipe flag `TOY_ZERO_TAIL_CACHED`.
- **Entry:** `kui_vmu_native_cached_zero_tail`; marker
  `__kui_native_cached_zero_tail`.
- **Proof:** `kui_vmu_native_program_zero_tail`, unchanged.
- **Marks M0 to M4:** section 9.
