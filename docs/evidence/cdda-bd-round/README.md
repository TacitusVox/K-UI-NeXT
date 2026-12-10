<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: round 3, groups B and D (build, 9 December 2026, CST)

The spec: [docs/cdda-groups-b-d-after-e1-study.md](../../cdda-groups-b-d-after-e1-study.md),
"The spec: the next widening round (roadmap round 3)". The study's evidence:
[../cdda-groups-b-d-after-e1/](../cdda-groups-b-d-after-e1/). Host and linked checks only: nothing
here was run on a console. No program bytes, disassembly or module bytes are kept here.

The owner's decisions: rules g (without family 8's closure), h, i, census data words, D3 and D4; not j.
Baseline: the reader sources at `c09ef9b1` (the card's CD music reader `116aa23527c4`, the low-keep build,
`43bc1b89…`) and K-UI `2ef39f4e2f3c`.

## Commits

| # | Commit | Change |
|---|---|---|
| 1 | `5508a5d2` | Families 18, 19, 20: shape rows, `RULE_LAST` 20; the reader publishes bits 6 to 8 |
| 2 | `c129192a` | The stage pre-arms the restart entry of families 19 (`entries[2]`) and 20 (`entries[3]`) |
| 3 | `9525c784` | Rule g, family 18; K-UI bit 0x40 |
| 4 | `d6e0a120` | Rule h, family 19; bit 0x80 |
| 5 | `7b22fd20` | Rule i, family 20; bit 0x100 |
| 6 | `46facb80` | Census data words |
| 7 | `ab6bb1e9` | The binding takes raw buffers of any alignment; the reader publishes bit 30 (`0xC00001FF`) |
| 8 | `06a55c02` | Layout rule D3 (rule 3) |
| 9 | `2169b7ca` | Layout rule D4 (rule 4) |
| 10 | `1ea24df1` | The reader-inputs record (`f2d44452…`) |

## Built

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| CD music reader (`retail-toy-test-105.kui`, low-keep recipe at the last code commit) | `2169b7ca8619` | 363,500 | `a53928f78c318180afb0e0f546433140217465f7c7aa0620e9464c938b35b8da` | `A1C08D08` |
| K-UI `boot.kui` = `runtime.kui` (`1ea24df1`) | `1ea24df141e9` | 3,865,720 | `27152435197c28ca1a1381a07a96c26d22523f8464ea0b5a2d8e3297b7bad7a1` | `7A9B4F30` |

Recipe of the reader, from the repository root of a clean checkout of `2169b7ca`:

    SW="$(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt)"
    make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 \
      TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 \
      TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 \
      TOY_LOW_KEEP=1 BUILD_ID=2169b7ca8619 BUILD=build/new build/new/retail-toy-test-105.kui

Both files are kept here as `retail-native-cdda-2169b7ca8619.kui` and `kui-runtime-1ea24df141e9.kui`.

K-UI: `bash tools/build_distribution_gui.sh --candidate`, then
`python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 1ea24df141e9`
(docs/gui-lines.md, Building the owner's K-UI). Packaged afterwards by `package.py` (README from
`README.template.txt`; `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt`), and recorded
`installed` in `docs/gui-lines.json`: [docs/cdda-bd-round.md](../../cdda-bd-round.md). The one failing test,
`tests/test_stage_tv60.py`, is read in `tv60-check.txt`: its literal filter, not the reader, fails.

## Files

| File | What it is |
|---|---|
| `build.sh`, `build-output.txt` | The readers in clean worktrees B (`c09ef9b1`) and U (`2169b7ca`) and their checks (E1's method) |
| `extra-output.txt` | The two restart-test steps run again with the right negative control, and the six start-up-fix readers built at `116aa23527c4` for the byte comparison |
| `gui.sh`, `gui-output.txt` | K-UI at `1ea24df1` and its checks; K-UI `2ef39f4e2f3c` rebuilt for the object comparison |
| `xrl.c` | K-UI's own capability functions on the packaged reader |
| `records.py`, `records.txt`, `shape_records.c`, `outputs/commit1-records.txt` | Commit 1's host check over the study's 16 records of families 18 to 20 |
| `bd_gates3.c` | The study's `bd_gates2.c` with D3's flag (`-DBD_UNALIGNED=1`) |
| `compare.sh`, `same.py`, `mapped.py`, `outputs/compare.txt` | The production record path over the owner's 426 programs at each K-UI commit, against production and the study's runs |

## Results

**The 426 programs** (`outputs/compare.txt`) [count]. Each K-UI commit, with its own bit or flag off,
gives the baseline field for field; with it on, the study's prototype run field for field, but for two
expected differences: 432's `data_words` (the prototype counted census data words; production keeps no
count, so its record is a data-word proof record, `proof` true) and the programs that need rule j's bit,
which round 3 does not build (Rush 2049 E, UEFA Dream Soccer). The round's set (K-UI bits 0x1ff, D3's
flag) over production: 20 admitted (12 with 4+ tracks), Virtual-On (J) B to C, Max Steel D to B,
14 gate-only rows, exactly the study's "the spec's set". The stage end of the new reader (8CED4FA8)
places every program as 8CED4D28 does.

**Commit 1** (`outputs/commit1-records.txt`): the shape check takes the study's 16 records of families
18 to 20 and refuses their mutations (521 checks); the headers without commit 1 refuse all 16.

**Other readers** (`build-output.txt`, `extra-output.txt`): the installed dual (f8807cb16561), Test 84 dual
(4abc63b0cc58) and the physical root are the same bytes in B and U; the 24 CE recipes are unchanged; the
six start-up-fix readers built at `116aa23527c4` are the delivered bytes, and built from U they differ
only in the build label (bytes 0x28 to 0x3F). The control recipe in B gives the delivered `43bc1b89…`.

**The new reader**: against B's control, only the expected objects differ (the shape table, the pre-arm,
the binding, the capability word, the label strings). Worker: data stays at `AC10CA60`, read-only data
0xAB4 to 0xAB8; stage end 8CED4E88 to 8CED4FA8; `stack_depth.py` passes (1,608 bytes). KUIXRL01 word
`0xC00001FF`; K-UI's functions allow 0x1FF, 2.01 and D3/D4 for the combined reader only (`xrl`). VGA:
`check_native_test_vga.py` and `make test-game-vga` pass; putback, memory-fit, low-keep, the start-up
admission, the route test with the actual module bytes, the heap restart (12, with the no-2.01 control),
start (4) and routine (10) tests, the driver restart, the heap tests, placement, pre-arm, the exit-rules
runner, the launch check and hints, and `test_stage_distribution` pass.

**One linked check fails, falsely**: `tests/test_stage_tv60.py` on the new build says "stage main does
not read PDTRA". `retail_stage.o` is byte-identical between B and U; stage main differs only in link
addresses. The test drops every address that a pc-relative load in the function names, as a literal
word. In the new build one literal word, an in-stage address moved by the pre-arm's 0x120 bytes
(`0x8ce3d524`), decodes as `mov.l @(0x90,pc),r5`, whose target is exactly the PDTRA `mov.w @r1,r2`; the
test then drops that instruction. Its next three instructions read `mov.l @r1+,r0; mov.w @r1,r2` in both
builds. The test is unchanged here; fixing its literal heuristic is a separate change.

**Corrections to `build-output.txt`**: that run passed build/control (U's tree at the old label, which has
the round's sources) as two negative controls. `restart-test-*` needs a reader without TOY_HEAP_V201 and
`xrl --control` needs the delivered low-keep reader; `extra-output.txt` has both run again correctly
(`build.sh` now has them), and both pass.

**The K-UI** (`gui-output.txt`): `check_gui_lines.py` passes (both lines contained); the reader-inputs
record matches; the package verifies; K-UI's games object is built with
`KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1` and holds the D3/D4 key and line texts; `--verify-gui` passes
(production admission over the staged software); the exit-rules runner passes in that tree; the route
test passes with the synthetic module and with the new reader's actual bytes (94 cases). K-UI
`2ef39f4e2f3c` rebuilt gives its delivered `2537a045…`; against it 263 objects are identical and 7 differ:
the round's four core objects and `games_retail.o`, and two objects whose only differences are the build
label's strings and the code that addresses them (`main-runtime.o`, `games_library.o`).

**Not measured**: no console run. D4's second initializer call with the reader bound was not read
(the spec's open question). Family 20's stage and worker paths were not run on the host with a real
record beyond the pre-arm and shape tests.
