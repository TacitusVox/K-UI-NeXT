# TMU2 reset, round 1: build evidence

Build evidence for commit `5e4a7842` ("CD music reader: TMU2's reload and
count set back before bootstrap 2"), from the checks in sections 4.2 to 4.4
of [`docs/cdda-tmu2-reset-spec.md`](../../cdda-tmu2-reset-spec.md). Made
11 December 2026, 23:30 CST (America/Chicago). This is host and linked
evidence only. Nothing here was run on a console. It holds no delivery
record and no ZIP.

## Inputs

- **Base:** `4cb9553b3834`, the CD music reader of the MagForce stack
  round ([its README](../cdda-magforce-stack-round-1/README.md)).
- **Main:** `2a1679b4`, already merged into the branch. It had not moved
  when checked again before commit 1.
- **The recipe:** 4cb9553b3834's plus `TOY_TMU2_RESET=1`:

      make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
        TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
        TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
        TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
        TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 BUILD_ID=5e4a7842d3c6 BUILD=build/tmu2-new \
        build/tmu2-new/retail-toy-test-105.kui

  The switch-off builds use the same command without `TOY_TMU2_RESET=1`
  and with `BUILD_ID=4cb9553b3834`.

## The new reader

`retail-native-cdda-5e4a7842d3c6.kui` is a copy of
`build/tmu2-new/retail-toy-test-105.kui`.

| | |
|---|---|
| Build | `5e4a7842d3c6` |
| Bytes | 364,140 |
| SHA-256 | `75f02bbcea9395e1fc3e6707a7fa278deea3d80619d85dbb21a7aec84f2a9650` |
| Payload | 364,076 bytes, CRC32 `38c335e8` |
| Stage end | `8CED5228` (4cb9553b3834: `8CED5228`; unchanged) |

The new code is four instructions and one literal word in
`_kui_retail_stage_main` (8CE06E04 to 8CE06E0B): `mov.l` of FFD80020 into
r2, `mov #-1,r1`, `mov.l r1,@r2` (TCOR2), `mov.l r1,@(4,r2)` (TCNT2), then
the call to `_kui_retail_bootstrap_enter`. The function grew from 7,160 to
7,172 bytes. `.text` and `.rodata` keep their sizes, stage.bin stays
355,884 bytes, and the stage's end does not move.

## Each check and its result

| File | Command | Result |
|---|---|---|
| `tmu2-reset-test.txt` | `python3 tests/test_stage_tmu2_reset.py --build build/tmu2-new --off OFF` (new test, 4.2; OFF is the switch-off build after commit 1) | 6 PASS lines, rc=0. See "The new test" below |
| `switch-off.txt` | The recipe without the switch, at `f9d86500` (clean worktree) and at `5e4a7842` | Both give `6b6f3400…3770182f`, 4cb9553b3834's bytes. The switch-off `toy-suite-config` is the same file |
| `readers.txt` | `SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh f9d86500 5e4a7842 tmu2` | BEFORE = AFTER for all four readers (control `2169b7ca8619`, installed dual `f8807cb16561`, Test 84's dual `4abc63b0cc58`, physical root). 24 CE recipes, 0 differ. Worktrees clean |
| `parts-in-module.txt` | `python3 docs/evidence/cdda-sci-route-rebind-2026-12-11/parts_in_module.py NEW.kui 4cb9553b3834 5e4a7842d3c6 build/magforce-new/{resident-sci.bin,resident-legacy.bin,native-worker.bin,native-worker.reloc,native-ra-aux.bin,native-ra-aux.reloc}` | resident-sci (4 copies), resident-legacy and the worker's image differ in the label only. The worker's record differs in 0x24-0x48 only, its hash words. The auxiliary's image and record are identical. The stage differs, by design: see the file's last lines |
| `gui-lines.txt` | `python3 tools/check_gui_lines.py --installed-has 7b22fd20` | PASS: installed K-UI `70cec325e38a` contains `7b22fd2000a9` |
| `kui-admission.log` | `make test-games-native-cdda-route CDDA_READER_MODULE=…/retail-native-cdda-5e4a7842d3c6.kui`, run in a K-UI worktree at `70cec325e38a` | PASS (122 cases), module `5e4a7842d3c6`, rc=0 |
| `runtime-package-verify.txt` | `python3 tools/runtime_package.py verify retail-native-cdda-5e4a7842d3c6.kui` | build `5e4a7842d3c6`, crc32 `38c335e8`, rc=0 |
| `vga-new.txt` | `python3 tools/check_native_test_vga.py build/tmu2-new` | PASS |
| `test-game-vga.log` | `make test-game-vga` | PASS (64 profiles) |
| `standing.txt` | `tests/test_stage_tv60.py`, `test_stage_memory_fit.py`, `test_stage_low_keep.py` (each `--build build/tmu2-new`), `tests/test_stage_distribution.py` (after commit 2), `docs/evidence/cdda-unreal-round-2/stack_depth.py build/tmu2-new` | All pass, each at stage end 8CED5228. The full `stack_depth.py` output is identical to 4cb9553b3834's build's |
| `linked-check-make.log` | `make … BUILD=build/tmu2-new toy-wire-linked-check` (the recipe above) | The known failure with the same text, at `tests/test_toy_cdda_page_relocate.c:135`. The Makefile line in make's message is 1362 (was 1352), because of the switch's added lines. The module's bytes did not change |
| `linked-check-after-relocate.log` | The target's remaining steps by hand, as the earlier rounds ran them | All pass, except `test_toy_route_rebind_linked.py` with its built-in sizes. That one fails on 30,688 and 8CED4FC8, as before. Given 30656 2688 8ced5228 it passes |

## The new test

`tests/test_stage_tmu2_reset.py` follows 4.2 and the way
`tests/test_stage_low_check.py` finds calls in main. Its result on this
build:

- **The order.** The one call to `_kui_retail_bootstrap_enter` (in
  `_kui_retail_stage_main`, at 8CE06E0E) has, before it, a 32-bit store of
  FFFFFFFF to FFD80020 (8CE06E08) and then one to FFD80024 (8CE06E0A). No
  call lies between them. Store addresses and values are followed through
  PC-relative loads, `mov #imm`, register copies and displacements.
- **The new literals.** FFD80020 is one literal word, at 8CE06F48, the one
  the stores' base register is loaded from. FFD80024 is no word at all: the
  compiler reaches it as `@(4,r2)`. Neither is in OFF's stage.
- **The other timer literals:** FFD80004, FFD8001C and FFD80028, once each
  in both builds.
- **TCR2.** No store in either build touches FFD80028-FFD80029.

Two points where the stage's bytes differ from what the spec's 4.2 says
of them. The test was written for what the spec asks, as follows:

- **What "the stage" covers.** stage.bin carries other parts' images: the
  SD profile, the worker, the auxiliary and the low readers, with their
  records. The auxiliary's image holds FFD80020 (and FFD80028) in a table,
  in both builds, identical (`parts-in-module.txt`). So "not in OFF's stage
  at all" is checked on the stage's own bytes, outside those images. The
  images' timer words are checked to be the same in NEW and OFF.
- **What the other timer literals are.** The spec expected the card
  reader's TSTR and TMU1 registers. The card reader is not in the stage's
  own code. The three words are the constants of the timer-dispatch match
  in `src/core/vmu_native_layout.c` (`timers`, TSTR, TCR1 and TCR2 compared
  against a game's literals). They are compared, not stored to. The set is
  the same in NEW and OFF, which is what 4.2 asks.

The test reads stores in the stage's own code (.entry, .text,
.trampoline), not in the images it carries; those are compared byte for
byte by `parts-in-module.txt`.

## Known false failures: which showed

- **Showed, with the recorded text:**
  - `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`;
  - `test_toy_route_rebind_linked.py` with its built-in sizes.
- **Did not show:** `tests/test_stage_tv60.py` and
  `tests/test_stage_low_keep.py` both pass. The disassembly comparison of
  `_kui_retail_stage_main` that the MagForce spec's 4.5 asks for when one
  of them shows was therefore not needed, and was not made.
- **Not run:** `test_toy_wire_report.c:423` and the report tool's slot
  rows. They are host tests of code this change does not touch, and 4.5's
  standing list does not name them.

## Not run, and why

- **Placement of the 426 programs.** The spec asks for round 3's placement
  at the old and the new stage end. The end did not move (8CED5228 in
  both), and the harness's only stage input is that end, so both runs
  would have the same inputs. 4cb9553b3834's round already placed the 426
  programs at 8CED5228 (`../cdda-magforce-stack-round-1/placement.txt`).
  The round-3 harness binary is also no longer in scratch. Not rebuilt or
  rerun.
- **`tests/test_stage_hook_putback.py` and `tests/test_native_top_stack.py`:**
  not run. Both carry mutation cases. This change does not touch the
  put-back or the top stack.
- **No allocator run** (spec 4.4).
- **The linked check's self-test.** `toy-wire-linked-check` contains
  `test_toy_cdda_card_linked.py --self-test`, which refuses 19 altered
  readings. It ran as one of the target's steps, as in the earlier rounds.

## Extra runs and deviations

- **A provisional build.** Before commit 1, one build of the same recipe
  with `BUILD_ID=aaaaaaaaaaaa` in scratch (not delivered) was used to read
  the disassembly and to run the new test while writing it.
- No existing test file was changed.

## Not measured

- No console run.
- No mutation tests.
- No independent read of commit 1 here.
