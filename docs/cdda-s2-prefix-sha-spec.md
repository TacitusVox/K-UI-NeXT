<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: fix S2, K-UI takes the zero-tail prefix's SHA-256 from the whole-file pass

Written 15 December 2026 (CST), from the round 3 console diagnosis
([diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md),
sections 2.1 and 3.2, row S2). **Not built. Not run on a console.** For a
build at high effort. The evidence is in
[`evidence/cdda-s2-prefix-sha-spec/`](evidence/cdda-s2-prefix-sha-spec/README.md).
It follows the S1 spec ([cdda-s1-zero-tail-cache-spec.md](cdda-s1-zero-tail-cache-spec.md))
in form. S3, its companion, is
[cdda-s3-zero-tail-store-spec.md](cdda-s3-zero-tail-store-spec.md).

Tags: [code] this repository's source at `04cab01c` (K-UI's sources build
to `24e67e824a4c`'s bytes there, step 0); [record]; [console]; [count] a
host count; [estimate] arithmetic on counts and stated rates; [inference];
[design] a choice made here. The originals were read in place by the host
harness, with `python3 -I` for the corpus list; no game bytes are in the
evidence.

## In short

- **The cost** [code; the diagnosis 2.1]. On a zero-tail launch K-UI cuts
  the executable to its row's prefix
  (`games_native_cache.inc:612-619`). The cut calls
  `kui_vmu_native_heap_start_row_extent`, which hashes the 3.4 to 3.8 MB
  prefix afresh (`vmu_native_heap.c:1436-1443`), although K-UI hashed the
  whole file a moment before with resumable 64 KiB states
  (`kui_sha256_prefix_hash`, `games_native_cache.inc:433`). About 1.5 to
  1.7 s per zero-tail launch [estimate].
- **The change** [design]. One behaviour change, in K-UI only, under a new
  switch `KUI_NATIVE_ZERO_TAIL_MARKS` (Makefile.dc variable
  `GUI_ZERO_TAIL_MARKS ?= 1`):
  - `kui_vmu_native_heap_start_row_extent` takes the whole-file pass's
    marks and gets the prefix's SHA-256 with `kui_sha256_prefix_digest`,
    which resumes from the nearest 64 KiB state and hashes at most 64 KiB
    more;
  - the one caller passes `&image_marks`.
  - The answer, the cut, the record and every log line do not change.
- **Which launches** [code, count]: only zero-tail rows, which only the
  CD music reader admits (bit 26, Virtual VMU Off). Six of the 426: Star
  Wars Demolition ×2, Vigilante 8: Second Offense ×2, Dave Mirra ×2. Every
  other launch never reaches the changed hash.
- **Step 0, run on the host** (section 7):
  - switch off gives K-UI `24e67e824a4c`'s bytes (`ffe0156e…`) exactly;
  - the 426 answers are unchanged (round 3's route E as A1 ran it, and a
    two-launch run that compares every field);
  - the SHA-256 over the executable drops by 3.34 to 3.74 MB on exactly the
    six rows, and nowhere else.
- **Saving** [estimate]: 1.5 to 1.7 s per zero-tail launch at the median
  rate (1.3 to 3.7 s over the observed rates), first and repeat alike.
- **Room** [count]: K-UI's code grows by 224 bytes. On `24e67e824a4c`,
  which has 64 bytes left, that crosses `8C21E000` once under round 3's
  section 0 rule: the second segment moves to `8C220000`, `runtime.kui`
  grows by exactly 8,192 bytes. On round 2b's K-UI (which crosses first)
  it fits in the new slot.
- **Console** (section 9): Dave Mirra PAL, Star Wars Demolition PAL and
  Vigilante 8 PAL, first and repeat launches, on the CONTROL K-UI and
  then on the new one; video marks M0 and M1; one control, F1 Racing
  Championship (PAL).
- **Rounds**: S2 and S3 are two K-UI rounds, S2 first (section 12).
- **Estimate**: one build at high effort, one console round, 0 or 1 fix
  round.

## 1. Baseline and scope

- **The base** [record: [cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md),
  `accepted-progress.md`]: K-UI `24e67e824a4c` (`runtime.kui` and
  `boot.kui` 3,897,980 bytes, SHA-256
  `ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c`,
  payload CRC32 `AE031F93`; source `24e67e82`) with the CD music reader
  `75805fbde542` (SHA-256 `b284a4a3…361443dd`, word `0xFF8003FF`).
- **Rebase** (section 13): round 2b will change K-UI and will probably
  cross `8C21E000` first. Then this spec is rebased on round 2b's K-UI by
  a short amendment before the build.
- **Kept as it is:** every reader (this is a K-UI-only round); the CART
  lease reader `be05b52800ec`; the delivered native candidate
  `f8807cb16561`.
- **Conditions before commit 1:**
  1. The owner approves this spec (section 11, decision 1).
  2. Section 13's amendment, if round 2b's K-UI is delivered first.
  3. Verify remote Main's head and merge it if it moved. Run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names (AGENTS.md, "One K-UI for every thread").
  4. The build's step 0 (section 7).
- **In scope:** the function (3.2), the call (3.3), the switch (3.4), host
  tests (section 6).
- **Not in scope:** the zero-tail check itself (about 0.7 s, unchanged);
  S1, S3 and S4; every reader; menus, start-up, branding, the updater.
- **By the owner's standing request of 5 December:** the build's step 0
  and the checks in section 7, and no more. One independent read.

## 2. The behaviour change

| Launch | Today (`24e67e824a4c`) | With S2 |
|---|---|---|
| A zero-tail row's file, extent proof gives the whole file | The zero-tail check, then a fresh SHA-256 of the 3.4 to 3.8 MB prefix, then the cut | The same check, then the prefix's SHA-256 resumed from the whole-file pass (11 to 57 KB hashed), then the same cut |
| Any other file | `start_row_extent` returns at `row->whole!=n`, before any hash | Unchanged |
| Marks not allocated (`malloc` failed for about 6 KB) | — | `kui_sha256_prefix_digest` hashes the prefix from the start: today's cost, the same answer |

[code: `vmu_native_heap.c:1436-1450`; `sha256_prefix.h`;
`games_native_cache.inc:433`, `:612-619`]

The digest is exact either way: `kui_sha256_prefix_digest` resumes a
saved streaming state and hashes the remaining bytes; no digest is derived
from another digest (its header comment). The record, the cut, the log
lines, the admission and the stored-record behaviour do not change
(step 0).

## 3. The design

### 3.1 Why the marks, and not a snapshot at the prefix

[code, count, design]
- K-UI already keeps a SHA-256 state every 64 KiB during the whole-file
  pass, for exactly this purpose ("the proved program prefix needs at most
  64 KiB more hashing instead of a second pass over the whole
  executable", `games_native_cache.inc:416-418`). The discovery builders
  and the stored-record replay already take prefix digests this way
  (`vmu_native_discovery.c:490`, `games_native_repeat.inc:164`). The
  zero-tail cut is the one prefix digest on this route that does not.
- The diagnosis noted that both Dave Mirra prefixes are multiples of 64
  bytes, so an exact SHA-256 state could be saved at the prefix during the
  pass. Not chosen:
  - Vigilante 8 US's prefix (3,399,328) is 32 bytes past a 64-byte block
    [count: `outputs/compare-s2.txt`], so the snapshot would not cover
    every row;
  - it needs the row's prefix known before the pass, a new step;
  - it saves at most one partial stride more: 11 to 57 KB, about 5 to 27
    ms [estimate].
- The marks need nothing new: the accepted helper, the existing state.

### 3.2 The function

[design] In `src/core/vmu_native_heap.c` and
`include/kui/vmu_native_heap.h` (prototype: `s2-proto.patch`):

```c
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
#include "kui/sha256_prefix.h"
#define START_ROW_MARKS(x) ,x
#else
#define START_ROW_MARKS(x)
#endif
static bool start_row_extent(const struct start_row *row,const void *image,size_t n,uint32_t load
    START_ROW_MARKS(const struct kui_sha256_prefix *marks)) {
    ... the same five tests and the zero-tail check ...
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
    uint8_t digest[32];
    if(!kui_sha256_prefix_digest(marks,image,row->bytes,digest,NULL)) return false;
#else
    ... today's three lines ...
#endif
    return !memcmp(digest,row->sha256,32u);
}
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load
    START_ROW_MARKS(const struct kui_sha256_prefix *marks),size_t *out);
```

- `kui_sha256_prefix_digest` refuses marks made from another buffer
  (`data!=p->source`) or a prefix past the hashed bytes, so a wrong
  argument can only refuse the row, never admit one.
- The header declares the marks form under the switch, with a forward
  declaration of `struct kui_sha256_prefix`. Without the switch the header
  and the file preprocess as today.
- Guard, new: `#error` when the switch is set without
  `KUI_NATIVE_ZERO_TAIL`.

### 3.3 The call

[design] In `src/apps/games_native_cache.inc`, the cut (line 614):

```c
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&image_marks,&cut)) {
#else
        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&cut)) {
#endif
```

- `image_marks` was made from `boot` with `map->boot_bytes`, and the cut
  runs only when `program_bytes==map->boot_bytes`. `boot` is not written
  between the pass and the cut [code: lines 433 to 619].
- No new timing metric: the launch timing file keeps its fields. Its
  `phase.mde_extent` less `detail.program_extent` is the zero-tail check
  and this hash, so a copied `launch-timing.txt` would show the change.

### 3.4 The switch

- `Makefile.dc`, after the zero-tail objects:
  `GUI_ZERO_TAIL_MARKS ?= 1`; with 1, `-DKUI_NATIVE_ZERO_TAIL_MARKS=1` on
  `vmu_native_heap.o` and `games_retail.o`; with 0, nothing; any other
  value is an error. A comment names this spec.
- The default is 1, so `tools/build_distribution_gui.sh` builds S2 with no
  new argument. `GUI_ZERO_TAIL_MARKS=0` in the environment or on the make
  line builds the switch-off K-UI (check 1).
- `tests/test_games_native_witness.py`: one statement, the switch appears
  in the makefiles only on that line, for those two K-UI objects. No
  reader recipe sets it.

## 4. Reach

[code, count]
- **K-UI routes.** The cut is in `native_cache_prepare_repeat`, reached
  from the launcher's native check (`games_retail.c:2065`) and the owner
  cache (`games_native_owner_cache.inc:51`). It runs only where `zero_tail`
  holds: the rows allowed (the data-word proof, Virtual VMU Off), the
  withdraw value 1, and a combined reader that publishes bit 26.
  - The CD music reader `75805fbde542` publishes `0xFF8003FF` (bit 26
    set). The CART lease reader `be05b52800ec` publishes `0xE00001FF`
    (bit 26 clear) [count: the module files' `KUIXRL01` words].
  - The owner cache passes Virtual VMU On (`allow_persistent_cache`), so
    `zero_tail` is false there.
  - Standard, the duals, physical disc, Windows CE, Smash, the updater and
    every menu do not reach the cut.
- **Programs.** Six of the 426 take the zero tail; S2 changes only their
  hashing. On the CD music route with S2, every launch of the 426 hashes
  at most its file plus 115,584 bytes [count: `outputs/two-s2.jsonl`].
- **Readers.** None changes. The header and `vmu_native_heap.c` are also
  reader inputs, so the reader-inputs record is updated (commit 2) and
  the readers are rebuilt equal (check 7).
- **AGENTS.md's shared-performance rule.** The marks are already the rule
  for every prefix digest in K-UI's launch check; S2 brings the last one
  under it. No title opt-in.

## 5. The saving

[estimate: `outputs/bounds.txt`; the diagnosis's rates, SHA-256 0.462 ms
per KiB median, 0.405 to 1.022 observed; count: `outputs/compare-s2.txt`]

| Program | Bytes no longer hashed | Saving, median rate | Over the observed rates |
|---|---|---|---|
| Star Wars Demolition PAL / US | 3,670,016 | 1.66 s | 1.45 to 3.66 s |
| Vigilante 8 PAL / US | 3,342,336 | 1.51 s | 1.32 to 3.34 s |
| Dave Mirra PAL | 3,670,016 | 1.66 s | 1.45 to 3.66 s |
| Dave Mirra US | 3,735,552 | 1.69 s | 1.48 to 3.73 s |

- On every zero-tail launch, first or repeat (no zero-tail record is
  stored before S3).
- On the screen: K-UI to the bootstrap (M1 − M0) shorter by that much.
  The bootstrap to the game (M4 − M1) does not change.
- Every other launch: no change.

## 6. Commits

One behaviour change in one source commit, then a record:
1. **S2:** 3.2, 3.3, 3.4, with host tests (below).
2. **The reader-inputs record** (`config/distribution.json`), after check
   7's reader comparison. No source change.

Then the build's evidence and the delivery record in docs-only commits,
and `docs/gui-lines.json`'s `installed` when it is delivered.

**Host tests** [design]:
- `tests/test_vmu_native_heap_start_row.c` (run by
  `tests/run_native_exit_rules.sh`), a new state with the switch: the
  authored zero-tail file passes and each refusal refuses as without it,
  with marks from `kui_sha256_prefix_hash` of the file; marks of another
  buffer refuse; marks whose state array is absent (the allocation-failure
  form) give the same answers. With `KUI_TEST_LATE_206` and `_207` given,
  the two Dave Mirra rows pass with marks.
- `tests/test_games_native_cache.c`: the fixture's `start_row_extent` seam
  takes the marks under the switch (as in `s2-proto.patch`); the existing
  zero-tail cases pass unchanged.
- `tests/test_sha256_prefix.c` unchanged and passing.
- The witness statement (3.4).
- Known failures at the base, if any, fail the same way; no other test
  fails.

## 7. Checks for the build

These and no more. Game files are read in place, as round 3's checks do.

**Step 0** (host, before commit 1; done for this spec on `04cab01c`,
`outputs/switch-off.txt`):
- Rebuild the base K-UI from the merged head with this spec's
  `kui_build.sh` (`tools/build_distribution_gui.sh --candidate` with
  `BUILD_ID` and `KUI_CLEAN_HEAD` set to the base's build ID): SHA-256
  `ffe0156e…` (or round 2b's K-UI after section 13's amendment).
  `KUI_CLEAN_HEAD` is needed because `Makefile.dc` sets
  `KUI_UPDATE_SOURCE_VERIFIED` only when the checkout's HEAD is the build
  ID; without it the same sources give `1977829d…`.
- **Stop rule:** if it differs, stop and ask.

1. **Switch off** (the deciding check). At commits 1 and 2,
   `GUI_ZERO_TAIL_MARKS=0` with the same `BUILD_ID` and `KUI_CLEAN_HEAD`
   gives the base K-UI's bytes exactly. (Spec step 0: the prototype gives
   `ffe0156e…`; with the switch on, `12ebd787…`.)
2. **The switch's reach:** in the compile receipt, the flag on exactly
   `vmu_native_heap.c` and `games_retail.c`.
3. **Host cases:** section 6's.
4. **The 426 answers, unchanged:** A1's `check4.sh` (round 1b's
   `route_run.sh`, SDP=1, the K-UI switches of rounds 2, 1b and 3) with
   the commit's tree, `EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_MARKS=1` and the
   reader `75805fbde542`: every row equal to A1's
   `check4-route-E-a1.jsonl`; READY 195. (Spec step 0: 0 rows differ,
   `outputs/route426.txt`.)
5. **Every field of two launches:** the S3 spec's `s23_run.sh` on the 426
   with the base tree and the commit's tree, then `compare_s2.py`: no
   difference apart from the SHA-256 bytes on the six zero-tail rows, each
   lower by its prefix less the part past its last 64 KiB mark. (Spec step
   0: as stated, `outputs/compare-s2.txt`.)
6. **Room** within section 8's stop rule (`room.py`).
7. **Readers keep their bytes:** A1's `check5.sh` between `04cab01c` and
   commit 2 (the CD music reader recipe, the installed and Test 84 duals,
   the physical root, the 24 Windows CE recipes); the CD music reader
   rebuilt equal to `75805fbde542`, the CART lease reader to
   `be05b52800ec`.
8. **The K-UI delivery checks**, as round 3's `gui.sh`: check-gui-lines;
   reader-inputs; the build and package; `boot.kui` a byte copy of
   `runtime.kui`; `runtime_package verify` on the K-UI and the readers;
   `--verify-gui` against the staged non-GUI software; the switch reach
   (check 2); `make test-games-native-cdda-route` with the synthetic
   modules and again with the actual CD music and CART lease readers;
   `make test-game-vga`.
9. **gui-lines:** `python3 tools/check_gui_lines.py` before the build and
   again before packaging.

One independent read of commit 1.

## 8. Room

[count: `outputs/room.txt`, the prototype built on `04cab01c`]

| | Base `24e67e824a4c` | S2 |
|---|---|---|
| `.text` | ends `8C21DFC0`, 64 bytes below `8C21E000` | ends `8C21E0A0` (+224): crosses |
| LOAD segments | 2 (`.text` joined with the read-only sections) | 3: `.text`; `.init .fini .rodata .eh_frame` at `8C220000`; data |
| `runtime.kui` | 3,897,980 | 3,906,172 (+8,192: one 8 KiB step, no read-only growth) |
| Payload left of 4 MiB | 296,388 | 288,196 |
| Memory left of 8 MiB | 122,940 | 114,748 |
| Code room below `8C220000` | — | 8,032 bytes |

**The crossing** follows round 3's section 0 rule
([cdda-f1-later-round-3-room.md](cdda-f1-later-round-3-room.md), 5): the
second segment starts at `8C220000`, the three LOAD segments keep their
sections and order, `runtime.kui` grows by 8,192 bytes plus the read-only
and data growth (0 here). Not measured: a crossed K-UI on the console.
If round 2b's K-UI has crossed and been run first, S2 adds only 224 bytes
in its slot.

**Stop rule:** stop and ask if K-UI's code grows by more than 512 bytes,
if `.text` reaches `8C220000`, if a second 8 KiB step appears, or if
`runtime.kui`'s growth is not 8,192 bytes plus the read-only and data
growth (on a base that has not crossed) or the read-only and data growth
alone (on one that has).

## 9. The console round

**Delivery** (manual-copy ZIP, America/Chicago time):
`KUI-CD-Music-s2sha-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>.zip`, holding
- `KUI/runtime.kui` and `KUI/boot.kui`: the S2 K-UI, identical files;
- `CONTROL/KUI/runtime.kui` and `CONTROL/KUI/boot.kui`: the base K-UI
  (`24e67e824a4c`, or round 2b's after the amendment), identical files;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: any reader (K-UI-only; the README names the installed CD music
reader the report must show), KUPs, banks, selection records, settings,
cards, saves, games. Before packaging: `runtime_package verify` on all
four K-UI files.

**Settings:** Background loading New (X), CD music On, Virtual VMU Off;
the same images, card and settings for every run; a cold CD boot from the
copied root before each launch (not Restart K-UI). Before each part the
owner confirms the Diagnostics page's first line names that part's K-UI
build (no photo). End each launch with the report gesture once the game
plays, so `STREAM.TXT` names the reader and the program's CRC-32.

**Order.** Part A first, then Part B, in one session.
- **Part A, baseline:** copy `CONTROL/KUI/runtime.kui` and `boot.kui` to
  `KUI/`, and the blank `STREAM.TXT`. Runs A1 to A6.
- **Part B, S2:** copy `KUI/runtime.kui` and `boot.kui`. Runs B1 to B6,
  then C1.

| Run | K-UI | Disc | `1ST_READ.BIN` CRC-32 | Launch |
|---|---|---|---|---|
| A1, A2 | base | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | first, repeat |
| A3, A4 | base | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | first, repeat |
| A5, A6 | base | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | first, repeat |
| B1, B2 | S2 | Dave Mirra Freestyle BMX (PAL) | `94735121` | first, repeat |
| B3, B4 | S2 | Star Wars Demolition (PAL) | `ED2B99ED` | first, repeat |
| B5, B6 | S2 | Vigilante 8: Second Offense (PAL) | `8B124A00` | first, repeat |
| C1 | S2 | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | once |

**Video marks:** M0, the owner starts the game in K-UI; M1, the reader's
first screen ("LOADING OWNER IP AND EXECUTABLE"). Record M1 − M0 (K-UI to
bootstrap) per run, and whether the game plays (a few seconds of play,
then the report gesture). M4 (the game's first picture) may be noted; S2
does not change it.

- **Why these games:** the three accepted zero-tail titles, the owner's
  choice for S1. Dave Mirra PAL is the largest prefix; Star Wars
  Demolition the other heap family (syMalloc 2.01); Vigilante 8 the third
  title and the one prefix that is not a 64-byte multiple (its PAL is).
- **Why first and repeat:** AGENTS.md's measurement checkpoint. Neither
  K-UI stores a zero-tail record, so both launches should take the same
  time; the pair gives the owner's spread.
- **Why C1 (the one control):** every address in K-UI moves (on the base,
  the layout crosses `8C21E000`), and every launch runs the moved code. F1
  Racing Championship is an ordinary, whole-file, late-route launch whose
  record is stored; it played on `75805fbde542`. Host checks 4, 5 and 7
  cover every other program's route, record and the readers' bytes. No
  second control.

**The decision it answers:** is K-UI to bootstrap about 1.5 s shorter on
the three zero-tail games, with each still playing with CD music; and does
F1 Racing Championship launch as before.

**Expected** [estimate]: M1 − M0 about 16 to 24 s on A (Dave Mirra), about
1.5 to 1.7 s less on B; first and repeat alike within the owner's spread;
all play.

| Result | Meaning | Next |
|---|---|---|
| M1 − M0 shorter by 1 s or more on all three; all play | S2 works | Accept S2; then S3 by its spec |
| The same within about 0.5 s | The marks were not used (allocation failed, or the old K-UI ran), or SHA-256 costs less than assumed | Check the Diagnostics line the owner recorded. Then one copied `launch-timing.txt` of a Dave Mirra launch on each K-UI (`phase.mde_extent`). Diagnosis at medium effort |
| A zero-tail game refused before launch ("cannot recognize…", "SDK pool…") on B only | The cut refused | A build defect; check 5's harness names the path. High effort |
| A page, fault or hang after the bootstrap on B only | Not S2's code (K-UI only, the record is the same) | Run the same disc on CONTROL; read by the page |
| C1 differs from its earlier runs | The moved K-UI reached it | Stop; run it on CONTROL |
| A1 to A6 differ from the owner's earlier experience | Not S2 | Note it |

## 10. What it does not settle

- Every time is an estimate; no console timing of this phase exists. The
  SHA-256 rate is the median of earlier K-UI builds.
- A crossed K-UI on the console, if S2 is the first crossed K-UI run.
- The owner's spread on M1 − M0 by video; 1.5 s in 16 to 24 s may sit
  near it.
- Not measured, by the owner's request of 5 December: a copied
  `launch-timing.txt` per run, which would time this hash directly.

## 11. Owner decisions

1. **Approve S2** as specified: the prefix's SHA-256 from the whole-file
   pass's marks, K-UI only, switch `GUI_ZERO_TAIL_MARKS`, built at high
   effort.
2. **S2 before S3** (section 12): recommended, so that each has its own
   measured baseline. The diagnosis's order put S3 first.
3. **Three games or two:** recommended three, as the owner chose for S1
   (twelve timed launches and one control). Two (Dave Mirra PAL, Star
   Wars Demolition PAL) make eight.
4. **The baseline runs** (Part A) in the same session: recommended; the
   checkpoint asks for a measured baseline with the same settings.
5. **When:** after round 2b's console result, rebased on its K-UI
   (section 13); and after S1's console round, so that one change is
   measured at a time.

## 12. S2 and S3: two rounds

- They are separate behaviour changes: each its own source commit, its own
  K-UI build and its own console comparison (AGENTS.md: one behaviour
  change per source commit, and the console comparison before stacking
  the next).
- **One K-UI round holding both** would stack S3 before S2 is measured.
  Not proposed.
- **S2 first** [design]: the K-UI key of S3's stored records does not name
  the K-UI build, so once an S3 K-UI has stored a zero-tail record, every
  later K-UI with S3 replays it on the first launch and never runs S2's
  hash. S2 measured first keeps its comparison clean. S3's round then
  uses S2's K-UI as its CONTROL.
- Host step 0 built S2 and S3 together too: S2+S3 switches off gives the
  base bytes; both on give 1,312 bytes of code (`outputs/room.txt`).

## 13. Rebase on round 2b's K-UI (a short amendment, medium effort)

If round 2b's K-UI is delivered and run before this build, an amendment
to section 0 of this spec, at medium effort, records:
1. **The base:** round 2b's K-UI build, its file SHA-256 and its source
   commit; the CD music reader then installed (2b's, or S1's if accepted).
2. **Step 0 again** on the merged head: `kui_build.sh` with 2b's build ID
   and `KUI_CLEAN_HEAD` gives 2b's K-UI bytes; `s2_edit.py` (text edits)
   applies, or the amendment names the moved anchor; switch off gives
   2b's bytes; check 4 with 2b's check 4 configuration and reader equals
   2b's check 4 rows (READY 198, by 2b's spec); check 5's two-launch
   comparison with 2b's tree. If 2b adds zero-tail rows, they are counted.
3. **Room:** measured from 2b's K-UI. 2b has crossed, so S2 must stay
   below `8C220000` (about 6.5 KB left after 2b's estimated 1.4 KB) with no
   second step; the stop rule of section 8.
4. **The console round:** the CONTROL K-UI becomes 2b's; the games and
   control stay.
Nothing else changes. If 2b changes the cut or `start_row_extent`, the
amendment is a new spec at high effort instead.

## 14. Effort per later step

Under AGENTS.md's 14 December rule. The strongest model is used only with
the owner's go-ahead, and only after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| Section 13's amendment | medium | off |
| The build from this spec (step 0, commits 1 and 2, checks 1 to 9) | high | off |
| The one independent read | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading a console result that is as expected | medium | off |
| A result with no saving | medium | off |
| A refusal or page that names its check | high | off |
| A stop whose cause the page does not show | max; the strongest model only with the owner's go-ahead | off |

## 15. Working names

- **S2:** the zero-tail prefix's SHA-256 from the whole-file pass.
- **Switch:** `KUI_NATIVE_ZERO_TAIL_MARKS`; Makefile.dc variable
  `GUI_ZERO_TAIL_MARKS`.
- **Marks:** `struct kui_sha256_prefix`, K-UI's 64 KiB SHA-256 states
  (`include/kui/sha256_prefix.h`).
- **M0, M1:** section 9.
