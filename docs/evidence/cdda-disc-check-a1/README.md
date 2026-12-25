<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: fix A1, the disc check left to the CD music reader's resident (the build)

The build checks of [cdda-disc-check-a1-spec.md](../../cdda-disc-check-a1-spec.md),
14 and 15 December 2026 (CST). Delivery record:
[cdda-disc-check-a1-delivery.md](../../cdda-disc-check-a1-delivery.md).
Nothing here was run on a console. The independent read was not run here
(the brief left it to the coordinator).

No game bytes are kept here. The owner's programs were read in place by
compiled tools and `python3 -I` scripts kept outside their folder. K-UI's
record files and the stage check's inputs stayed in scratch folders and
were deleted. The outputs hold ids, results, record digests, addresses,
log lines and module hashes only.

## The base and step 0 (`outputs/step0.txt`)

- A reader-only round against K-UI `24e67e824a4c`. The base reader is
  round 3's `40a75f064390` (`9d66064f…316a`).
- Remote Main `2a1679b4` is already in the branch's base `c656f666`; no
  merge. `check_gui_lines.py --installed-has 40a75f06` passes, before
  the build and again before packaging
  (`outputs/check-gui-lines-installed-has.log`).
- Round 3's recipe (`build.sh new 40a75f064390`) at `c656f666` gives
  `9d66064f…316a`. The spec's `reach.sh` there gives `reach.txt` and
  `reach.jsonl` byte-identical to the spec's: 195 READY, hooked exit
  entries 478 → 232, 144 programs lose `entries[1]`, 51 lose both, 12
  name their disc check, check failures 0. No stop rule fired. (The
  reach run was repeated on 15 December after a container restart
  cleared its first copy; the same bytes.)

## The commits

- `75805fbd` A1: the predicate `kui_vmu_native_exit_hooked()` (3.2), the
  stage's exit loop (3.3), the worker's exit witnesses (3.4), the recipe
  flag `TOY_DISC_CHECK_PASS` (3.7), with host tests.
- `e2779aa4` the reader-inputs record (`config/distribution.json`,
  `fca70190…2e7d`). No source change.

The reader's label is commit 1's, `75805fbde542`. It was built in a clean
worktree at commit 1 (`outputs/build-commit1.log`) and again at commit 2
to the same bytes (`outputs/build-commit2.log`).

## Checks (spec section 6)

| Check | Result | Output |
|---|---|---|
| 1 Switch off | PASS: round 3's recipe without the flag, label `40a75f064390`, gives `9d66064f…316a` at commits 1 and 2 | `check1-switch-off.txt` |
| 2 Preprocessing, switch off | PASS: 807 units (783 reader compile lines of the 8 installed recipes' dry runs, 24 K-UI), all equal to the base's; 74 open a changed file, the stage (`vmu_native_heap_probe_stage.c` ×6, `disc_vmu_stage.c` ×2) and worker (`vmu_native_passive.c` ×8) among them | `check2-commit1.txt` |
| 3 Host cases | PASS: `run_native_exit_rules.sh` in all 13 states with the originals, the new `disccheck` state included; `run_disc_check_pass.sh` (stage loop on and off; worker on and off); `test_disc_vmu_return_stage.py`; `make -k test-shared-game-launch` fails only at the witness test's known statement, after the new statement | `check3-*.txt` |
| 4 K-UI's answers with the actual file | PASS: 426 rows, 0 differ from round 3's route E; READY 195. Production admission of the packaged reader on the CD music route: PASS (the CART route on `be05b52800ec`) | `check4-compare.txt`, `gui/route-packaged.log` |
| 5 Other modules keep their bytes | PASS: the installed CD music reader `2169b7ca8619`, the installed and Test 84 duals, the physical root equal between `24e67e82` and commit 2; 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt = `be05b52800ec`'s packaged bytes | `check5-readers.txt` |
| 6 VGA | PASS: `check_native_test_vga.py` on the new reader; `make test-game-vga` in the K-UI worktree at `24e67e82` | `check6-vga-module.txt`, `gui/game-vga.log` |
| 7 Room | PASS, within 3.8's stop rule: stage +64 bytes (stop 128), worker +32 (stop 64), auxiliary, front page (2,236), low reader (label replaced) and low hook unchanged. The stage end moved `8CED8148` → `8CED8188`, so round 3's check 6 ran at both ends: 195 records, the same records and answers, 0 differ | `check7-room.txt`, `check7-stage-*` |
| 8 The worker's patch checks, linked | PASS, see below | `check8-worker-sh4.txt`, `check8-linked-read.txt` |

### Check 3 in detail

- `tests/run_native_exit_rules.sh` with the originals read in place: all
  13 states pass, the new `disccheck` state: "entries[1] dropped in
  families 1 to 21, entries[0] in 7, 8, 10, 11, 14 only". It ran in the
  A1 worktree before commit 1, with the test and source files equal to
  commit 1's (`git diff HEAD` empty for them after the commit).
- `tests/run_disc_check_pass.sh` at commit 1: the stage's production
  exit loop, switch on, 12,334 checks over families 7, 8, 4, 9, 21, 19 at
  both alignments (dropped windows keep the game's bytes, kept windows
  hold today's patch, 9/7 on any changed window); switch off 12,198 as
  today. The worker, switch on: 38 records, 576 dropped-window bytes
  ignored, 396 kept-window halfwords stop the free with 0x30, 38 admitted
  frees (8,545,285 checks); switch off 8,571,337 checks, as at the base.
- `make -k test-shared-game-launch` at commit 2: `test-games-native-route`
  first stopped with "No space left on device" in the host's `/tmp`; run
  alone with `TMPDIR` elsewhere it passed. The six recipe tests that the
  witness test's failure kept from running passed alone.
- Not rerun: the base's other known failures (`test-toy-wire-report`
  :423, `toy-wire-linked-check`, `route-rebind`, `test-toy-test-switches`,
  `test_native_stage_discovery_scope.py`), as in round 3.

### Check 8

`kui_vmu_native_passive_arm()` was not run whole on `tests/sh4_mini.py`.
Before `prepare_installed_hooks()` it proves the heap lease, the SDK image
and its coherence slot and builds the virtual card, which needs a game's
memory in place; and `prepare_installed_hooks()` is inlined into it, so
it cannot be called alone. Instead `check8.py` runs the **linked exit
loop itself** on `sh4_mini`, from the instruction that loads the exits
record's address to the loop's exit, with the linked `prepare_hook_entry()`,
`ram()`, patch encoder and `hook_word()`, for a family 7 and a family 4
record at a word-aligned and a halfword-aligned entry. It compares with
the base worker's (`40a75f064390`) linked loop on the same records, not
with the host build's table:

- family 7: base 5 / 7 exit words, new 0 (nothing witnessed);
- family 4: base 6 / 8, new 3 / 4, equal to the base's `entries[0]` words;
- no new word masks a byte of a dropped window. 4 of 4 PASS.

The stage's linked exit loop and the worker's loop were also read
(`check8-linked-read.txt`): both test `i>1`, then `i==1`, then for
`i==0` the bit `family-7` of `0x9B` (families 7, 8, 10, 11, 14); the
stage still compares each 12-byte window first (page 9, detail 7).

## Package

`package.py` (round 3's without the K-UI files) wrote the archive and
`package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt`.
The delivered module is kept here as `retail-native-cdda-75805fbde542.kui`.
Extract-and-verify: `outputs/package-verify.txt`.

## Scripts

`build.sh` (new LABEL / off), `check1.sh`, `check2.sh`, `check4.sh`,
`check5.sh`, `check6.sh` (check 7's second part), `room.sh`, `check8.py`,
`package.py`, `README.template.txt`.
