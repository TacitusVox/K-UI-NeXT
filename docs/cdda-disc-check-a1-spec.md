<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: fix A1, the disc check left to the CD music reader's resident

Written 14 December 2026, 17:20 CST, from the round 3 console diagnosis
([diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md),
commit `22df60af`), its section 3.1, option A1. The owner: "Write the A1
spec". **Not built. Not run on a console.** For a build at high effort.
The evidence is in
[`evidence/cdda-disc-check-a1-spec/`](evidence/cdda-disc-check-a1-spec/README.md).
It follows round 3's spec ([cdda-f1-later-round-3-spec.md](cdda-f1-later-round-3-spec.md))
in form, shorter because the change is smaller.

Tags: [program] read in the owner's programs (addresses and short facts
only); [code] this repository's source at `22df60af` (the reader's source
is round 3's `40a75f06`; nothing under `src/`, `include/` or the Makefiles
changed since); [record]; [console]; [count] a host count; [estimate];
[inference]; [design] a choice made here.

## In short

- **The fault** [console, program, code; the diagnosis]. Dave Mirra (PAL
  and US) stops on the 0x100 page at its start. Its start-up loads its
  sound driver, then loops on its own disc check: a routine that purges
  the operand cache and jumps through the BIOS system vector `8C0000E0`
  with R4 = 2 (function 2). The exit rules record that routine as the
  exit record's second entry. The stage patches every recorded entry with
  the return hook at COLD 36 to 37, so the game's first disc check ends on
  the page. The reader's low resident already answers function 2,
  "unchanged" (accepted behaviour), but the patch stops the call first.
- **The change** [design]. One behaviour change, in the CD music reader
  only, under a new switch (`KUI_NATIVE_DISC_CHECK_PASS`, recipe flag
  `TOY_DISC_CHECK_PASS`):
  - the stage leaves the record's second entry unpatched; for the early
    pair (window 8 at entry 0) it leaves the first entry's 8-byte head
    unpatched too, since that head borrows the second entry's veneer;
  - the worker's hook witnesses drop the same entries, so its checks at
    each free (and its other hook checks) still match memory;
  - one shared predicate, `kui_vmu_native_exit_hooked()`, decides both.
  - Everything else stays hooked: the first entry of every other family
    (a real exit), every third and fourth entry (loaders, firmware checks,
    fatal and restart routines), the initializer, release, submit and
    completion.
- **No K-UI change, no new capability bit, no report row** [design]. A
  module-only round against K-UI `24e67e824a4c`, which is on the card.
  The entry word stays `0xFF8003FF`.
- **Which readers** [code, count]. Every installed Games reader that
  embeds this stage has the same exposure by code: the CD music reader,
  the CART lease reader, the installed duals (`retail-native-dual.kui`,
  `-a1`), Standard (`retail-boot.kui`) and the Smash native menu reader.
  Each compiles the stage with `KUI_VMU_NATIVE_PERSISTENT_PROBE` and a
  resident that answers function 2. Only the CD music reader changes here.
  The others keep their bytes (switch off): an owner decision (section 10).
- **Reach** [count, production discovery on the originals]. On round 3's
  route, 195 programs are READY. Every one has exactly one function 2
  routine, and it is its record's second entry. A1 unhooks it in all 195,
  and also the early head in 51 (exit families 7, 8, 10, 11, 14). Hooked
  exit entries go from 478 to 232. No entry A1 keeps sets R4 = 2. Twelve
  programs name their disc check in their code; only those are expected to
  behave differently. Every other hook is unchanged.
- **Console** (section 8): Dave Mirra ×2, with controls Suzuki Alstare PAL
  (family 7: both exits now unhooked) and F1 Racing Championship (family
  4: the second entry unhooked). Both controls played on round 3's reader.
- **Estimate**: step 0 and one build at high effort, one console round, 0
  or 1 fix round. Whether Dave Mirra plays past its disc check is not
  known: the start-up model cannot reach that far.

## 1. Baseline and scope

- **The base** [record: [cdda-f1-later-round-3-delivery.md](cdda-f1-later-round-3-delivery.md)]:
  K-UI `24e67e824a4c` (boot.kui and runtime.kui identical, 3,897,980
  bytes, SHA-256 `ffe0156e…b18c`, payload CRC32 `AE031F93`) with the CD
  music reader `40a75f064390` (376,168 bytes, SHA-256
  `9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a`,
  payload CRC32 `DEB0FCA8`, word `0xFF8003FF`, lease 0x47000, stage end
  `8CED8148`), source `40a75f06`. **Delivered, not accepted.** Its console
  run of 14 December: Suzuki ×2 and F1 Racing Championship play with
  music; Dave Mirra ×2 stop on the 0x100 page; the controls POD SpeedZone
  and Monaco GP RS2 play [console]. Below it, the accepted pair
  `8eec1e9b3db7` with `ccc4bb8af0f3` [record: `accepted-progress.md`].
- **The recipe**: round 3's (`docs/evidence/cdda-f1-later-round-3/build.sh
  new`, round 1b's recipe with `TOY_LATE_ROUTE=1`) plus
  `TOY_DISC_CHECK_PASS=1`.
- **Kept as it is:** K-UI `24e67e824a4c`; the CART lease reader
  `be05b52800ec`; every other reader and module.
- **Read first:** `accepted-progress.md`; [lease-starves-pool.md](lease-starves-pool.md)
  before reading any hang.
- **Conditions before commit 1:**
  1. The owner's answer on round 3's pair (section 10, decision 1).
  2. Verify remote Main's head and merge it if it moved. This is a
     module-only delivery: run `python3 tools/check_gui_lines.py
     --installed-has 40a75f06` (the K-UI change the reader needs: the late
     route's K-UI side, in `24e67e824a4c`).
  3. Step 0 (section 6).
- **In scope:** the CD music reader's stage (its exit-patch loop), its
  worker (its hook witnesses), one predicate in the shared exit header,
  the recipe switch, host tests.
- **Not in scope:** K-UI; every other reader (section 10); the four speed
  fixes S1 to S4 (section 12); menus, start-up, branding, the updater.
- **By the owner's standing request of 5 December:** step 0 and the checks
  in section 6, and no more. No mutation testing beyond the named cases.
  One independent read. AGENTS.md's shared-performance rule (apply to
  every launch family) does not apply: this is a correctness change.

## 2. The behaviour change

| Who | Today (`40a75f064390`) | With A1 |
|---|---|---|
| A game that calls its disc check (function 2) through its SDK routine | The routine's first bytes jump to the return hook: the 0x100 page | The routine runs: it purges the operand cache, then jumps through `8C0000E0` with R4 = 2. The resident answers 0, "unchanged". The game goes on |
| An early-pair game (families 7, 8, 10, 11, 14) that leaves through its function 1 head | The head jumps through the second entry's veneer to the return hook: the 0x100 page | The head jumps through `8C0000E0` with R4 = 1. The resident stops it: its "RET" page for about 15 s, then a restart<br>*Corrected 25 December 2026:* this does not hold on the CD music reader. There a game that quits by itself restarts at once, with no page ([study](cdda-sound-memory-games-study.md)). |
| Any other family's first entry (function 1, and R4 = 3 in the ordinary pair) | Hooked: the 0x100 page | Unchanged |
| Third and fourth entries (loaders, firmware checks, fatal and restart routines) | Hooked | Unchanged |
| Initializer, release, submit, completion, restart slots | Hooked | Unchanged |
| A game that never calls either routine | Plays | Plays; nothing it runs changes |

[code: the stage's loop `src/loader/vmu_native_passive_stage.inc:683-689`;
the resident's answer `src/loader/retail_resident.S:626-653`, written to the
vector cell at `src/loader/retail_resident.c:656`; the RET page and its
restart `retail_resident.c:1105-1142` (`native_reader_report("RET")`,
`retail_display_pause(900u)`, then `0xA0000000`)]

The report (`STREAM.TXT`) is saved by the owner's held-button gesture
through the worker's controller hook, not at an exit [code:
`toy_suite_finish_gesture()`, `vmu_native_passive.c:1202`]. So ending a run
does not change.

## 3. The design

### 3.1 Why each entry is what it is

[code: `src/core/vmu_native_exit.c`; `include/kui/vmu_native_exit.h`]
- Every exit record's `entries[1]` is the pair's second routine: it calls
  the SDK cleanup routine, then jumps through `8C0000E0` with R4 = 2, and
  the BIOS returns to the game's caller. Early pair: pair + 8 (`:93-109`).
  Ordinary pair: + 48, `mov #2,r4` at + 58 (`:250-273`). PVR pair: + 54
  (`:274-298`). pd 1.07 pair (family 21): + 18 (`:129-152`).
- `entries[0]` is the function 1 exit (and, in the ordinary and PVR pairs,
  R4 = 3 as well). `entries[2]` and `entries[3]` are a loader, a firmware
  check (R4 = 1 and 3), a fatal handler or a restart routine.
- The early families give `entries[0]` an 8-byte head that loads its
  target from the second entry's 12-byte veneer
  (`kui_vmu_native_exit_window()`, `vmu_native_exit.h:170-180`; the stage's
  `readonly_patch_entry()` and `readonly_patch_head()`,
  `vmu_native_passive_stage.inc:181-210`; the worker's head form,
  `prepare_hook_entry()`, `vmu_native_passive.c:1058`). Without the veneer
  the head cannot be written. So A1 leaves both (the diagnosis's A1, not
  A2).
- The count (section 4) confirms this on all 195 READY programs with
  production discovery.

### 3.2 The predicate (shared header)

[design] In `include/kui/vmu_native_exit.h`, after
`kui_vmu_native_exit_window()`:

```c
#ifndef KUI_NATIVE_DISC_CHECK_PASS
#define KUI_NATIVE_DISC_CHECK_PASS 0
#endif
#if KUI_NATIVE_DISC_CHECK_PASS
/* docs/cdda-disc-check-a1-spec.md 3.2: whether a reader patches entry i.
 * The pair's second routine is the BIOS disc check (function 2), which the
 * low resident answers; the early pair's eight-byte head borrows its
 * veneer, and function 1 reaches the resident too. */
static inline bool kui_vmu_native_exit_hooked(const struct kui_vmu_native_exit *e,unsigned i) {
    return i>=2u || (i==0u && kui_vmu_native_exit_window(e,0u)!=8u);
}
#endif
```

- Defined only with the switch, so every other build preprocesses the
  header as today (check 2).
- The record is not changed. `kui_vmu_native_exit_shape_valid()`, the
  worker's arm checks (`vmu_native_passive.c:2171-2200`), the SDK
  coherence overlap check and the install-time comparison of each entry's
  12 original bytes keep every entry, as today.

### 3.3 The stage

[code: `vmu_native_passive_stage.inc:683-689`; design]
- In the exit loop after the release patch, under the switch: after the
  existing comparison of the entry's 12 bytes with its captured window
  (stop 9/7 if they differ, as today), skip `readonly_patch_entry()` when
  `!kui_vmu_native_exit_hooked(&native_exits,i)`.
- For an early pair, neither entry 0 nor entry 1 reaches
  `readonly_patch_entry()`, so its head branch never runs. Entry 2 of
  families 8, 10, 11 and 14 is patched as today.
- The pre-arm of families 6, 19 and 20 patches entries 2 or 3 only
  (`vmu_native_crt_bootstrap_stage.inc:16-37`): unchanged.
- The lease-only mode's comparison (`:400-402`) patches nothing: unchanged.
- Guards (`#error`), new: the switch without `KUI_VMU_NATIVE_PERSISTENT_PROBE`,
  `KUI_VMU_NATIVE_BACKGROUND` and `KUI_RETAIL_NATIVE_DISC_CHECK` (the
  stage's compile has all three [count: `outputs/recipes.txt`]); the
  switch with `KUI_NATIVE_PHYSICAL_DISC`, `KUI_RETAIL_CE`,
  `KUI_NATIVE_SESSION_CONTROLS` or `KUI_SMASH_NATIVE_MENU`.

### 3.4 The worker

[code: `prepare_installed_hooks()`, `vmu_native_passive.c:1103-1155`;
design]
- In its exit loop (`:1137-1139`), under the switch: call
  `prepare_hook_entry()` only for entries where
  `kui_vmu_native_exit_hooked(&config.exits,i)`.
- The witness table then holds no word of a dropped window.
  `installed_hooks_valid()` (`:1161`) checks the table at each free
  (`fail(0x30)`, `:2254-2261`) and at its other hook checks (`fail(0x45)`,
  `:2868`, `:3004`; `:2460`, `:3252`). It needs no change.
- Why both sides at once: with the stage changed alone, the witnesses
  still expect the hook in a window that holds the game's bytes, and the
  first free stops with 0x30. With the worker changed alone, the stage
  still patches and the 0x100 page stays.
- Guard: `#error` for the switch without `KUI_VMU_NATIVE_PERSISTENT_PROBE`.
- What the reader no longer watches [design]: the two dropped windows.
  The game may change those bytes later without a stop. The reader no
  longer owns them.

### 3.5 What stays hooked, and what that means for exits

[code, design]
- **Family 7** (41 READY programs, Dave Mirra and Suzuki among them): no
  exit entry is patched. Both of its exits go through `8C0000E0`, where the
  resident stops function 1 and answers function 2. There is no other
  route out in this record (`early_consumers()` admits exactly the pair's
  two vector loads, `vmu_native_exit.c:111-127`).
- **Families 8, 10, 11, 14** (10 programs): the loader or firmware check
  in `entries[2]` stays hooked.
- **Every other family** (144 programs): `entries[0]` stays hooked, so a
  function 1 or R4 = 3 exit still ends on the 0x100 page, as today.
  `entries[2]` and `entries[3]` stay hooked.
- **The resident's answer** is accepted behaviour [record:
  `docs/release-v2.0-accepted-fix-audit.md`, "Mounted-image BIOS disc
  check"; `docs/cdda-background-test-102.md`, "the disc check (function
  2): answered by the reader, 'unchanged'"]. The CD music reader's
  resident and its legacy resident are both built with
  `KUI_RETAIL_NATIVE_DISC_CHECK=1` and without session controls, so the
  answer is `rts` with R0 = 0 [count: `outputs/recipes.txt`; code:
  `retail_resident.S:643-653`].
- **The game's purge** runs again, as it does on a console without K-UI.
  With CCR `0x909` P1 is write-through, and the model makes 1,536
  address-array writes in this start-up with the reader live [inference,
  program: the diagnosis, 3.1].

### 3.6 Report row, screen line, entry word, K-UI

[design]
- **No report row.** The resident's answer has no counter, and adding one
  changes the low reader. What shows the fix is the game going past its
  start with no page.
- **No screen line.** The pages and `STREAM.TXT` name the reader's build.
- **No capability bit.** K-UI's answer depends on nothing here. The word
  stays `0xFF8003FF`, so K-UI `24e67e824a4c` admits exactly as with
  `40a75f064390` (check 4 confirms it with the actual file).
- **K-UI does not change.** A module-only round: the README says so and
  names the K-UI build the Diagnostics page's first line must show,
  `24e67e824a4c`.

### 3.7 The switch and the recipe

- `Makefile.vmu-native-toy-suite`: `TOY_DISC_CHECK_PASS ?= 0`. With 1 it
  adds `-DKUI_NATIVE_DISC_CHECK_PASS=1` to `FLAGS` and `NATIVE_FLAGS`, with
  a comment naming this spec. Any other value is an error. Add it to the
  configuration stamp's line (`:1494`) so objects rebuild when it changes.
- The reader's recipe: round 3's `build.sh new <label>` plus
  `TOY_DISC_CHECK_PASS=1`.
- `tests/test_games_native_witness.py`: its pins unchanged, plus one
  statement: `KUI_NATIVE_DISC_CHECK_PASS` appears only in the toy suite's
  recipe flag.

### 3.8 Room

[estimate] The predicate inlines to two or three compares. Stage about
+8 to +32 bytes; worker about +8 to +32 bytes. Base (round 3's
`outputs/check9-room.txt`): stage 367,912, end `8CED8148`; worker 52,960;
auxiliary 30,656 (front page 2,236 of 4,096); low reader 15,868; file
376,168.

**Stop rule:** stop and ask if the stage grows by more than 128 bytes, the
worker by more than 64, or the auxiliary, the front page, the low reader
or the low hook change at all (label replaced).

## 4. Reach

[count: `outputs/reach.txt`, `outputs/reach.jsonl`. Production
`src/core/vmu_native_exit.c` in K-UI's "late" state, run in K-UI's pass
order on each original, zero-tail rows at their reviewed prefix]
- **The 195.** Every program READY on round 3's CD music route (K-UI
  `24e67e824a4c` with `40a75f064390`, `check4-route-E-new-new.jsonl`)
  gets an exit record from production discovery. Its family equals K-UI's
  in all 195.
- **Each has one function 2 routine, and it is `entries[1]`** (the
  diagnosis's static scan finds the same address in all 195). No kept
  entry sets R4 = 2. Each dropped entry sets R4 = 1 or 2 only. 0 check
  failures.
- **Hooks that change:**

| Exit family | Programs | Dropped | Kept exit entries |
|---|---:|---|---|
| 7 (early pair) | 41 | 0 and 1 | none |
| 8, 10, 11, 14 (early pair with a loader or firmware check) | 1, 4, 1, 4 | 0 and 1 | 2 |
| 1, 2, 3, 5, 9, 13, 16, 17, 18, 19 (a third entry) | 18, 3, 5, 6, 22, 3, 2, 1, 7, 7 | 1 | 0, 2 |
| 15, 20 (a third and fourth entry) | 1, 1 | 1 | 0, 2, 3 |
| 4, 12, 21 (pairs only) | 52, 6, 10 | 1 | 0 |

  No READY program has family 6.

  Hooked exit entries over the 195: 478 → 232. 144 programs lose one, 51
  lose two.
- **The 12 that name their disc check** [count, the diagnosis 1.6]:

| Programs | Family | Dropped |
|---|---|---|
| Alone in the Dark 4 ×3 (040, 042, 046) | 4 | 1 |
| Dave Mirra ×2 (206, 207) | 7 | 0 and 1 |
| Dragonriders ×2 (283, 284) | 19 | 1 |
| Grandia II ×2 (512, 515) | 4 | 1 |
| The Grinch ×2 (522, 523) | 4 | 1 |
| NBA Showtime PAL (780) | 7 | 0 and 1 |

  Only these are expected to act differently with A1 [inference]: their
  disc check now returns. The other 183 name it nowhere. A computed call
  is not seen by the scan.
- **The early heads:** all 51 early programs name their function 1 head
  in their code (1 to 14 references each), Suzuki PAL 6 and US 7. A
  function 1 exit of theirs now ends on the RET page, not the 0x100 page
  [count, code].
- **The controls:** F1 Racing Championship (425) family 4, drops 1, keeps
  0; Suzuki PAL (1284) and US (1285) family 7, drop 0 and 1, keep none.
  None names its disc check.
- **Everything else is unchanged** [code, design]: every non-exit hook of
  the 195; every record (K-UI's answers do not move, check 4); every other
  reader's bytes (switch off, check 5). The CART lease reader's two
  programs (CART 455, Super Speed Racing 1280, both family 7) do not name
  their disc check either [count].
- **Step 0 at the build** runs `reach.sh` again on the build's tree and
  must give the same `reach.txt`.

## 5. Commits

One behaviour change in one source commit, then a record, as round 3:
1. **A1:** the predicate (3.2), the stage (3.3), the worker (3.4), the
   switch (3.7), with host tests (below).
2. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits. `docs/gui-lines.json` does not change: no K-UI is
delivered.

**Host tests** [design]:
- **The predicate** (`tests/test_vmu_native_exit_shape.c`, in a new state
  `disccheck` of `tests/run_native_exit_rules.sh`: the `late` state plus
  the switch; every existing state unchanged): for one shape-valid record
  of each family 1 to 21, entry 1 false; entry 0 false exactly for
  families 7, 8, 10, 11, 14; entries 2 and 3 true.
- **The stage's loop**, extracted from the production source as
  `tests/test_disc_vmu_return_stage.py` extracts it, compiled with the
  switch, on an early pair (family 7), an early pair with a loader (family
  8), an ordinary pair (family 4), a pair with a third entry (family 9),
  family 21 and a restart family (19): the dropped windows keep their
  bytes; every kept window holds today's patch; the comparison still stops
  with 9/7 when a dropped entry's bytes changed before install. Without
  the switch the existing test passes unchanged.
- **The worker** (`tests/test_vmu_native_persistent.c`,
  `prepared_hook_witnesses()`, `:696`, with the switch):
  - the witness count is 11 plus, for each kept entry, 3 words (4 at a
    halfword-aligned entry), for each family;
  - no witness word lies inside a dropped window;
  - `installed_hooks_valid()` holds with the dropped windows holding the
    game's bytes, and fails (0x30 at the next free) when one kept window's
    word changes;
  - without the switch, every existing case as today.
- **Known failures at the base** (those round 3's delivery record names)
  must fail the same way, and no other test may fail.

## 6. Checks for the build

These and no more. The originals are read in place.

**Step 0** (host, before commit 1):
- Rebuild `40a75f064390` from the merged head by round 3's recipe (`build.sh
  new 40a75f064390`): SHA-256 `9d66064f…316a`.
- `reach.sh` on the build's tree: the same `reach.txt` as this evidence.
- **Stop rule:** if either differs, stop and ask.

1. **Switch off** (the deciding check). At commits 1 and 2, the reader
   built by round 3's recipe without `TOY_DISC_CHECK_PASS` (label
   `40a75f064390`) gives `9d66064f…316a` exactly.
2. **Preprocessing, switch off.** The translation units that include the
   changed files (the stage `vmu_native_heap_probe_stage.c` and
   `disc_vmu_stage.c`, the worker `vmu_native_passive.c`, and K-UI's
   objects that include `vmu_native_exit.h`), preprocessed with each
   installed recipe's flags (the commands in `outputs/recipes.txt`'s dry
   runs) without the switch, equal the base's, line markers and blank
   lines aside. This covers the installed dual and dual-a1, Standard, the
   Smash native menu reader, the physical-disc VMU readers and K-UI
   without building them.
3. **Host cases:** section 5's.
4. **K-UI's answers with the actual file:** round 3's `route_run.sh` (as
   its `check4.sh` route E) with K-UI `24e67e824a4c`'s tree and the new
   reader: every row equal to `check4-route-E-new-new.jsonl`, the module's
   digest aside. READY 195. The production admission of the packaged
   reader on the CD music route passes as in round 3.
5. **Other modules keep their bytes:** round 3's `check5.sh` between
   `24e67e82` and commit 2 (the installed CD music reader `2169b7ca8619`,
   the installed and Test 84 duals, the physical root, the 24 Windows CE
   recipes), and the CART lease reader rebuilt equal to `be05b52800ec`'s
   packaged bytes.
6. **VGA:** `make test-game-vga`; `tools/check_native_test_vga.py` on the
   new reader: the handoff, the catalog and the packaged boot stage.
7. **Room** within 3.8's stop rule. If the stage end moves from
   `8CED8148`, round 3's `check6.sh` at both ends: all 195 records give
   the same answers.
8. **The worker's patch checks, linked.** On the built reader's
   `native-worker.elf`, run `kui_vmu_native_passive_arm()` (which calls
   `prepare_installed_hooks()`, `:2205`) on `tests/sh4_mini.py` with a
   family 7 and a family 4 configuration, and read back `_hook_witness`
   and `_hook_witness_count`. They must equal the host build's tables for
   the same configurations: no word inside a dropped window, every kept
   entry's words present. If `sh4_mini.py` cannot run that function (an
   instruction outside its subset), read the linked loop's disassembly
   instead, and record that it was read, not run. With it, the stage's
   linked exit loop is read for the predicate's compares.

One independent read of commit 1.

## 7. Delivery

A manual-copy ZIP, named in America/Chicago time with the reader's build:
`KUI-CD-Music-discA1-<DDMMMYYYY>-<HHMM>-CST-<reader build>.zip`. It holds:
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `40a75f064390`, to go
  back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: K-UI (module-only), the CART lease reader (it stays on the
card), KUPs, banks, selection records, settings, cards, saves, games. The
README's first step: confirm that the Diagnostics page's first line names
K-UI `24e67e824a4c` (no photo). It says this round changes the reader
only. Before packaging: `runtime_package verify` on the reader, and
`check_gui_lines.py --installed-has 40a75f06`.

## 8. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). End each run
with the report gesture, as in earlier rounds. Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Round 3 | Look for |
|---|---|---|---|---|
| 1 | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | 0x100 page, GAME PR `8C087DDA` | "VERIFIED ZERO TAIL", "SDK SCI ROUTE WAITS", COLD 37, then no page: the game's title and menus, into a session; music |
| 2 | Dave Mirra Freestyle BMX (US, T-8120N) | `77D187B2` | 0x100 page, GAME PR `8C08BBDA` | The same |
| C1 | Suzuki Alstare Extreme Racing (PAL, T17703D-50) | `5EF8662C` | Played, 50.1 s of music, `CD RL ST` 1 | As before: plays with music, `CD RL ST` `00000001` |
| C2 | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | Played, 73.6 s of music, bound again 3 times | As before |

- **Why C1:** family 7. With A1 neither of its exits is patched and the
  worker witnesses no exit window. It frees often from the start (159
  releases in the model, round 3's 3.9), and every free runs the changed
  witness table. A mismatch would stop it with 0x30 soon after the start.
  It played on round 3's reader, so it is a direct comparison.
- **Why C2:** family 4, the ordinary pair: entry 1 dropped, entry 0 kept,
  the mixed case of the predicate and the witnesses. The largest family
  on the route (52 programs). It played on round 3's reader.
- **Not run:** every other CD music game. Check 4 shows K-UI's answers
  unchanged; section 4 that no other program names its disc check; check
  5 the other modules' bytes.
- STREAM.TXT's CRC-32 settles which program ran; its build line which
  reader.

**The decision it answers:** with its disc check left to the resident,
does Dave Mirra start and play with CD music; and do the family 7 and
family 4 controls play as before.

**Expected** [inference]: Dave Mirra goes past the point of the 0x100
page. Whether it then plays is not known (section 11). Both controls as
before.

| Result | Meaning | Next |
|---|---|---|
| The 0x100 page again, GAME PR `8C087DDA` / `8C08BBDA` | The disc check is still hooked | The page's BUILD: `40a75f064390` means the old reader ran; the new build means a build defect (check 8) |
| FAULT 0x30 or 0x45 soon after the start (any of the four) | The stage and the worker disagree about a window | A build defect: compare the witness table with check 8's. Diagnosis at high effort (the page names the check) |
| The resident's RET page during Dave Mirra's start | The game left through function 1: its own fatal path (the model reached one, from `8C084714`, when its drive calls did nothing) | Note the page's FN CMD and LBA rows. A diagnosis whose cause the page does not show: max effort |
| A new 0x100 page with another PR | Another hooked entry (the initializer again, or `entries[2]`) | Note the values; diagnosis at high effort if the PR names the entry |
| A hang with no page | A lease that starves the game; or the game | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off |
| Dave Mirra plays, no music | The route or the streams, not A1 | The report's `CD RL ST`, `CD C`, `CD O` rows, as round 3's table |
| A control differs from round 3 | A1 reached it | Stop. Run it on `CONTROL/` |

## 9. The estimate

- **This round:** step 0 (host, under an hour), one build, one console
  round; 0 or 1 fix round [estimate]. The change is a skip in two loops,
  under a switch, with accepted machinery behind it.
- **After it:** Dave Mirra ×2 past their disc check [estimate: both, if
  the build holds]; playing with music, not estimated: the model stops
  before the game reaches that point.

## 10. Owner decisions

1. **Round 3's pair** (`24e67e824a4c` with `40a75f064390`) is delivered,
   not accepted. Suzuki ×2 and F1 Racing Championship played with music.
   A1 stacks on that reader either way (switch-off identity against its
   bytes). Accept round 3 for those three programs now, or leave it
   pending until A1's result?
2. **The same exposure in other installed readers** [code, count:
   `outputs/recipes.txt`]. Each of these compiles the stage with
   `KUI_VMU_NATIVE_PERSISTENT_PROBE` (so it patches the function 2 entry)
   and a resident with `KUI_RETAIL_NATIVE_DISC_CHECK=1` (so it would
   answer it): the CART lease reader `be05b52800ec`; the installed duals
   `retail-native-dual.kui` and `retail-native-dual-a1.kui` (Background
   New, CD music Off); Standard `retail-boot.kui`; the Smash native menu
   reader `retail-smash-native-menu.kui`. The switches were read from the
   recipes at this head; the exit loop is also in the sources those
   modules were built from (`e79da8ce`, `116aa235`, `ec04bb0b`). They stay
   unchanged here. A game
   that calls its disc check would stop the same way on them, if K-UI
   admits it there. Whether K-UI admits any of the 12 on those routes is
   not counted. A K-UI route count over the 426 for Background New
   without CD music and for Standard would answer it (host, medium
   effort, about an hour). The CART lease reader's two programs do not
   name their disc check, so switching it on would change nothing
   observable for them [count].
3. **The physical-disc VMU readers** (`native-disc-vmu.kui`, `-a1`) also
   patch the function 2 entry, but no SD resident answers it there; an
   unpatched call would reach the BIOS, which sees the game's own disc
   [inference]. A different route and contract; left alone.

## 11. Not established

- Nothing here was built or run on a console. The design was not
  prototyped; the room is an estimate.
- **Whether Dave Mirra plays past its disc check.** The start-up model
  stops at 148 million steps, after taking its fatal path (its drive
  calls do nothing), and never reaches the check [record: the
  diagnosis, 4].
- Whether the ten other programs that name their disc check call it in
  play; whether any program calls its check through a computed address.
- The purge's write-back on hardware (inferred from the CCR bits).
- An early-pair game's own function 1 exit ending on the RET page: by
  code, not run on a console in this round.
- The other installed readers' exposure on the console (section 10).
- The slow launch phases (section 12).

## 12. Later

The diagnosis's speed fixes, each its own behaviour change, spec and
console comparison (diagnosis 3.2). Not part of this round.

| | Change | Saves [estimate] |
|---|---|---|
| S1 | The stage's zero-tail check in a guarded cached scope | about 2 to 4.5 s per zero-tail launch |
| S2 | K-UI: the prefix's SHA-256 from the pass that hashes the whole file | about 1.7 s per zero-tail launch |
| S3 | K-UI: store zero-tail records under a key the next launch asks for | 4 to 9 s on every repeat launch |
| S4 | The stage's waiting route reuses the first proof's family | 0.6 to 1.1 s (Dave Mirra), 0.2 to 0.3 s (Suzuki) |

The diagnosis's order: A1 first, alone; then S1; then S3 and S2; S4 last.

## 13. Effort per later step

Under AGENTS.md's 14 December rule. "The strongest model" is the one the
owner keeps for hard work; it is used only with the owner's go-ahead, and
only after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| Step 0 and the build from this spec (commits 1 and 2, checks 1 to 8) | high | off |
| The one independent read | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a page that names its check (0x30, 0x45, a new 0x100 PR) | high | off |
| Diagnosing a stop whose cause the page does not show (a RET page, a hang) | max; the strongest model only with the owner's go-ahead | off |
| Decision 2's K-UI route count, if asked | medium | off |
| S1 to S4, each spec and build | high | off |

## 14. Working names

- **A1:** the CD music reader leaves the disc check and, for the early
  pair, the function 1 head unpatched.
- **Switches:** `KUI_NATIVE_DISC_CHECK_PASS` (stage and worker; header
  predicate); recipe flag `TOY_DISC_CHECK_PASS`.
- **Predicate:** `kui_vmu_native_exit_hooked()`.
- **Dropped / kept entries:** the record's entries A1 leaves unpatched and
  unwitnessed / patches and witnesses as today.
