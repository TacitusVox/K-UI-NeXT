# Evidence: runs and the call rule for the CD music reader

22 December 2026 (CST). Evidence for [`docs/cdda-run-spec.md`](../../cdda-run-spec.md).

Everything here comes from scratch builds and links, the compiler's stack reports and three of the
repository's host scripts. **No reader was built for delivery, nothing ran on a console, and the sketch's
code was compiled and linked but never executed.** No file of the repository outside `docs/` is changed by
this evidence. No game executable, disc data or save is in this folder.

## The sketch (`sketch/`)

A size sketch of the design, to count bytes. Where it and the spec differ, the spec wins.

- `sketch-tracked.patch`: 197 added lines in seven tracked files, all behind `KUI_TOY_CDDA_RUN` (recipe
  switch `KUI_CDDA_RUN`, default 0). It applies cleanly on `a6b0bf8f`.
- `toy_cdda_run_aux.inc`: the helper's part (the receiver), to `src/loader/`.
- `toy_cdda_run.inc`: the worker's part (the rules), to `src/loader/`.

## The counts (`sizes/`)

Made on a clean copy of `a6b0bf8f` with only the sketch applied, pinned toolchain (`sh-elf` GCC 15.2.0).

| File | What |
|---|---|
| `hashes.txt` | Standard recipe: with the switch off the module is C1 byte for byte; with it on both low residents are C1's. All 15 recipes: both low residents identical with the switch off and on. |
| `sections.txt` | Sections and file sizes of the helper and the worker, switch off (`c-off`) and on (`c-run`). |
| `functions.txt` | Sizes of the new functions and of the two that grew. |
| `room15.txt` | The 15 recorded reader recipes on the SCI3 recipe, switch off and on: bytes free in the helper's front page, its main code, its data page and the worker, and the module's size. |
| `stack.txt` | The stack-bound sketch, the cached stack test and the page layout test on both builds; and the repository's own stack-bound test refusing the switch-on build, as section 11.5 of the spec expects. |
| `delivered-readers-rebuilt.txt` | With the sketch in the tree, the 15 delivered readers rebuilt by their own recipes (`docs/evidence/cdda-sci3-port/scripts/build15.sh`): all 15 equal `docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt`. |

`options.txt` in this folder: the options that did not fit, with the linker's lines.

## The scripts (`scripts/`)

Kept as they ran. Their paths are the study's scratch layout (`/home/user/...`): a toolchain under
`/home/user/K-UI-NeXT/.deps`, C1 reproduced under `/home/user/scratch/wt-c1`. Adjust them to repeat.

- `build.sh WT NAME [make variables]`: C1's recipe (`Makefile.vmu-native-toy-suite-sci3-test KUI_SCI3=1`,
  build number `0c3dccf39d6a`) into `build/NAME`. `KUI_CDDA_RUN=0` gives `c-off`, `KUI_CDDA_RUN=1` gives `c-run`.
- `build15run.sh WT 0|1 [names]`: the 15 recorded recipes on the SCI3 recipe, into `build/v0-*` or `build/v1-*`.
- `room15.py WT`: the table of `sizes/room15.txt` from those builds.
- `sections.py ELF...`: allocated sections of a linked program.
- `stack_bound_sketch.py BUILD --player WORKER_ELF WORKER_SU_DIR SYMBOL`: a sketch of the extension that
  `tests/test_toy_cdda_stack_bound.py` needs (spec, section 11.5). It is a count, not the test.

## To repeat

1. A clean checkout of `a6b0bf8f`; `git apply sketch/sketch-tracked.patch`; copy the two `.inc` files to
   `src/loader/`.
2. `scripts/build.sh WT c-off KUI_CDDA_RUN=0` and `scripts/build.sh WT c-run KUI_CDDA_RUN=1`; compare with C1
   (`37159ab1…` for the module, `dd82afc4…` for `resident-sci.bin`).
3. `scripts/build15run.sh WT 0`, `scripts/build15run.sh WT 1`, `scripts/room15.py WT`.
4. `scripts/stack_bound_sketch.py build/c-run --player build/c-run/native-worker.elf build/c-run/native _kui_toy_cdda_player_visit`.
5. `docs/evidence/cdda-sci3-port/scripts/build15.sh WT OUT` for the delivered readers.

## What this evidence does not show

- Any behaviour. The host tests of the spec's section 11 do not exist yet.
- Anything on a console. C1 itself has not run on one.
- `toy-wire-linked-check` and `test-toy-cdda-page-relocate` fail on C1's own recipe before any change, so
  they were not used.
