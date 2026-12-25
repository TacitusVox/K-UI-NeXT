# Stream ports round 1: build evidence

Build evidence for commits `948759b9` (A: the port-split list, four games
that lose nothing) and `87b0cf7e` (B: the three Bangai-O rows), their
linked checks `a74158d5` (C) and the reader-inputs record `fbdac344` (D),
against [`docs/cdda-stream-ports-spec.md`](../../cdda-stream-ports-spec.md).
Made 12 December 2026, 14:00 CST (America/Chicago). This is host and
linked evidence only. Nothing here was run on a console. It holds no
delivery record and no ZIP.

## The owner's decision: A and B in one reader

The spec (section 5, "One reader or two") left it to the owner. The
owner decided on 12 December 2026, before the build: **commits A and B go
into one reader, for one console round.** This departs from the letter of
the standing rule (one behaviour change, then its console comparison,
before the next) by the owner's choice. The reasons the spec gives: a row
acts on its own program only, by exact identity; the stage's code is the
same in A and B (B adds table data only); each growth of the stage would
need the placement check and the controls again. Each of A and B is still
its own source commit, and B can be withdrawn alone.

## Inputs

- **Baseline:** the accepted CD music reader `99d6c6eb6b93`, SHA-256
  `81a6e354…444ee1fd`, payload CRC32 `066693A1`, stage end `8CED5228`
  ([its build evidence](../cdda-room-round-2-build/README.md)).
- **Main:** remote Main's head is `2a1679b4` ("Docs: correct the source
  inventory's Smash build findings"), checked before commit A. It had not
  moved since room round 2 and is already in the branch
  (`git merge-base --is-ancestor origin/main HEAD`). Nothing was merged.
- **K-UI:** `70cec325e38a`, the installed one, unchanged (`gui-lines.txt`).
- **The recipe:** room round 2's plus `TOY_PORT_SPLIT=1` (`build.sh` here,
  which is room round 2's `build.sh` with a `REPO` variable for clean
  worktrees):

      make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
        TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
        TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
        TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
        TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 \
        BUILD_ID=87b0cf7e4123 BUILD=build/ports-new build/ports-new/retail-toy-test-105.kui

  The label is B's commit, the last commit that changes a reader byte.
  The comparison build `build/ports-ctl` is the same command without
  `TOY_PORT_SPLIT=1`, at the same label. `build/ports-a` is the recipe at
  commit A with A's label `948759b94e83`. The same bytes come out of clean
  worktrees at `87b0cf7e` and at `fbdac344`.
- **The owner's programs:** the seven `1ST_READ.BIN` and `IP.BIN` of the
  session's bundle, read in place by the host test; full hashes at the end
  of `host-test.txt`. Nothing of them is in the repository.

## The new reader

`retail-native-cdda-87b0cf7e4123.kui` is a copy of
`build/ports-new/retail-toy-test-105.kui`.

| | |
|---|---|
| Build | `87b0cf7e4123` |
| Bytes | 365,052 |
| SHA-256 | `971504bfa0cf78c7c17e742d6c57f4551696a17ce0d545518ae3acd76702a701` |
| Payload | 364,988 bytes, CRC32 `941D4D47` |
| Stage end | `8CED55A8` (99d6c6eb6b93: `8CED5228`; +0x380) |
| Report | still TEST 105 |
| Line at launch | `CD MUSIC PORTS: <product>` for the seven programs only |

## The stage's room (spec section 7)

| | stage.bin | Growth | Stage end | Growth |
|---|---:|---:|---|---:|
| 99d6c6eb6b93 (`ports-ctl`) | 355,884 | | `8CED5228` | |
| After A (`ports-a`) | 356,500 | +616 | `8CED5488` | +608 |
| After B (`ports-new`) | 356,796 | +912 | `8CED55A8` | +896 |

The spec estimated about 0.75 KiB after A and 1.1 KiB after B. The stop
rule (more than 2 KiB) was not reached. The stage's memory ends 174,680
bytes below `8CF00000`. The identify is inlined into the stage main
(+240 bytes); the handoff grows by one test and one apply (+24 bytes),
which share the TV, memory-fit and low-keep lists' one outlined apply.
The worker does not change: its image and fix-up table are the same bytes
with the switch on and off at one label, so its 4,612 free bytes stay.
Details in `room.txt`.

## Each check and its result

| Spec | File | Command | Result |
|---|---|---|---|
| 6.1 | `host-test.txt` | `make test-game-port-split`; `python3 -I tests/test_game_port_split.py` with the fourteen files | PASS both. The table and its meaning (7 rows, 30 edits); every row synthetic; each of the seven originals: its SHA-256 and CRC-32 are the row's, it matches its own row only, `expected` true, `apply` changes exactly the listed halfwords, the call reads `D2xx E53E E602 420B E400`; Bangai-O (US) with its VGA profile (7 VGA edits, 6 port-split edits), both orders give the same bytes, synthetic and original |
| 6.2 | `switch-off.txt` | `switch_off.sh 9f1c5887 948759b9 87b0cf7e fbdac344`: the baseline's recipe at `99d6c6eb6b93` in a clean worktree of each | All four give `81a6e354…444ee1fd`, the accepted bytes, with the same `toy-suite-config` |
| 6.2 | `readers.txt` | `SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh 9f1c5887 fbdac344 ports` | BEFORE = AFTER for all four readers (control `2169b7ca8619` = its packaged bytes, installed dual `f8807cb16561`, Test 84's dual `4abc63b0cc58`, physical root). 24 CE recipes, 0 differ. Worktrees clean |
| 6.2 | `parts-in-module.txt` | `parts_in_module.py NEW.kui 99d6c6eb6b93 87b0cf7e4123` with `build/ports-offB`'s parts (the baseline recipe at `87b0cf7e`) | resident-sci (4 copies), resident-legacy and the worker's image: the label only. The worker's fix-up table: 0x24-0x48 only, its hash words (the image's label), as in every round. VMU profile, auxiliary image and its table: identical. `worker.bin` is not in this reader |
| 6.2 | `parts-same-label.txt` | `cmp` of each part, `build/ports-ctl` against `build/ports-new` (one label) | Same bytes: both low readers, VMU profile, worker image and table, auxiliary image and table. Different: `stage.bin`, and the module only in the stage and in its header's length, CRC and stage-length words |
| 6.3 | `standing.txt` | `python3 tests/test_stage_port_split.py --build build/ports-new` (new) | PASS: `TOY_PORT_SPLIT=1`; 7 profiles, 30 edits, section 3's values, no proof fields; both line texts; main order CRC < clear < VGA < TV < memory fit < low keep < port split; the handoff's five tests and 5 applies, the port-split one with the boot CRC, `exec_bytes` and `8C010000`; only the main and the handoff use the profile; the stage once in the module; stage end `8CED55A8` |
| 6.3 | `standing.txt` | `test_stage_memory_fit.py`, `test_stage_low_keep.py`, `test_stage_tv60.py`, `--build build/ports-new` (each counts one more apply, commit C) | memory fit and low keep PASS (5 applies). tv60: the known false failure "stage main does not read PDTRA" (`tv60-check.txt`); its apply count, checked before that, passed |
| 6.4 | `gui-lines.txt` | `python3 tools/check_gui_lines.py --installed-has 7b22fd20` | PASS: installed K-UI `70cec325e38a` contains `7b22fd2000a9` |
| 6.4 | `kui-admission.log` | `make test-games-native-cdda-route CDDA_READER_MODULE=…/retail-native-cdda-87b0cf7e4123.kui` in a clean K-UI worktree at `70cec325e38a` | PASS (122 cases), module `87b0cf7e4123`, rc=0 |
| 6.4 | `runtime-package-verify.txt` | `python3 tools/runtime_package.py verify retail-native-cdda-87b0cf7e4123.kui` | build `87b0cf7e4123`, crc32 `941d4d47`, rc=0 |
| 6.4 | `vga-new.txt` | `python3 tools/check_native_test_vga.py build/ports-new` | PASS |
| 6.4 | `game-lists.txt` | `make test-game-vga`, `test-game-tv60`, `test-game-low-keep` (and `test-game-port-split`) | All PASS (VGA: 64 profiles) |
| 6.4 | `placement.txt` | round 3's harness (`bd_gates3.c -DBD_UNALIGNED=1`, built as `g3_prod`) through `run_all.py` on the 426 programs at `8ced5228` and `8ced55a8`, then `same.py` | Identical. Both runs are byte-identical to the MagForce round's `8ced5228` run (`11c5a0c2…701d`) |
| 6.4 | `standing.txt` | `tests/test_stage_distribution.py` (after D); `stack_depth.py build/ports-new` | PASS (7 tests); `stack_depth.py`'s whole output is identical to `build/ports-ctl`'s and to room round 2's |
| 6.4 | `hook-putback-test.txt` | `python3 tests/test_stage_hook_putback.py --build build/ports-new` | PASS, rc=0 |
| 6.4 | `linked-check-make.log` | `make … TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 BUILD=build/ports-new toy-wire-linked-check` (`linked.sh`) | `test_toy_cdda_share_linked.py` and its self-test pass (24 readings refused); then the known failure at `test_toy_cdda_page_relocate.c:135` with room round 2's text. The Makefile line is 1392 (was 1378): the switch's 14 lines. The module's bytes did not change |
| 6.4 | `linked-check-after-relocate.log` | The target's remaining steps by hand (`linked.sh`) | Identical to room round 2's log apart from the build directory and the stage end: all pass, except `test_toy_route_rebind_linked.py` with its built-in sizes (30,688 and 8CED4FC8); given `30656 2688 8ced55a8` it passes |
| 6.4 | `toy-test-switches.txt` | `make test-toy-test-switches` in clean worktrees at `9f1c5887` and `fbdac344` | Fails at both, naming the same six files (the known failure) |

## Known failures: which showed

All are in the spec's list (6.4) and the room round 2 record, with their
recorded text:
- `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`;
- `test_toy_route_rebind_linked.py` with its built-in sizes;
- `make test-toy-test-switches`, the same six files before and after;
- `tests/test_stage_tv60.py`, "stage main does not read PDTRA", on the new
  build only. `tv60-check.txt` (with `pctra_diag.py`) shows it is the
  recorded false failure of `cdda-bd-round/tv60-check.txt`: the stage
  main's literal word `8CE3DB34` (the address of
  `_kui_game_memory_fit_profiles`, moved there by the three Bangai-O rows)
  decodes as `mov.l @(0x34*4+4,pc),r11` aimed at the real `mov.l @r1+,r0`
  after the second PCTRA load, so the test's `pool()` filter drops that
  instruction and the PDTRA read after it. The PDTRA read is there; the
  instructions after both PCTRA loads are the same in the control, A and
  B. The test passes on A's build and on the control. The test is
  unchanged. Here the stage main does differ from the control (the
  port-split identify is inlined into it), so the comparison the MagForce
  spec asks for ("the control's apart from addresses") cannot hold; the
  instruction-level reading above takes its place.
- `test_stage_low_keep.py`'s position-dependent false failure did not show.

Nothing else failed.

## Not run, and why

- **Console:** nothing.
- **The independent read (6.5):** not here; a separate agent does it.
- **The delivery record, the ZIP and its README:** not here (commit E's
  second half, after the independent read).
- **The six start-up-fix readers of `tools/build_startup_fixes.py`**: not
  rebuilt. The spec (4.3) names 6.2's `readers.sh` as the check that the
  copied `native_game_vga_stage.inc` compiles to nothing with the switch
  at 0, but `readers.sh` does not build those six. It does build the two
  dual readers, whose VGA stage (`KUI_VMU_NATIVE_BACKGROUND`) includes the
  same file, and the switch-off CD music reader: all the same bytes. The
  six were not asked for and were not run.
- **The CONTROL reader's admission** (`99d6c6eb6b93`) by K-UI
  `70cec325e38a`: not rerun; room round 2 recorded it with the same K-UI
  and the same file.
- **Round 3's `g3_c9_on` binary** was not in this session's scratch; the
  harness was rebuilt from today's production sources as `g3_prod`. Its
  `8ced5228` output equals the stored `g3_c9_on` output's hash.
- **No mutation testing.** (`make test-game-tv60` runs its own standing
  mutants, as it always does.)

## Extra runs and deviations

- **A provisional build** before commit A, the recipe with the switch at
  `99d6c6eb6b93`'s label (`build/ports-provA`, not delivered), and the
  switch-off build of the uncommitted tree (`build/ports-offA`:
  `81a6e354…`), to meet the stop rule before committing.
- **The three tests commit C changed, on the switch-off control**
  (`standing.txt`, last part): all pass with 4 applies, so the change
  counts the port-split apply only where it is linked.
- **`parts-same-label.txt`**: a same-label `cmp` of the parts and the
  module outside the stage, as room round 2's `parts.txt` did, to back
  6.2's "anything else is a finding".
- **The host test's `.py` takes no paths or fourteen;** at commit A it took
  eight (the four rows then).
- **The linked test also follows the shared apply** to the VGA apply that
  writes at `8C010000`: GCC outlines one checked apply for the TV,
  memory-fit, low-keep and port-split lists (named
  `_kui_game_tv60_apply.constprop.0.isra.0`) and the program's address is
  a propagated constant, not an argument.
- No existing test file was changed except the three counts of commit C.

## Scripts here

| File | What it is |
|---|---|
| `build.sh` | The recipe: `build.sh BUILD_DIR LABEL [TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1]`; `REPO=` for a worktree |
| `switch_off.sh` | 6.2's switch-off builds in clean worktrees of the given commits |
| `linked.sh` | `toy-wire-linked-check` on a build, then its remaining steps by hand |
| `pctra_diag.py` | The PCTRA/PDTRA reading behind `test_stage_tv60.py`'s false failure |
