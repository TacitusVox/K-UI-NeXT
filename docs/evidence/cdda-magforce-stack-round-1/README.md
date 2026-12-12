# MagForce stack, round 1: build evidence

Build evidence for commit `4cb9553b` ("CD music reader: the game window for a
stack in the game's own RAM"), from the checks in sections 4.2 to 4.6 of
[`docs/cdda-magforce-stack-spec.md`](../../cdda-magforce-stack-spec.md).
Made 12 December 2026 (America/Chicago). This is host and linked evidence
only. Nothing here was run on a console. It holds no delivery record and no
ZIP.

## Inputs

- **Base:** the accepted CD music reader `f44a296bc308`. Its recipe is
  `e6a7c70c3103`'s plus `TOY_CDDA_WAIT_ALL=1`, and its build is
  `build/wait-all-new`.
- **Main:** `2a1679b4`, already merged into the branch. It had not moved
  when checked again before commit 1.
- **The recipe:**

      make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
        TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
        TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
        TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
        TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 BUILD_ID=4cb9553b3834 BUILD=build/magforce-new \
        build/magforce-new/retail-toy-test-105.kui

  The switch-off builds use the same command without `TOY_GAME_STACK=1`
  and with `BUILD_ID=f44a296bc308`.

## The new reader

`retail-native-cdda-4cb9553b3834.kui` is a copy of
`build/magforce-new/retail-toy-test-105.kui`.

| | |
|---|---|
| Build | `4cb9553b3834` |
| Bytes | 364,140 |
| SHA-256 | `6b6f3400959d5545448f6301bb9bbeb881f175c4f7fb8f179a875d1e3770182f` |
| Payload | 364,076 bytes, CRC32 `ae6c8bf6` |
| Stage end | `8CED5228` (accepted: `8CED4FA8`; +0x280) |

## Each check and its result

| File | Command | Result |
|---|---|---|
| `switch-off.txt` | The recipe without the switch, at `eb4ead62` (clean worktree) and at `4cb9553b` | Both give `dc731955…466d60db`, the accepted bytes |
| `game-stack-test.txt` | `python3 tests/test_native_game_stack.py --build build/magforce-new` (new test; 4.2 host and 4.3 linked) | 15 PASS lines, rc=0 |
| `hook-putback-test.txt` | `python3 tests/test_stage_hook_putback.py --build build/magforce-new` | PASS, rc=0. The block is 76 bytes, the copy is the relay's last call, and the C part's order holds |
| `literal-refs.txt` | `python3 -B docs/evidence/cdda-magforce-stack-2026-12-11/literal_refs.py build/magforce-new build/wait-all-new` | The pair and its two loads (8C0074AC, 8C0074B2) as stored. Free bytes 4 and 12. Both low readers differ from `f44a296bc308`'s in the 11-byte label only |
| `hook-model.txt` | `python3 -B docs/evidence/cdda-magforce-stack-2026-12-11/hook_model.py build/magforce-new` | The same lines as the stored `hook_model.txt` (378 runs, PASS) except the first line: see below |
| `parts-in-module.txt` | `python3 docs/evidence/cdda-sci-route-rebind-2026-12-11/parts_in_module.py NEW.kui f44a296bc308 4cb9553b3834 build/wait-all-new/{resident-sci.bin,resident-legacy.bin,native-worker.bin,native-worker.reloc,native-ra-aux.bin,native-ra-aux.reloc}` | resident-sci (4 copies), resident-legacy and the worker's image differ in the label only. The worker's record differs in 0x24-0x48 only, its hash words, as in the accepted round. The auxiliary's image and record are identical |
| `readers.txt` | `SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh eb4ead62 4cb9553b magforce` | BEFORE = AFTER for all four readers (control `2169b7ca8619`, installed dual `f8807cb16561`, Test 84's dual `4abc63b0cc58`, physical root). 24 CE recipes, 0 differ. Worktrees clean |
| `gui-lines.txt` | `python3 tools/check_gui_lines.py --installed-has 7b22fd20` | PASS: installed K-UI `70cec325e38a` contains `7b22fd2000a9` |
| `kui-admission.log` | `make test-games-native-cdda-route CDDA_READER_MODULE=…/retail-native-cdda-4cb9553b3834.kui`, run in a K-UI worktree at `70cec325e38a` | PASS (122 cases), module `4cb9553b3834`, rc=0 |
| `runtime-package-verify.txt` | `python3 tools/runtime_package.py verify retail-native-cdda-4cb9553b3834.kui` | build `4cb9553b3834`, crc32 `ae6c8bf6`, rc=0 |
| `vga-new.txt` | `python3 tools/check_native_test_vga.py build/magforce-new` | PASS |
| `test-game-vga.log` | `make test-game-vga` | PASS (64 profiles) |
| `placement.txt` | Round 3's harness (`g3_c9_on`, SHA-256 `0ccc6681…6d074295`) through `docs/evidence/cdda-groups-b-d-after-e1/run_all.py` on the 426 programs at `8ced4fa8` and `8ced5228`, then `docs/evidence/cdda-bd-round/same.py` | Identical. The `8ced4fa8` run is byte-identical to the accepted round's `8ced4fa8` run |
| `standing.txt` | `tests/test_stage_hook_putback.py`, `test_stage_tv60.py`, `test_stage_memory_fit.py`, `test_stage_low_keep.py` (each `--build build/magforce-new`), `tests/test_stage_distribution.py`, `docs/evidence/cdda-unreal-round-2/stack_depth.py build/magforce-new` | All pass. The full `stack_depth.py` output is identical to `build/wait-all-new`'s |
| `linked-check-make.log` | `make … BUILD=build/magforce-new toy-wire-linked-check` (the recipe above) | The known failure with the same text, at `tests/test_toy_cdda_page_relocate.c:135`. The Makefile line in make's message is 1352, not 1333, because of the switch's added block. The module's bytes did not change |
| `linked-check-after-relocate.log` | The target's remaining steps by hand, as the accepted round ran them | All pass, except `test_toy_route_rebind_linked.py` with its built-in sizes. That one fails on 30,688 and 8CED4FC8, as in the accepted round. Given 30656 2688 8ced5228 it passes |
| `lease-697.txt`, `lease-697.diff` | 4.6: see below | 9 cases PASS |

## Expected differences

- **`hook-model.txt`, first line:** the installer's stack top is `8CE6B260`
  (stored: `8CE6AFE0`). The stage's BSS moved with the new code.
- **`literal-refs.txt`:**
  - stage.bin names each pair address 4 times (stored: 0). These are the
    cached and uncached literals of the set and unset functions, as
    designed.
  - The put-back run is 720 bytes (was 644). The pool installer is 484
    bytes (was 436).
  - Other stage addresses moved.
- **`hook-putback-test.txt` and `standing.txt`:** the entry, the C part
  and the functions they reach number 18 (accepted round: 14). The C part
  now reaches the game-window functions.

## Known false failures: which showed

- **Showed, with the recorded text:**
  - `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`;
  - `test_toy_route_rebind_linked.py` with its built-in sizes.
- **Did not show:**
  - `tests/test_stage_tv60.py` and `tests/test_stage_low_keep.py` both
    pass at this position of the stage's code.
  - The disassembly comparison of `_kui_retail_stage_main` that the spec
    asks for when one of them shows was therefore not needed, and was not
    made.
- **Not run:** `test_toy_wire_report.c:423` and the report tool's slot
  rows. They are host tests of code this change does not touch, and 4.5's
  standing list does not name them.

## 4.6: MagForce's own allocator on the host

- **Why not the corpus tool:** `tools/prove_vmu_native_bottom_corpus_heap.py`
  selects its owners from a structural-audit manifest and matrix. It was
  not run, because building those for the corpus would not fit the stated
  cost of minutes.
- **The record:**
  - It was built instead with K-UI's production record path: the F-1
    round's `g3_rows`, from `docs/evidence/cdda-f1-round-1/build.sh`, with
    rule bits 1ff at stage end 8ced5228.
  - Its digest is `fed9f8cff65eef20ccab07129f878c42ef37993ca0731a4fd39334a551f58f01`,
    the same as row 697 of `corpus-rows-on.json`.
  - The record and the program stay in scratch.
- **The script:** `lease_697.py` is
  `docs/evidence/cdda-unreal-stack/lease_ut.py` with the changes in
  `lease-697.diff`:
  - the repository path;
  - the game's stack, `8C15BD48`;
  - record kind 1 or 6. MagForce's record is kind 6, the exit-rules record
    for its family 20 exits. Its allocator owner is the same reviewed
    initializer TAIL32 owner (heap family 1, layout 1) that the script
    requires.
- **The run:** `python3 -I -B lease_697.py 1ST_READ.BIN 697.wire build/magforce-new`,
  on the program with SHA-256 `afaae83a…`, in 1.6 seconds.
- **The result:** 9 cases (3 aliases × 3 caller SRs) PASS. For each:
  - the original initializer runs on `8C15BD48`, then the production
    fresh check;
  - the budget step gives NONE (0 of 6 anchors), so there is nothing to
    publish;
  - the lease transaction puts the lease at `0C600020` with the
    placeholder released;
  - 12 allocations equal a lease-free baseline and never touch the lease,
    and they are released;
  - the allocator stress runs (227 operations);
  - an oversized request is refused.
- **What it answers:** the host sees no reason for page 4, 5 or 6 to stop
  MagForce in these steps.
- **Limits:**
  - The initializer runs on the program as loaded, without the start-up
    code's clears before it, as for UT.
  - The structural gate and the strict record verifier are skipped, as in
    `lease_ut.py`.

## Extra runs and deviations

- **Extra runs on a provisional build.** During development I ran
  `tests/test_stage_hook_putback.py --build` once on a provisional build
  (`BUILD_ID=aaaaaaaaaaaa`, not delivered). That run went beyond the spec,
  and it includes that file's eight header mutation cases. I also ran
  `installer_call` from `tests/test_native_top_stack.py` on the same
  build.
- **Which tests ran:**
  - `tests/test_native_top_stack.py` was not run whole. The new test
    imports its functions, as 4.3 says.
  - No existing test file was changed.
- **The linked check's self-test.** `toy-wire-linked-check` contains
  `test_toy_cdda_card_linked.py --self-test`, which refuses 19 altered
  readings. It ran as part of the target's steps, as in the accepted
  round.

## Not measured

- Section 4.7, the independent read of commit 1, was not made here.
- No console run.
- No mutation tests (the owner's word of 8 December).
- How much of its pool MagForce asks for in play (spec 2.8).
