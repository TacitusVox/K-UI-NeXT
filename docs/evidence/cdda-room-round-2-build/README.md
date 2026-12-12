# Room round 2: build evidence

Build evidence for commit `99d6c6eb` ("CD music reader: room round 2, three
worker buffers share one block"), its linked check `03841c42` and the
reader-inputs record `1c2ef776`, against
[`docs/cdda-room-round-2-spec.md`](../../cdda-room-round-2-spec.md). Made
12 December 2026, 08:45 CST (America/Chicago). This is host and linked
evidence only. Nothing here was run on a console. It holds no delivery
record and no ZIP.

## Inputs

- **Base:** `5e4a7842d3c6`, the accepted CD music reader of the TMU2 reset
  round ([its README](../cdda-tmu2-reset-round-1/README.md)), SHA-256
  `75f02bbc…9650`, payload CRC32 `38C335E8`.
- **The spec was re-based.** It was written on 9 December against
  `116aa23527c4` and K-UI `2ef39f4e2f3c`. Every figure below was taken
  again on today's reader and recipe; the design is as written.
- **Main:** `2a1679b4`, already merged into the branch. It had not moved
  when checked before commit 1.
- **K-UI:** `70cec325e38a`, the installed one (`gui-lines.txt`).
- **The recipe:** 5e4a7842d3c6's plus `TOY_CDDA_SHARE=1` (`build.sh` here):

      make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
        TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
        TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
        TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
        TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 \
        BUILD_ID=99d6c6eb6b93 BUILD=build/room2-new build/room2-new/retail-toy-test-105.kui

  The comparison build `build/room2-ctl` is the same command without
  `TOY_CDDA_SHARE=1`, at the same label. The switch-off builds
  `build/room2-off0` and `build/room2-off2` are that command at
  `BUILD_ID=5e4a7842d3c6`.

## The new reader

`retail-native-cdda-99d6c6eb6b93.kui` is a copy of
`build/room2-new/retail-toy-test-105.kui`.

| | |
|---|---|
| Build | `99d6c6eb6b93` |
| Bytes | 364,140 |
| SHA-256 | `81a6e354487ccfff277b1e975f68922da288633afa01b2b17b399fca444ee1fd` |
| Payload | 364,076 bytes, CRC32 `066693a1` |
| Stage end | `8CED5228` (5e4a7842d3c6: `8CED5228`; unchanged) |
| Report | still TEST 105 |

## The worker's room

| | 5e4a7842d3c6 (and `room2-ctl`) | 99d6c6eb6b93 |
|---|---:|---:|
| Code | 8C100050, 0xBF50 | the same |
| Read-only data | 8C10BFA0, 0xAB8 | the same |
| Data | AC10CA60, 0xC | the same |
| Variables | AC10CA80, 0x3DC0 (15,808) | AC10CA80, 0x2BC0 (11,200) |
| Last variable ends | AC11083C | AC10F63C |
| Variables' end (aligned) | AC110840 | AC10F640 |
| Free below the stack | 4 bytes | 4,612 bytes |
| `issued_chain_storage` | AC10D660 | AC10D460 |
| Stack | AC110840, 0x7C0 (1,984) | the same |
| Deepest stack path (`stack_depth.py`) | 1,608 | 1,608, the whole output identical |

The new map places every variable exactly where `share_layout.py`
predicted from the switch-off map (`room.txt`). The 9 December figures
hold today except one: read-only data is 0xAB8 (was 0xAB4) and its
alignment pad 0x8 (was 0xC), so the data and the variables start where
they did. Code and read-only data can grow 8 bytes before the data moves
32 (9 December: 11). The 4,612 bytes lie below the stack and are shared by
code, data and variables, which the linker places in one pool. The stack
keeps its 4 bytes over its floor.

## Step 0: the premises, re-checked on today's source

On `9d64fca4` (before commit 1) with today's recipe, `build/room2-off0`
(`75f02bbc…`, the accepted bytes). Output in `premises.txt`.

| Premise (spec, "The three buffers and their lives") | Today |
|---|---|
| Variables and who names them (`refs.txt`) | `refs.py` output identical to 9 December's: same addresses, sizes and naming functions |
| `share-layout.txt` | identical |
| `names.txt`: 13 uses on 11 lines in the preprocessed worker | the same 13 uses; line numbers moved by 3 and 12 |
| `reader_only()` the constant true | yes: `return 1;` as preprocessed |
| 1. Arm before any hook | `vmu_native_passive_stage.inc`: arm at line 578, the submit and completion patches at 623 to 631 (heap and restart patches between them, after arm) |
| 2. Nothing keeps the ranges | `kui_vmu_native_lifetime_prepare` (`src/core/vmu_native_lifetime.c` 57 to 130) unchanged: copies, keeps no pointer, requires the plan apart from its inputs |
| 3. `chain` only during play | linked callers: submit, completion, `controller_suspended` |
| 4. The report is the end | `report` noreturn; called only from `fail` and `kui_vmu_native_passive_report`, that one only from the terminal stub; the five entries raise the mask at hooks.S lines 28, 207, 306, 425, 518 before any call |
| 5. The card write | `kui_vmu_native_persistent_sd_transaction` writes the block only for `&config.toy_report`; otherwise −1 (`vmu_native_passive.c` lines 947 to 965 at `9d64fca4`) |
| 6. No other code names the three | see the finding below |
| 7. No DMA into `captured` | as before: the controller buffers at +2,048 are a DMA target only inside the report; the workspace is fully written (`rx` filled with FFFFFFFF, `tx` set) before each use |
| Code since 9 December | route re-bind and the fixed wait live in the auxiliary (`toy_cdda_aux_card.inc`, `toy_wire_ahead.inc`) and write the region, the keep and the arena; game stack, low keep and TMU2 are stage-only; heap restart, start, routine and driver restart name none of the three (refs identical) |

**A finding, not a change since 9 December.** objdump names only literal
words at an object's start. Every word that lies inside one of the three,
at any offset (`datawords.py`), adds `toy_report_pause` (+0x800, the
controller's buffers) to the block's users, and words at +0x400, +0x10,
+0x46 and +0x3f4 in functions already listed. `toy_report_pause` is called
only from `report`, and its source at `116aa235` is the same, so it was a
user on 9 December too. It is the report's own wait for Start, using the
+2,048 workspace the spec gives to the report. The lives hold; the spec's
list of users is one short. The linked check (commit 2) finds users by
address range and names `toy_report_pause` in its list.

Also checked because the block now holds older data when the report
begins: `toy_report_format` fills the whole report file region with
spaces before it writes (`memset(text,' ',KUI_TOY_REPORT_FILE_BYTES)`), the
card write reads into +1,024 before it compares, and a chain compare can
pass only at the captured length and count, so no word beyond the capture
decides a result.

## Each check and its result

| File | Command | Result |
|---|---|---|
| `switch-off.txt` | `build.sh` without the switch at `BUILD_ID=5e4a7842d3c6`, at `9d64fca4` and at `99d6c6eb` (clean trees) | Both `75f02bbc…9650`, the accepted bytes; the same `toy-suite-config` |
| `toy-test-switches.txt` | `make test-toy-test-switches` | **Fails, before and after commit 1, with the same six files** (see "Known failures"). `vmu_native_passive.c` with the switches off has the same fingerprints, both modes, before and after |
| `parts.txt` | `cmp` of each part, `stagecmp.py`, `kuicmp.py`: `room2-ctl` against `room2-new` (one label) | Same bytes: both low readers (`resident-sci.bin`, `resident-legacy.bin`), VMU profile, small worker, auxiliary and its fix-up table. Different: the worker's image and table, and `stage.bin` only inside the worker's image and table (0x23A80 to 0x320A8); the module only there and in its header's two CRC words (0x20, 0x3C) |
| `objcmp.txt` | `docs/evidence/cdda-b2-round-1/objcmp.py build/room2-ctl build/room2-new` | `vmu_native_passive.o`: 87 sections equal, only symbols and relocations differ. `vmu_native_heap_probe_stage.o`: only `.rodata.native_worker` (58,920 bytes, the worker's image and table). `entry_asm.o`: only `.stage_blob` (the stage, carrying the same image). The other 20 that differ are the low readers' LTO objects, which differ between any two build directories (the second run, two switch-off builds) |
| `workercmp.txt` | `workercmp.py build/room2-ctl build/room2-new` | PASS. Sections the same but the variables; 178 functions, the same names, addresses and sizes; 82 functions differ in bytes, all in literal words, and all but 5 words name the same symbol and offset in both. The 5: `chain` 3 (`_captured`+0, +0, +0xC to the block +0, +0, +0xC), `kui_vmu_native_passive_arm` 1 and `protect_range` 1 (`_protected_ranges`+0 to the block +0). Exports and read-only data: only words naming the same symbol (`__vmu_native_worker_bss_end` AC110840 to AC10F640). Fix-up table: 876 entries at the same positions; header differs in its hash words 0x24 to 0x47; 626 values the same, 245 moved with their variable, the same 5 renamed |
| `parts-in-module.txt` | `parts_in_module.py NEW.kui 5e4a7842d3c6 99d6c6eb6b93` with `room2-off2`'s parts | resident-sci (4 copies), resident-legacy: the label only. VMU profile, auxiliary and its table: identical. Worker image and table: the label and the moved words above. `worker.bin` is not in this reader at all, before or after |
| `linked-check-make.log` | `make … TOY_CDDA_SHARE=1 BUILD=build/room2-new toy-wire-linked-check` | The new check and its self-test pass (24 readings refused); then the known failure with the same text at `test_toy_cdda_page_relocate.c:135` (the Makefile line is 1378, was 1362, for the added lines). The module's bytes did not change |
| `linked-check-after-relocate.log` | The target's remaining steps by hand, as the earlier rounds | Identical to the TMU2 round's log apart from the build directory: all pass, except `test_toy_route_rebind_linked.py` with its built-in sizes (30,688 and 8CED4FC8); given `30656 2688 8ced5228` it passes |
| `standing.txt` | `tests/test_stage_tv60.py`, `test_stage_memory_fit.py`, `test_stage_low_keep.py` (each `--build build/room2-new`), `tests/test_stage_distribution.py` (after commit 3), `stack_depth.py build/room2-new` | All pass, each at stage end 8CED5228. The full `stack_depth.py` output is identical to 5e4a7842d3c6's |
| `hook-putback-test.txt` | `python3 tests/test_stage_hook_putback.py --build build/room2-new` | PASS, rc=0 (its own standing cases, mutation cases among them, as the MagForce round ran it) |
| `room.txt` | `share_layout.py` on both builds; the maps' sections | 4 bytes free before, 4,612 after; the new map equals the prediction |
| `gui-lines.txt` | `python3 tools/check_gui_lines.py --installed-has 7b22fd20` | PASS: installed K-UI `70cec325e38a` contains `7b22fd2000a9` |
| `kui-admission.log` | `make test-games-native-cdda-route CDDA_READER_MODULE=…/retail-native-cdda-99d6c6eb6b93.kui`, in a K-UI worktree at `70cec325e38a` | PASS (122 cases), module `99d6c6eb6b93`, rc=0 |
| `runtime-package-verify.txt` | `python3 tools/runtime_package.py verify retail-native-cdda-99d6c6eb6b93.kui` | build `99d6c6eb6b93`, crc32 `066693a1`, rc=0 |
| `vga-new.txt` | `python3 tools/check_native_test_vga.py build/room2-new` | PASS |
| `test-game-vga.log` | `make test-game-vga` | PASS (64 profiles) |
| `readers.txt` | `SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh 9d64fca4 03841c42 room2` | BEFORE = AFTER for all four readers (control `2169b7ca8619` = its packaged bytes, installed dual `f8807cb16561`, Test 84's dual `4abc63b0cc58`, physical root). 24 CE recipes, 0 differ. Worktrees clean |
| `host-tests.txt` | E1's restart, start and routine tests on the supplied programs, the driver-restart host test and E1's standing host tests (`host.sh`) | All pass on `build/room2-new`. Restart: 12 tests, 2 run and pass (the rows against K-UI's; 2.01's release through the linked hook), 9 skipped for want of the US UT `UTDC.BIN` and 1 for want of a build without `TOY_HEAP_V201`. Start: 4 of 4. Routine: 10 of 10. Driver restart: "start row: handler accepted, low heap hook refused", "UT row: as before", as E1's. Heap, placement, exit rules, launch cache and hints: pass. Program inputs with full hashes at the end of the file |

## The new test

`tests/test_toy_cdda_share_linked.py WORKER_ELF [--self-test]`, run by
`toy-wire-linked-check` when `TOY_CDDA_SHARE=1`, ahead of its other steps.
On `build/room2-new`:

    PASS room round 2 (SHARE) linked: _issued_chain_storage is 4096 bytes at ac10d460;
    no _captured or _protected_ranges; its users are exactly chain (+0x0,+0xc),
    kui_vmu_native_passive_arm (+0x0), kui_vmu_native_persistent_sd_transaction (+0x0,+0x400),
    protect_range (+0x0), report (+0x0,+0x3f4), toy_report_format (+0x0,+0x10,+0x46,+0x3f4),
    toy_report_pause (+0x800); no table word inside it; chain called from controller_suspended,
    kui_vmu_native_passive_complete, kui_vmu_native_passive_submit only; report from fail,
    kui_vmu_native_passive_report; arm only from the exports; the 5 entries set the mask to 15
    before their first call

It finds a user by the literal words a function loads (any offset, any
alias), and a call by a literal word or a branch that names a function's
start. Beyond the spec's list it also holds `toy_report_format`,
`toy_report_pause` and the card write to `report` as their only caller,
and requires that no word outside the code lies inside the block. The card
write's address is in the exports table, as it was; its refusal of any
context but the report's is in the source (premise 5), not in this check.
On `room2-ctl` (switch off) it fails, as it should: `_captured` and
`_protected_ranges` are linked. Its self-test refuses 24 doctored readings.

## Known failures: which showed

- **Showed, with the recorded text:**
  - `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`;
  - `test_toy_route_rebind_linked.py` with its built-in sizes.
- **Also showed, and not in the round's list:** `make test-toy-test-switches`
  fails at `9d64fca4`, before this round's commits, naming six files
  (`include/kui/vmu_native_passive.h`, `src/loader/retail_resident.c`,
  `src/loader/retail_stage.c`, `src/loader/vmu_native_heap_probe_stage.c`,
  `src/loader/vmu_native_passive.c`, `src/loader/vmu_native_passive_stage.inc`).
  Commit 1 does not change what it checks: `vmu_native_passive.c`'s
  fingerprints with the switches off are the same before and after (the
  Makefile is not in its list). Why the recorded fingerprints no longer
  match was not studied.

## Not run, and why

- **Console:** nothing.
- **The CONTROL reader's admission** (`5e4a7842d3c6`) by K-UI
  `70cec325e38a`: not rerun; the TMU2 round recorded it
  (`../cdda-tmu2-reset-round-1/kui-admission.log`), with the same K-UI and
  the same file.
- **The restart test's UT cases** (9 of its 12): the US Unreal Tournament
  `UTDC.BIN` is not in the bundle. Two scratch copies with different hashes
  exist and no record names either hash, so neither was used. Its 2.01
  control case needs a build without `TOY_HEAP_V201`; none was made.
- **The host tests' counts were not compared one by one with E1's.** The
  host sources gained cases in later rounds, so E1's counts are not this
  tree's; a like-for-like count would need the same run at `9d64fca4`,
  which was not made. The host models compile the worker without SLIM
  (`TOY_SURVEY_MIXED_PAD_HOST_FLAGS`), so none of them contains SHARE: they
  can show only that nothing else moved.
- **The start, routine and restart tests on the switch-off build** (E1 ran
  both sides): only the new build was run.
- **No mutation testing** beyond the new check's own self-test.
- **No independent read** here; the main session arranges the spec's one
  read.

## Extra runs and deviations

- **A provisional build** before commit 1: the recipe with the switch at
  `BUILD_ID=5e4a7842d3c6` (`build/room2-prov`, not delivered), compared with
  the switch-off build at that label, to meet the stop rules before
  committing. It gave the same comparison results as above.
- **`toy_report_pause`** is in the new check's list of users (the finding
  above); the spec's list does not name it.
- **`chain` has three moved literal words, not two:** the third is
  `captured+0xC` (`captured+at+3u`), which objdump did not name in the
  study's `names.txt`.
- **The fix-up table's values** change for every word that names a moved
  variable (245, each the same symbol and offset), not only its hash
  words: an entry holds its word's linked value. Positions are the same.
- **`entry_asm.o`** differs too (`objcmp.txt`): its `.stage_blob` is the
  stage, which carries the worker's image. The spec named two objects.
- **The stage end** is 8CED5228 on both sides (the spec's 8CED4E88 was
  9 December's).
- **`make test-toy-test-switches`** could not pass (above).
- No existing test file was changed.

## Scripts here

| File | What it is |
|---|---|
| `build.sh` | The recipe: `build.sh BUILD_DIR LABEL [TOY_CDDA_SHARE=1]` |
| `workercmp.py` | The function-by-function comparison of two linked workers, the exports, read-only data and fix-up table |
| `stagecmp.py`, `kuicmp.py` | Where two stages, or two modules, differ against where each carries the worker's image and table |
| `host.sh` | The restart, start and routine tests, the driver-restart host test and E1's standing host tests, as run (the session's scratch paths) |
| `callers.py`, `datawords.py` | Step 0: exact-name callers in a disassembly; every word inside the three buffers |
| `switch_fp.py` | `test-toy-test-switches`' two fingerprints of one source |
