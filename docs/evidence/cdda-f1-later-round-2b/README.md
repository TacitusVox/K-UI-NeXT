<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1 later kinds round 2b, the DIRECT32 heap restart (the build)

The build checks of
[cdda-f1-later-round-2b-spec.md](../../cdda-f1-later-round-2b-spec.md)
(section 0, amended for fix A1's base, first;
[the amendment](../cdda-f1-later-round-2b-amend/README.md)), 14 December
2026 (CST). Delivery record:
[cdda-f1-later-round-2b-delivery.md](../../cdda-f1-later-round-2b-delivery.md).
Nothing here was run on a console. The independent read was not run
here (the brief leaves it to a separate session).

No game bytes are kept here. The owner's programs were read in place by
compiled tools and `python3 -I` scripts kept outside their folder. The
model's dumps and K-UI's record files stayed in scratch folders. The
outputs hold ids, results, record digests, addresses, log lines and
module hashes only; scratch and corpus paths are written `<scratch>`
and `<corpus>`.

## The base and the conditions (spec section 0, amended)

- The base pair is K-UI `24e67e824a4c` with fix A1's reader
  `75805fbde542`. The branch was cut at `5071166a`; remote Main
  `12bda8fa` was merged first (`92923eef`). The merge's one conflict,
  `config/distribution.json`'s reader-inputs digest, was resolved with
  `--print-reader-inputs` on the merge (`dd7f3196…4cdd`).
- `tools/check_gui_lines.py` passed on the merge before commit 1. **At
  the K-UI's commit `fdec3387` it fails**
  (`outputs/gui/check-gui-lines.log`): during the build this thread's
  line took fix S1's code (`84b6a23b` the reader's zero-tail check,
  `7da1cf88` its reader-inputs record, and the merges `01d86798`,
  `78a4d0ba` and the docs commit `98cae0f3`). The brief builds this
  round from A1's base on its own, without S1, so S1 was not merged.
  S1 changes the reader's stage, its tests and a tool; none of its
  commits changes K-UI's sources.
- Check 1 (`outputs/check1-builds.txt`): at `92923eef` the reader with
  the switch off rebuilds A1's bytes (`b284a4a3…43dd`). K-UI cannot
  rebuild `24e67e824a4c`'s bytes (Main changes its code), so the K-UI
  half reads the merge's own K-UI, build `92923eefe2c9`, 3,906,204 bytes,
  SHA-256 `d85f175a…54700`: `.text` to `8C21E1E0`, `.init` at
  `8C220000`, three LOAD segments. The merge already crosses
  `8C21E000`; this round keeps that layout.

## Step 0 (`step0/`, `outputs/step0.txt`)

The amendment's `step0.sh` at the build's real stage end `8CED8588`
(measured on the final reader: `outputs/check9-room.txt`), before
commit 1, with `lock_r2b_amend.sh`:
1. K-UI's proofs: equal to the study's `heapcheck.txt` and
   `exitcheck.txt`.
2. The stage at `8CED8588`: 3 of 3 replay, release head, coherence,
   placement and the stack rule.
3. The lock check: 3 PASS; every model and lock output equal to the
   study's. The census guard: no normalizer store.

## The commits

| Commit | What | Kind |
|---|---|---|
| `92923eef` | merge of remote Main `12bda8fa` (the reader-inputs conflict resolved by `--print-reader-inputs`) | merge |
| `18320d3c` | the reader's side, under `KUI_NATIVE_HEAP_RESTART_DIRECT` (recipe flag `TOY_HEAP_DIRECT`): the DIRECT32 path in the handler behind the block's `bytes_cell` word, the 48-byte block (`bytes_cell` +40, `pr3` +44), the stage's bind of a DIRECT32 record, the Roadsters direct-row proof (0x5D), 169 as the fourth call row (0x5C), step 2's family check (AT 0x15), step 3a's PR for a DIRECT32 record, the report row `CD HR N`, bit 22 and the entry's `0xFFC003FF`, the `#error` over round 3's six word switches; host tests (`tests/test_native_heap_direct.py`, the block's tests) and the runner's `direct` state | source |
| `9d30e915` | K-UI's side: 169's reviewed row, the three DIRECT32 restart rows, Roadsters' routine proof (`kui_vmu_native_heap_restart_routine`), the launch check with the withdraw value `KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED` (1 on `games_retail.o` only), the two log lines; host tests | source |
| `fdec3387` | the reader-inputs record (`config/distribution.json`, `18dd267f…7d4c1`) | record |

The reader takes its label from its last source commit: `9d30e9155a1e`,
built in a clean worktree at `9d30e915` and rebuilt to the same bytes
from `fdec3387` (`outputs/gui/gui.txt`).

### Departures from the spec

- **The bit's define** (`KUI_NATIVE_EXIT_RULE_HEAP_RESTART_DIRECT`, bit
  22) is in commit 1, beside the reader that publishes it; commit 2 adds
  K-UI's withdraw value and helper to the same header.
- **Check 2's comparison** removes all whitespace before comparing the
  preprocessed sources: `vmu_native_resolution_cache.c` differed from the
  base only in where a `:` broke its line.
- **The exit-rule builder's test** (`tests/test_vmu_native_exit_rule_builder.c`)
  got a stub of K-UI's routine proof under the switch, and its cases;
  without it the `direct` state did not link.
- **Proof cases.** The spec's "the row's load is not at routine+26" case
  runs on a harness built with the PAL row's load address moved (the
  harness's `HARNESS_DIRECT_LOAD_MOVED`), since the image cannot move it.
  The "another pool" case moves both of the routine's cell literals,
  because the start-up call's pool moves with the cell.
- **UT US is not supplied** to the heap tests: the corpus file is not the
  row's image (as in round 2); its ten cases skip and say so. With it
  supplied, the PAL cases pass and the US cases refuse
  (`outputs/check3-heap-commit1-with-ut-us-file.txt`).
- **The bind zeroes `count` and `armed`** along with the words it writes,
  as the TAIL32 bind does; check 10 reads them as the bind's reset, and
  the worker as their only other writer.

## The checks

| Check | Result | Output |
|---|---|---|
| 1 base pair | PASS (above) | `check1-builds.txt` |
| 2 switch off | PASS: A1's bytes at commits 1 and 2; at commit 2 the six preprocessed compile lines equal to the base's | `check2-commit1.txt`, `check2-commit2.txt` |
| 3 host tests | PASS at commits 1 and 2: `run_native_exit_rules.sh` in all 14 states (the `direct` state new); the heap tests direct 7, call 5, start 4, routine 10, restart 12 (10 skipped: UT US, the V201 control build); `tests/test_games_native_witness.py` (rerun at commit 3) passes the round's new statements and then fails at line 308's `layout.count(...)` statement: the known statement A1's record names, in a part of the test this round does not touch | `check3-*` |
| 4 the 426 | PASS: new K-UI with the new reader: exactly 1018, 1019 and 169 UNSUPPORTED → READY, stored, records equal to the prototype's (`8aed6e06…`, `4a8c7aa6…`, `d0398620…`); READY 195 → 198. Base K-UI with the new reader: no row changes. New K-UI with A1's reader, or with the withdraw value 0: 195, the three with the new refusal line. The base rows equal A1's byte for byte | `check4-*` |
| 4 production admission | PASS: the packaged CD music reader on its route and `be05b52800ec` on the CART title route, 140 cases | `gui/route-packaged.log` |
| 5 other modules | PASS: the installed CD music reader `2169b7ca8619`, the installed and Test 84 duals and the physical root equal between `92923eef` and `fdec3387`; 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt equals `be05b52800ec`'s bytes | `check5-readers.txt` |
| 6 the stage | PASS: `stage_r2.sh` for the three at `8CED8588` with their stacks (equal to step 0's); the 198 READY records give the same answers at `8CED8188` and `8CED8588` | `stage-r2b.txt`, `check6-*` |
| 7 VGA | PASS: `check_native_test_vga.py` on the reader (handoff, catalog, packaged boot stage); `make test-game-vga` | `gui/game-vga.log` |
| 8 the handler, linked | PASS: the base's handler with two insertions, the test and the DIRECT32 path; its `jsr` returns at `kui_native_heap_restart_direct_return`; the block 48 bytes in `.bss`; the stage's size 48 | `check8-handler-linked.txt` |
| 9 room | PASS, below | `check9-room.txt` |
| 10 one writer | PASS: the bind writes each word once, before arm; `count` and `armed` only by the worker after it; the handler stores nothing; the flag only in the toy suite's recipe and K-UI's objects | `check10-one-writer.txt` |

`gui/new-line.log` reads 1: `grep -c` counts the module's lines, and the
two new log strings sit in one. The package script checks each string.

## Room (check 9)

- Reader over A1's: `stage.bin` 367,976 → 369,016 (+1,040; stop 370,024);
  stage end `8CED8188` → `8CED8588`, 162,424 bytes below `8CF00000`;
  worker 52,992 → 53,056 (+64; stop 53,184); auxiliary 30,656, front page
  2,236 of 4,096, `resident-sci.bin` 15,868 and the low hook 320
  unchanged.
- K-UI over the merge's: code +1,472 (stop 2 KiB; +2,016 over
  `24e67e824a4c`); `.text` ends `8C21E7A0`, 6,240 bytes below
  `8C220000`; `.init` at `8C220000`; the three LOAD segments keep their
  sections and order; read-only and data +372, `runtime.kui` +372.
  Payload 3,906,512 (287,792 under 4 MiB), memory 8,274,276 (114,332
  under 8 MiB). No second step.

## The package

`package.py` (round 3's, with this round's pair and A1's reader as the
control) wrote
`KUI-CD-Music-f1later2b-14DEC2026-2035-CST-fdec3387be2a-9d30e9155a1e.zip`;
copies of its README, INVENTORY and SHA256SUMS are here as `package-*`,
and the delivered modules as `kui-runtime-fdec3387be2a.kui`,
`kui-boot-fdec3387be2a.kui` and `retail-native-cdda-9d30e9155a1e.kui`.
The archive was extracted and checked (`outputs/package-verify.txt`).

## Not run

- `make -k test-shared-game-launch` as a whole; the exit rules ran
  without the `KUI_TEST_V8_*` and `KUI_TEST_LATE_*` originals.
- The heap tests' UT US cases and the V201 control build.
- The independent read; any console run.
