# Evidence: the CD music readers on SCI3, port spec

21 December 2026 (CST). Evidence for [`docs/cdda-sci3-port-spec.md`](../../cdda-sci3-port-spec.md). This
folder is meant to land at `docs/evidence/cdda-sci3-port/`.

Everything here comes from scratch builds and links, `make -n` dry runs, preprocessed sources and the
compiler's own stack reports. Nothing here ran on a host model or on a console. No reader was built for
delivery, and no file of the repository was changed. No game executable, disc data or save is in this
folder.

## The scratch tree

- `scripts/overlay.sh REPO WT` made the scratch tree `WT`: a detached worktree of `2236bae7`, with
  `814d9fb7`'s SCI3 files checked out over it and `088fd7bb`'s top-level `Makefile`. Against `088fd7bb` it
  differs only in documents and in the `retail-physical` line of `config/distribution.json`.
- Its reader-inputs digest is the pin `fced255e…` over 975 inputs (`readers/reader-digest.txt`, from
  `tools/stage_distribution.py`'s own `reader_input_paths()` and `reader_digest()`).
- Compiler: the repository's `.deps/sh-elf` toolchain, linked into the tree as `.deps`.
- Below, `$S` is the scratch folder that held this folder as `$S/evidence`, and `$WT` is `$S/wt`. The
  scratch tree was removed when the spec was finished. Generated files (maps, logs, `.ci`, `.su`, `.err`)
  name `$S` by its absolute path, as written.

## Files

### `readers/`: the 15 accepted CD music readers, rebuilt (spec 1.2, 2.2, 4.1)

| File | How it was made | What it shows |
|---|---|---|
| `readers.txt`, `diff.txt`, `run.log` | `scripts/build15.sh $WT $S/evidence/readers`: each reader by its own recorded recipe (`docs/evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh`, and `docs/evidence/cdda-looney-tunes-l1-build/build_s.sh` for S), compared with `docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt` | all 15 equal their delivered SHA-256 (`diff.txt` is empty) |
| `logs/*.log` | the same run, one make log per reader | each reader's compile and link commands. `std.log` is empty; the standard reader's build log is `../logs/std-build.log` (the same recipe, switches and build ID, run first in the same tree) |
| `reader-digest.txt` | `stage_distribution.reader_input_paths()` and `reader_digest()` in `$WT` | 975 inputs, digest `fced255e…`, and the three SCI3/SCI4 paths among them |
| `room-today.txt` | `scripts/room.py NM DIR…` on the 15 build folders `build/r-std` to `build/r-S` | code and free bytes of the New and Legacy residents, the auxiliary and the worker in all 15 |
| `program-hashes.txt` | SHA-256 (12 digits) of each reader's `resident-sci.bin`, `resident-legacy.bin`, `native-ra-aux.bin`, `native-worker.bin`, `stage.bin` | the auxiliary is identical in 12 of 15 |
| `resident-sci-diff-bytes.txt` | `cmp -l` of each reader's `resident-sci.bin` against the standard one | the New residents differ in 10 to 21 bytes |

### `logs/std-build.log`

The standard reader's full build in `$WT`: `docs/evidence/cdda-stream-ports-round-1/build.sh build/r-std
78b9fec622e6` with E1B, `TOY_EXIT_J=1`, `TOY_R3_ROWS=1`. It ends with the recipe's own VGA check passing.

### `dryrun/`: `make -n -B` of five builds

Made in `$WT` with the repository's toolchain on `PATH`. Nothing was compiled.

| File | Command |
|---|---|
| `std-make-n.txt`, `cart-make-n.txt`, `D-make-n.txt` | `make -n -B -f Makefile.vmu-native-toy-suite SWITCHES BUILD_ID=LABEL BUILD=build/r-R build/r-R/retail-toy-test-105.kui`, with each reader's recorded switches and label (`build_readers.sh`): `78b9fec622e6`, `be05b52800ec`, `1926a68fb9b8` |
| `dual-t84-make-n.txt` | `make -n -B -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui`: Test 84's Background dual reader (`docs/accepted-progress.md` L1438) |
| `standalone-make-n.txt` | `make -n -B -f Makefile.native-standalone-general BUILD=build/sa build/sa/retail-native-standalone.kui`: the stand-alone New reader, build ID the tree's own |

They are the inputs of `sketch_into.py`, `same_object.py`, `resume_cost.py` and `pp.py` below: those scripts
take a program's own compile and link commands from them.

### `pp/`: preprocessed sources (spec 3.1, 3.3, 3.4)

| File | From |
|---|---|
| `cdda-new-*.i`, `cdda-legacy-*.i` | the standard CD music reader's New and Legacy residents: `sci_stream.c`, `sci_sd_bus.c`, `retail_async.c`. In `$WT`: `python3 scripts/pp.py dryrun/std-make-n.txt build/r-std/resident/src/loader/FILE.o OUT` (Legacy: `build/r-std/legacy/…`) |
| `dual-new-*.i`, `dual-legacy-*.i` | the same three files in Test 84's Background dual reader (`dryrun/dual-t84-make-n.txt`, `build/cmp-t84/resident/…` and `legacy/…`). All six differ from the CD music texts; the spec reads the differences in 3.1 and 3.4 |
| `cdda-aux-native_readahead_aux.i` | the standard reader's auxiliary, its compile command from `logs/std-build.log` with `-E` |
| `cdda-worker-vmu_native_passive.i` | the standard reader's worker, the same way |

They show what mode 66 compiles: the old engine's waits, resume and counters, which fields of the stream's
state the auxiliary and the worker touch, and that the auxiliary compiles Test 79's window branch.

### `recipe/`: the switch, shown with `make -n` (spec 5.1)

| File | What it is |
|---|---|
| `Makefile.vmu-native-toy-suite-sci3-test` | the test recipe the spec proposes. Its non-comment lines equal the spec's 5.1 text |
| `Makefile.trap-no-override` | the same without `override` on `RESIDENT_SRC` |
| `Makefile.trap-no-legacy-freeze` | the same without `LEGACY_OBJ := $(LEGACY_OBJ)` |
| `unchecked/` | the two traps without the recipe's two after-checks |
| `make-n/` | `scripts/recipe_check.sh $WT $S/evidence/recipe $S/evidence/recipe/make-n` |

In `make-n/` (all with the standard reader's recorded switches and build ID `78b9fec622e6`):
All runs are `make -n` with `BUILD=build/mk-std`, so every command prints and nothing is compiled.
- `delivered.txt`: the delivered recipe's commands. It equals `../dryrun/std-make-n.txt` with `build/r-std`
  read as `build/mk-std`. `settle.txt`: the same again (0 changed lines, so the
  dry run is stable).
- `test0.*`: the test recipe with `KUI_SCI3=0`: 0 changed lines.
- `test1.*`: with `KUI_SCI3=1`: line 31 compiles `sci3.c` into the New resident's `sci_stream.o` with
  `-DKUI_SCI3=1 -DKUI_SCI3_SLICE=1` and every other flag unchanged; line 47, the New link, drops
  `sci_sd_bus.o` (`token-diff.txt`).
- `trapA.err`, `trapB.err`: make stops on the recipe's after-checks ("the New resident's list still holds
  sci_sd_bus.o"; "the Legacy resident's list lost sci_sd_bus.o").
- `trapA0.*`, `trapB0.*`: the unchecked traps pass. trapA0 keeps `sci_sd_bus.o` in the New link; trapB0 also
  drops it from the Legacy link (line 198).
- `rc.txt`: every exit code and line count. Every other `.err` file is empty: make printed no warning.

### `src/`: the measuring sketch (spec 4.2)

`python3 scripts/make_toy_sketch.py $WT/src/experimental/sci3/sci3.c OUTDIR` wrote both from `sci3.c` at
`814d9fb7` (equal to `088fd7bb`'s). Rerun, it writes both files again byte for byte:
- `sci3-toy-sketch.c`: SCI3's sliced waits on the CD music engine's own fields and call
  (`token_bounded`, `token_budget`, `kui_sci_stream_token_budget`). A size device, not the option's code. Its
  difference from `sci3.c` is `links/sci3-toy-sketch.diff`.
- `sci3-n0.c`: SCI3 as it is plus an empty `kui_sci_stream_token_budget`: the least the New resident needs to
  link. Its `#include` names the `sci3.c` it was given by its full path, here `$WT`'s.

### `links/`: scratch links of the residents (spec 4.2-4.7)

Each link folder holds the link's map and the compiler's call graph and stack report
(`reader.elf.ltrans0.ltrans.ci`, `.su`). The ELF files and objects (85 files) were removed after
measuring; the commands below rebuild them. The `.log` beside each folder shows the commands, each cut at 400
characters.

Made in `$WT` with `scripts/from-sci3-spec/sketch_into.py DRYRUN TARGET SOURCE OUTDIR FLAGS`
(the SCI3 spec's own tool, copied from `814d9fb7:docs/evidence/sci3-spec/`):

| Folder | DRYRUN, TARGET | SOURCE | FLAGS |
|---|---|---|---|
| `std-new-base` | `std`, `build/r-std/resident-sci.elf` | `src/experimental/sci3/sci3.c` | `-DKUI_SCI3=1` |
| `std-new-floor` | the same | `$S/src/sci3-n0.c` | `-DKUI_SCI3=1` |
| `std-new-toyslice` | the same | `$S/src/sci3-toy-sketch.c` | `-DKUI_SCI3=1 -DKUI_SCI3_SLICE=1` |
| `std-legacy-base` | `std`, `build/r-std/resident-legacy.elf` | `src/experimental/sci3/sci3.c` | `-DKUI_SCI3=1` |
| `std-legacy-slice` | the same | the same | `-DKUI_SCI3=1 -DKUI_SCI3_SLICE=1` |
| `cart-new-toyslice`, `D-new-toyslice` | `cart` or `D`, `resident-sci.elf` | the sketch | `-DKUI_SCI3=1 -DKUI_SCI3_SLICE=1` |
| `cart-legacy-base`, `D-legacy-base` | `cart` or `D`, `resident-legacy.elf` | `sci3.c` | `-DKUI_SCI3=1` |

`std-new-base` does not link: its log ends on one undefined reference, `kui_sci_stream_token_budget`. That is
the one call the CD music New resident needs beyond SCI3 as it is.

| File | How | What it shows |
|---|---|---|
| `sizes-std.txt`, `sizes-cart-D.txt` | `scripts/measure.py sh-elf-nm LABEL=ELF…` on today's residents and the links above | New 15,868 → 14,220 with the sketch (free 0 → 1,632), 13,916 with the floor; Legacy 15,124 → 13,768 (free 1,344), 14,092 with SCI3's own slices |
| `room15/` | `scripts/room15.sh $WT $S $S/evidence/links/room15`: every reader's two residents relinked from its own build log, the sketch in New and plain `sci3.c` in Legacy. It reads both from `$S/src/` (`src/sci3-toy-sketch.c` here; `sci3.c` is `git show 814d9fb7:src/experimental/sci3/sci3.c`) | `sizes-15.txt`: the same figures in all 15 |
| `std-today/` | the standard reader's own call graphs and stack reports for its two residents today (`build/r-std/resident-sci.elf.ltrans0.ltrans.ci` and the Legacy one, from the build in `logs/std-build.log`) | the "today" side of the two counts below |
| `stack-std.txt` | in `$WT`, for each of `new-floor` and `new-toyslice` against `std-today/resident-sci…ci`, and `legacy-base` and `legacy-slice` against `std-today/resident-legacy…ci`: `python3 scripts/stack_gate_cdda.py $WT TODAY_CI links/std-NAME/reader.elf.ltrans0.ltrans.ci`. It runs the repository's own walk (`tools/check_retail_stack.py`) | New 212 → 196, Legacy 252 → 212, and the deepest paths |
| `lent-std.txt` | in `$WT`: `SKETCH_SOURCE=sci3-toy-sketch.c python3 scripts/lent_depth_named.py LABEL std-today/resident-sci…ci links/std-new-toyslice/…ci kui_sci_sd_acquire kui_sci_sd_release select_card transfer loan_ticks`, then the same without `SKETCH_SOURCE` for `resident-legacy` against `links/std-legacy-base` | the deepest lent function 24 → 32 bytes |
| `resume-cost.txt`, `resume-cost/` | `scripts/resume_cost.py dryrun/std-make-n.txt build/r-std/resident/src/loader/sci_stream.o pp/cdda-new-sci_stream.i links/resume-cost`: the New engine's preprocessed text compiled as it is and with the resume's four tests made false (`resume-on.i`, `resume-off.i`) | 4,238 against 3,474 bytes of object: 764 |
| `same-object.txt`, `same-object-diff.txt`, `same-object/` | `scripts/same_object.py` with the stand-alone New, CD music New and CD music Legacy compile commands, on `sci3.c` at `2b6b9115` (the console-run stage 1 reader's source, `git show 2b6b9115:src/experimental/sci3/sci3.c`) and at `814d9fb7` | identical code, data and relocations in all three |
| `sci3-toy-sketch.diff` | `diff -u` of `sci3.c` and the sketch | what the sketch changes |

### `gates/`: the recipe's symbol tools on the sketch links (spec 4.6)

`tools/vmu_maple_observe_symbols.py`, `tools/game_stack_symbols.py` and `tools/hook_putback_symbols.py`
(with each reader's own Legacy resident) on the `std`, `cart` and `D` sketch links. `symbol-tools.log`: exit 0
in all nine runs. `symbol-headers-std.diff`: the standard reader's three headers against today's: addresses
only.

### `scripts/`

| Script | Use |
|---|---|
| `overlay.sh` | the scratch tree |
| `build15.sh` | the 15 rebuilds |
| `room.py`, `measure.py` | room in a linked program |
| `pp.py` | a program's compile command with `-E` |
| `make_toy_sketch.py` | the sketch and the floor |
| `stack_gate_cdda.py` | the stack walk, with the CD music New resident's failure handler counted as a jump out |
| `lent_depth_named.py` | the depth of the lent functions |
| `resume_cost.py` | the resume's cost in today's engine |
| `same_object.py` | object identity across revisions |
| `room15.sh` | the 15 relinks |
| `recipe_check.sh`, `token_diff.py` | the dry runs of the test recipe |
| `from-sci3-spec/` | the SCI3 spec's own tools, unchanged from `814d9fb7:docs/evidence/sci3-spec/` |

## Independent read

`independent-read/` holds the independent read of the spec (22 December 2026): `independent-read.md`, its scripts and outputs, with their own `SHA256SUMS`. Verdict: ready after amendments M1 to M7. The spec was amended the same day.

## Limits

- The sketch is not the option's code. The option's own size is bounded by the spec's stop rule 3 (5.6).
- No gate of the recipe beyond the three symbol tools ran on an SCI3 link: no package, no VGA check.
- The adapters (Toy Commander, MDK2) were not built.
- No host model was run. No console was used.

## Checksums

`SHA256SUMS` covers every other file in this folder (`sha256sum -c SHA256SUMS` from this folder).
