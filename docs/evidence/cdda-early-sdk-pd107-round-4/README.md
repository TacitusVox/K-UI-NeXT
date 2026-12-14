<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the early SDK, pd 1.07 round 4 (the build)

The build checks of
[cdda-early-sdk-pd107-round-4-spec.md](../../cdda-early-sdk-pd107-round-4-spec.md),
13 December 2026 (CST). Delivery record:
[cdda-early-sdk-pd107-round-4-delivery.md](../../cdda-early-sdk-pd107-round-4-delivery.md).
Step 0 (F-1's review on the model's memory):
[../cdda-early-sdk-pd107-round-4-step0/](../cdda-early-sdk-pd107-round-4-step0/README.md).
Nothing here was run on a console.

No game bytes are kept here. The owner's programs were read in place
(the 20 November bundle, `B2_CORPUS`). The outputs hold ids, results,
record digests, log lines and module hashes only.

## The commits

| Commit | What | Kind |
|---|---|---|
| `11f7e07a` | K-UI: syMalloc 1.01's start-up call through the wrapper form (Godzilla Generations, spec 3.3, 3.7) | source |
| `8f841f10` | K-UI: layout rule D2 for the pd 1.07 layout and Monaco's start-up row (spec 3.5, 3.6) | source |
| `fb41effd` | the reader-inputs record (`config/distribution.json`) | record |

All three touch K-UI's record builder only: the new code sits under
`KUI_NATIVE_PD107_DISCOVERY` or `KUI_NATIVE_LAYOUT_RULES`, which
`Makefile.dc` sets on K-UI's objects and no reader recipe sets.

## Modules

- **K-UI** `fb41effd8238`: 3,896,312 bytes, SHA-256
  `c7da5740ecbcf5ba8cc7576b96f0efa764d0a8dd1920a8d06a26352b792af717`,
  payload 3,896,248 bytes, CRC32 `6E9593C4`. docs/gui-lines.md's recipe in
  a clean worktree at `fb41effd` (`gui.sh`). `kui-runtime-fb41effd8238.kui`
  and `kui-boot-fb41effd8238.kui` here, identical.
- **The CD music reader** `36dda6dc085a`: not rebuilt for delivery and
  not in the archive. Rebuilt at each source commit by round 3's
  `build.sh new`, it gives its recorded bytes (check 2). Its packaged copy
  is `../cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui`.

## Checks (spec section 5), all pass

| # | Kind | Result | Output |
|---|---|---|---|
| 0 | original-backed host model | **PASS** for both programs; the stop rule did not fire | step 0's folder |
| 1 | linked | **PASS.** Round 3's `build.sh new` at `98e7183e` gives `9aab6ad6…6b6115d1` (`36dda6dc085a`); K-UI by gui-lines.md's recipe at `98e7183e` gives `b4fb080b…a41f3bd` (`98e7183e1f40`) | `outputs/check1-builds.txt` |
| 2 | linked | **PASS** at both source commits. The reader rebuilt by the same recipe and label is byte-identical to `36dda6dc085a`. `vmu_native_heap.c` (native and stage), `vmu_native_layout.c` (native and stage) and `vmu_native_resolution_cache.c` (stage), preprocessed by the build's own five compile lines, equal `98e7183e`'s, 5 of 5 | `check2.sh`; `outputs/check2-c1.txt`, `outputs/check2-c2.txt` |
| 3 | authored models | **PASS.** `tests/run_native_exit_rules.sh` in all eight states at each source commit (exit 0), with the new cases of section 4: the wrapper form and each refusal (`test_vmu_native_heap_bottom_code.c`), the launch check's line and store rule (`test_games_native_cache.c`), D2 for the pd 1.07 layout (`test_vmu_native_layout_rules.c`), the family-7 row (`test_vmu_native_heap_start_row.c`), the fake's new arguments. Line 2's refusal without the switch: one extra compile with `KUI_NATIVE_PD107=1` and no discovery switch, not one of the eight states | `outputs/check3-exit-rules.txt`, `outputs/check3.txt` |
| 4 | original-backed, production code | **PASS.** Round 3's `route426.sh` over the 426 with the packaged reader's bytes, base `98e7183e` against each commit. Commit 1: only 502 changes, UNSUPPORTED → READY (driver 5, heap 7/4, exit 21, kind 6, replayed, not stored), record `1b872102…`, with the wrapper line and the RAM-end line; READY 180 → 181. Commit 2: 502 and 753; 753 READY with the same families, not stored, record `943ba477…`, with "layout rule D2" and the RAM-end line; READY 182; commit 1 → commit 2 changes 753 only. Both digests equal the spec's. Every other row equal, the module word `0xF80003FF` in both; the D2 line elsewhere as at the base (1218, 1219, 1220, 752, 950). K-UI's production admission of the CART title route on `be05b52800ec`'s bytes: 140 cases | `route426.sh`/`route426.c` (round 3), `check4_compare.py`; `outputs/check4-*`, `outputs/gui/route-packaged.log` |
| 5 | linked | **PASS.** Round 3's `check8.sh`, `f5052fc8` → `fb41effd`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes do not differ; the CART lease reader rebuilt at `fb41effd` equals `be05b52800ec`'s packaged bytes | `outputs/check5-readers.txt` |
| 6 | original-backed, linked source | **PASS.** The spec's `stage_replay.sh` with K-UI's side at `8f841f10` and the reader's side at `98e7183e`: the stage's replay accepts 502's and 753's records, and 583's and 868's as before; the lines equal the spec's prototype output | `outputs/check6-stage-replay.txt` |
| 7 | linked | **PASS** as round 3's check 7 read them: the pins read the same at `98e7183e` and `fb41effd` (Maple discovery, extent and the stage's check hold; the layout step and the relay as at the base). The witness test fails at its old statement, line 200 (181 at the base; this round's two statements before it pass) | `outputs/check7-*` |
| 8 | linked | **PASS.** K-UI: `runtime.kui` +24 bytes, payload +24, memory +32; code +2,264 bytes, the first segment growing into its alignment gap below `8C21E000` (4,448 bytes still free there). Under the 4 KiB stop rule. Reader: 0 | `outputs/room.txt` |
| + | linked | `runtime_package verify` on the K-UI, `36dda6dc085a` and `be05b52800ec`; `--verify-gui` of the K-UI against the staged software (1,556 checks); the CD music route test with synthetic modules (142 cases); `check_gui_lines.py` PASS at `fb41effd8238`; the reader-inputs record equals `--print-reader-inputs` | `outputs/gui/` |
| + | linked | The switches' reach in K-UI's 264 compiles: `KUI_NATIVE_PD107_DISCOVERY=1` on five K-UI objects (`vmu_native_resolution_cache.c`, `vmu_native_layout.c`, `vmu_native_heap.c`, `vmu_native_discovery_pd107.c`, `games_retail.c`); the reader's `KUI_NATIVE_PD107_RAM_END=1` on none; the new log line once in the K-UI image | `outputs/gui/switch-reach.log`, `outputs/gui/new-line.log` |

VGA: no reader is built and the reader's bytes are check 2's, so round
3's VGA check is not repeated (spec section 5).

The package's extract-and-verify is `package-verify.txt`.

## The independent read

Run 13 December 2026 by a separate agent at high effort, read-only,
over the source diffs of `11f7e07a` and `8f841f10` (its checkout had no
`.deps`, and it did not have the commits' tests) against the spec and the
base `6df66120` (the same source as `98e7183e`). **No defect that changes
a result.** Low notes, none fixed this round:

1. **The helper goes by distance only**
   (`kui_vmu_native_heap_call_is_wrapper()`, `include/kui/vmu_native_heap.h`).
   A wrapper-form record whose caller's JSR sat 2 to 16 bytes after the
   slot's load, just past the wrapper, would get no line and be stored.
   That is the spec's own definition (3.3, "K-UI's helper"); in Godzilla
   the call comes before the load, and no row of the 426 changes.
   Closing it is a spec change.
2. **Condition 3 accepts an RTS with any delay slot** (`v101_wrapper()`
   step 3), where the tail rule asks for RTS then NOP. As the prototype
   and the spec's wording ("an RTS and its delay slot"); nothing falls
   through either way.
3. **A comment overstates the check:** step 5 and 6's comment says no
   word may name "the two halfwords before" the entry; the code refuses
   entry-2 only, as the tail rule does. Entry-4 is the RTS or a zero
   halfword.
4. **Test gaps** (none hides a defect found): no JSR within 16 bytes; two
   loads of the naming word; a MOVA reaching the slot; two starts giving
   different pairs; the helper at 16 and 17 bytes. Commit 2's plumbing
   (the rules through `kui_vmu_native_discover_layout_pd107()` and
   `discover()`) has no host unit test; the 426 run (753) covers it.
5. It saw that, with commit 1's source alone, the base cache test's
   direct family-7 fixture reads as a wrapper and fails at its store
   check (line 2309). Commit 1's test change gives that fixture a call 8
   bytes after its load (build record, "Where the spec was read"); the
   runner passes in all eight states at both commits.

Checked with no finding, by its reading: conditions 1, 2 and 4 to 9 as
written; every read of the whole-image scans inside the image, the
table's end overflow caught by `span`, aliases compared by physical
address; the store rule (direct family-7 records stored as before); the
log order; D2 only where the first form found no root and the rules ask
for D1 and D2; Monaco's row against the spec's values, under the switch;
the switches set on K-UI objects only. It ran the eight-state runner on
the source diffs (states off to early pass; pd107 stops at note 5, since
it had not the commits' tests) and preprocessed the three files without
the discovery switch: none of the new code appears. Not checked by it:
the commits' tests and the witness test, the 426 comparison, the reader's
bytes, room.

## Where the spec was read

- **Monaco's row is under `KUI_NATIVE_PD107_DISCOVERY`** as well as the
  table's own `KUI_NATIVE_EXIT_RULES`: the spec says all new code is
  under that switch or `KUI_NATIVE_LAYOUT_RULES` (3.9). Without the switch
  the table has its six rows as before.
- **The wrapper's whole-image scans** (3.3, conditions 5 and 6) compare
  physical addresses, so a word or load naming the entry or body in
  another RAM alias counts. A MOV.W or a branch reaching either half of
  the allocator's slot refuses.
- **The direct family-7 call in K-UI's cache test fixture** was given a
  JSR 8 bytes after its load, as a real direct call has; before, its call
  fields were left at the mock's values, which the new helper would read
  as a wrapper.
- **The D2 test** calls `pd107_from_bound()` directly on an authored
  image built from the layout's own tables and an authored driver record;
  the driver's discovery is round 2's and not re-authored. The production
  path through `discover()` is check 4 (753).
- No departure in behaviour or scope.

## Known failures seen

- `tests/test_games_native_witness.py` at its old statement (line 200;
  181 at the base), as in earlier rounds.

## Not run here

Any console test; mutation testing; the stage-end and route re-bind
linked tests (the reader is unchanged); round 3's VGA check (as the spec
says). Repeat-launch time for the two unstored records is not measured.

## Files

| File | What it does |
|---|---|
| `check2.sh` | Check 2: the reader rebuilt at a commit against `36dda6dc085a`'s bytes, and the three shared files preprocessed by the build's own compile lines against `98e7183e`'s |
| `check4_compare.py` | Check 4: the 426 rows, base against a commit (1 or 2) |
| `gui.sh` | The K-UI build and its linked checks in a clean worktree (round 3's, with this round's log line and no VGA step) |
| `package.py`, `README.template.txt` | The manual-copy archive; `package-*` are its README, INVENTORY and SHA256SUMS |
