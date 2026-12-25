<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CART GD stop page: build evidence

13 December 2026 (CST, America/Chicago). Host and linked evidence only.
**No console test has run.** The spec is
[docs/cdda-early-sdk-cart-stop-page-spec.md](../../cdda-early-sdk-cart-stop-page-spec.md);
the study it builds on is
[docs/cdda-early-sdk-cart-disc-stop-study.md](../../cdda-early-sdk-cart-disc-stop-study.md)
with its evidence
[cdda-early-sdk-cart-disc-stop-2026-12-13](../cdda-early-sdk-cart-disc-stop-2026-12-13/README.md).
Packaging is a later commit, not recorded here.

No game file was read: none of the spec's checks needs one. No program,
disc data or save is in this folder.

## Baseline

- Remote Main fetched before the work: an ancestor of the branch
  (`git merge-base --is-ancestor origin/main HEAD`), so no merge.
- Base: reader `8f3c7caca525` (source `8f3c7cac`, module
  `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d`).
  The page's source with the switch off, at that label, gives those bytes
  (check 1).
- K-UI: `daa1ec0316e1`, not rebuilt.

## Commits

| Commit | What it holds |
|---|---|
| `990176ee5645` | The switch `TOY_GD_STOP_PAGE` (`Makefile.vmu-native-toy-suite`, `NATIVE_FLAGS` only, needs `TOY_EXIT_STACK=1`), `src/loader/toy_gd_stop_which.h`, the page in `src/loader/vmu_native_passive.c` (its exit stack block), the host test `tests/test_toy_gd_stop_which.c` and its standalone target `test-toy-gd-stop-which` in `Makefile` |
| `05c6ee60` | The reader-inputs record: `reader_inputs_sha256` `046c1b957071f77982c318e2e2ddc91e5e3b693deae35a0980e633676bf95ec1` from `tools/stage_distribution.py --print-reader-inputs` at `990176ee`. No build input changes (`config/distribution.json` is not read by the reader's recipe) |
| this one | This folder |

## The new reader

| File | Build | Bytes | SHA-256 | Payload |
|---|---|---:|---|---|
| `retail-native-cdda-990176ee5645.kui` | `990176ee5645` | 367,428 | `9b3b42a8ddfaddd99f305e79621327b7d175014a6ee3c0080dfbbc337b06274c` | 367,364 bytes, CRC32 `83E41818` (`outputs/check9-admission.txt`) |

Built by `build.sh stop` (the round's recipe with `TOY_GD_STOP_PAGE=1`) in
a clean worktree at `990176ee`. `build.sh off` builds the same source with
the switch off at label `8f3c7caca525`.

## Room (spec section 4)

`outputs/room.txt` (the study's `room.sh` on both builds):
- worker: `native-worker.bin` 52,512 → 53,472 bytes (**+960**, within
  the 1,536-byte stop rule); free to the stack 3,940 → **2,980** bytes from
  the last object (2,976 from the 32-byte aligned end); stack 1,984 bytes
  and span unchanged; the worker's link asserts (state below its stack,
  span, exports) pass. `report()` 0x6F8 → 0x91C bytes (the page's rows
  are inlined into it).
- low resident: image end `8C007DFC`, BSS `8C007E00`, unchanged, 4 bytes
  free.
- stage: `stage.bin` 358,116 → 359,172 bytes (+1,056, all `.rodata`);
  binary end `8CE576E4` → `8CE57B04` (limit `8CF00000`); live end
  `8CED5AE8` → `8CED5F08` (+0x420; limit `8CFE0000`; no live limit in this
  recipe).

## Checks (spec section 5)

| # | Kind | Result | Output |
|---|---|---|---|
| 1 | linked | **PASS.** `build/cart-off` (switch off, label `8f3c7caca525`) gives `8af84653…c49d`, the delivered bytes | `checks.sh`; `outputs/check1-baseline.txt` |
| 2 | linked | **PASS.** The worker's own compile line has `-DKUI_TOY_GD_STOP_PAGE=1` and compiled under `-Werror`; preprocessed, it holds the 33 region offset `_Static_assert`s of spec 3.1 (`outputs/check2-asserts.txt`). The flag reached only worker and read-ahead aux objects, never the low resident or the stage | `checks.sh`; `outputs/check2-static-asserts.txt`, `check2-asserts.txt` |
| 3 | linked | **PASS.** `module_parts.py`: with the label swapped, `resident-sci.bin` is whole in the new module four times, `native-ra-aux.bin` and `vmu-sd-profile.bin` once each. The worker and the stage do not match, as expected | `checks.sh`; `outputs/check3-module-parts.txt` |
| 4 | linked | **PASS.** `stage.elf`: `.text` 142,480 and `.bss` 517,096 in both; `.rodata` +1,056 = worker blob and reloc table +1,072, less 16 bytes of the 32-byte alignment fill before the aux blob | `checks.sh`; `outputs/check4-stage.txt` |
| 5 | linked | **PASS.** `sh-elf-nm --size-sort` of the two workers: `report` 1,784 → 2,332 bytes, `toy_gd_word_rows` new (152); `toy_gd_stop_rows` and `toy_exit_stack_rows` are inlined into `report` in this build. The only other line is a compiler switch table renumbered (`CSWTCH.467` → `CSWTCH.470`, 32 bytes in both) | `checks.sh`; `outputs/check5-worker-symbols.txt` |
| 6 | linked | **PASS.** Room as above; the worker grows by 960 bytes, within the stop rule | `checks.sh`; `outputs/room.txt` |
| 7 | host | **PASS.** `make test-toy-gd-stop-which`: the nine cases of spec 5.7. Line budget read from the two row lists: page 1 12 lines; page 2 12 with the game frame in RAM, 10 with `FRAME NOT IN RAM` | `checks.sh`; `outputs/check7-host-test.txt` |
| 8 | linked | **PASS.** `make test-game-vga` (64 profiles); `tools/check_native_test_vga.py` on the new build: VGA handoff, catalog and packaged boot stage | `check8.sh`; `outputs/check8-vga.txt` |
| 5.9 | linked | **PASS.** `runtime_package.py verify` on the new module (build `990176ee5645`, CRC32 `83e41818`) and on K-UI `daa1ec0316e1` (round 1's evidence copy, CRC32 `4703a32c`); `stage_distribution.py --output`, then `--verify-gui` of that K-UI; K-UI's production CD music route admission of the exact new module, 122 cases; `check_gui_lines.py --installed-has c0f17b54` | `check8.sh`; `outputs/check9-admission.txt` |

Checks 1 to 7 ran in a clean worktree at `990176ee`; check 8 and 5.9's
admission at `05c6ee60`, on the build from `990176ee`. Both worktrees had
no changes before or after.

## Known failures not run

The known failing targets (`tests/test_games_native_witness.py`,
`toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`, the route
re-bind test at its built-in sizes, `make test-toy-test-switches`) are not
among the spec's checks and were not run.

## Readings taken where the spec left a choice

1. **The read-ahead aux sees the flag.** In this recipe `NATIVE_FLAGS`
   also reaches the read-ahead aux's objects (`ra/`), as
   `KUI_TOY_EXIT_STACK` does. No aux source reads the macro, and the aux's
   bytes are unchanged (check 3). The low resident and the stage never see
   it (check 2).
2. **`FRAME NOT IN RAM`.** When F fails its test, page 2 prints
   `FRAME NOT IN RAM` and F as one legend and value row (2 lines) in place
   of the frame's 4 lines, as the exit page's `LINE NOT IN RAM` does.
3. **The SP word.** The `CALLS` row's SP is `kui_toy_exit_witness[1]`, as
   the spec's table names it; it is the same word the guard tests.
4. **Check 4's alignment.** The `.rodata` growth is the blob and reloc
   growth less 16 bytes: the 32-byte alignment fill before the aux blob
   went from 16 bytes to none.
5. **Check 5's names.** The two functions the spec expects to change are
   inlined into `report` in both builds, so `report` carries their
   growth. Strings are in `.rodata` sections without symbols.

## Not established

- Any console behaviour: whether the page appears at CART's stop, and
  what it shows, is the console run's question (spec section 6).
- The stage-end tests (`tests/test_stage_tv60.py`,
  `test_stage_memory_fit.py`, `test_stage_low_keep.py`) and the linked
  re-bind test at the new stage end `8CED5F08` were not run: the spec's
  checks do not name them. The stage end moved by 0x420 bytes.
- Other games' tests and original-executable tests: no SDK admission or
  game path changes (spec section 5).
- The page's SH code was not executed; its rule was, on the host (check 7).
