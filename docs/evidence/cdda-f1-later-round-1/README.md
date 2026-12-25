<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1 later kinds round 1, the zero tail with the top stack (the build)

The build checks of
[cdda-f1-later-round-1-spec.md](../../cdda-f1-later-round-1-spec.md),
14 December 2026 (CST). Delivery record:
[cdda-f1-later-round-1-delivery.md](../../cdda-f1-later-round-1-delivery.md).
Step 0 (F-1's review on the model's memory):
[../cdda-f1-later-round-1-step0/](../cdda-f1-later-round-1-step0/README.md).
Nothing here was run on a console.

No game bytes are kept here. The owner's programs were read in place
(the 20 November bundle, `B2_CORPUS`). The outputs hold ids, results,
record digests, log lines and module hashes only. Scratch paths in the
logs read `<scratch>`.

## The commits

| Commit | What | Kind |
|---|---|---|
| `7c70ba7b` | the reader's side (spec 3.3, 3.6, 3.7): the zero-tail check, the stage's selection and replay over the prefix, the top window with the game's reserve, bit 26, the recipe flag `TOY_ZERO_TAIL`; with host tests | source |
| `1465c372` | K-UI's side (3.4, 3.5): the four reviewed rows, the family-5 row, the extent function, the cut to the prefix for a reader with bit 26, the new log line, not stored; `KUI_NATIVE_ZERO_TAIL_ALLOWED` on `games_retail.o` only; with host tests | source |
| `44a50bad` | the reader-inputs record (`config/distribution.json`) | record |
| `005d600b` | `kui_vmu_native_program_zero_tail()` moved, unchanged, above `arena_tail()` in `src/core/vmu_native_program.c`, so the witness's program-extent pin reads as at the base. No behaviour change | source (move) |
| `e3690f64` | the reader-inputs record after the move | record |

Commits 1 and 2 are the round's one behaviour change and act only
together. Commit 4 was added with the coordinator's approval after the
first pass stopped at check 8 (the program-extent pin had moved, because
commit 1 put the new function inside the pin's span). The reader takes
its label from its last source commit, so the delivered reader is
`005d600b1889`, built at `e3690f64`.

## Modules

- **K-UI** `e3690f642191`: 3,896,756 bytes, SHA-256
  `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf`,
  payload 3,896,692 bytes, CRC32 `01F791B1`. docs/gui-lines.md's recipe
  in a clean worktree at `e3690f64` (`gui.sh`).
  `kui-runtime-e3690f642191.kui` and `kui-boot-e3690f642191.kui` here,
  identical.
- **The CD music reader** `005d600b1889`: 369,500 bytes, SHA-256
  `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8`,
  payload 369,436 bytes, CRC32 `C5D54454`; word `0xFC0003FF` (bit 26
  beside the accepted `0xF80003FF`), lease 0x47000. `build.sh new`: pd
  1.07 round 3's recipe with `TOY_ZERO_TAIL=1`, in a clean worktree at
  `e3690f64`. `retail-native-cdda-005d600b1889.kui` here.
- The CART lease reader `be05b52800ec` (`7806f089…`) is retained on the
  card; rebuilt at `e3690f64` it equals its packaged bytes (check 5).

## Checks (spec section 5), all pass

| # | Kind | Result | Output |
|---|---|---|---|
| 0 | original-backed host model | **PASS** for all four; the stop rule did not fire | step 0's folder |
| 1 | linked | **PASS.** K-UI by gui-lines.md's recipe at `fb41effd` gives `c7da5740…2b792af717`; round 3's `build.sh new` at `fb41effd` gives `9aab6ad6…6b6115d1` (`36dda6dc085a`) | `outputs/check1-builds.txt` |
| 2 | linked (the deciding check) | **PASS** at each of the five commits. The reader by round 3's recipe without `TOY_ZERO_TAIL`, label `36dda6dc085a`, is byte-identical to `9aab6ad6…`. `vmu_native_program.c` and `vmu_native_heap.c`, preprocessed without the switch by the build's own compile lines (reader stage and native, K-UI), equal `fb41effd`'s, 5 of 5 | `check2.sh`; `outputs/check2-commit1.txt` … `check2-commit5.txt` |
| 3 | authored models; original-backed | **PASS.** `tests/run_native_exit_rules.sh` in all nine states, the new `zerotail` state included (exit 0), at commit 2 and at the head `e3690f64` (it also passed on commit 1's source). The program test with the switch: the authored image passes, each 3.3 condition broken alone refuses, and the four originals pass at their prefixes (69,729 checks). `tests/test_native_top_stack.py`: its cases and the listed mutations (exit 0). The stage case: 1399's record replays over the prefix with the switch (sp `8CFFFF8C` by the reserve), and is refused without it and with one tail byte changed | `outputs/check3-exit-rules.txt`, `outputs/check3-program-originals.txt`, `outputs/check3-top-stack.txt`, `outputs/check3-stage-case.txt`, `stage_case.sh` |
| 4 | original-backed, production code | **PASS.** The 426 with this study's `route426zt.sh` and `compare426.py`. This rebuild's base equals the spec's base rows (0 of 426 changed). Commit 1 with the new word `0xFC0003FF` and the base K-UI: 0 changed. The head with the new reader: exactly 1399, 1400, 1232 and 1233 go from UNSUPPORTED to READY with section 2's families and pools, `replayed_prefix` equal to the prefix, not stored, "reviewed zero tail; executable N of M bytes" first in each log (then "data-word proof"); READY 182 → 186; the records `f01b1d33…`, `c815e026…`, `77d6f4a2…`, `0d92cbb9…`, equal to the prototype's. With the accepted word, and with the withdraw value 0: 0 changed. The CART title route's production admission on `be05b52800ec`'s bytes: 140 cases | `outputs/check4-compare.txt`, `outputs/check4-route-*.jsonl`, `outputs/gui/route-packaged.log` |
| 5 | linked | **PASS.** Round 3's `check8.sh`, `fb41effd` → `e3690f64`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt equals `be05b52800ec`'s packaged bytes | `check5.sh`; `outputs/check5-readers.txt` |
| 6 | original-backed, linked source | **PASS.** The stage built from the new reader's sources with its switches: the four replay over their prefixes and pass the release head, the coherence check, the placement and the stack rule with the reserve (today's owner rule refuses them); over the 426's 186 records, 182 give the base stage's answers and the four differ, as the prototype's | `outputs/check6-stage-named.txt`, `outputs/check6-stage426.txt`, `outputs/check6-stage426.jsonl` |
| 7 | linked | **PASS.** `tools/check_native_test_vga.py` on the new reader: the handoff, the catalog and the packaged boot stage. `make test-game-vga`: 64 profiles | `outputs/check7-vga-module.txt`, `outputs/gui/game-vga.log` |
| 8 | linked | **PASS** as round 3's check 7 read them, at `fb41effd` and `e3690f64`: the Maple discovery, the program extent (`a8d5ac9b…`) and the stage's check hold; the layout step False as at the base. The relay pin: **False at the base (`2a224d12…`), still False (`49653014…`)**: spec 3.6 places the new selection inside its span by design; the pin and the test are not updated. The witness test fails at its old statement (line 200 at the base, 218 at the head: this round's two statements before it pass) | `outputs/check8-pins.txt`, `outputs/check8-witness.txt` |
| 9 | linked | **PASS.** Stage: `stage.bin` +916 bytes (end `8CED6388` → `8CED6728`), under 1 KiB. Worker: 0 (equal with its two build labels masked; 3,588 bytes free to its stack). Low hook `.text.vmu_observe_boot`: byte-identical (320 bytes). K-UI: `runtime.kui` +444 bytes, code +1,660 bytes; the first segment grew 0x540 into its gap, 3,104 bytes still free below `8C21E000`. Under the stop rule | `room.sh`; `outputs/check9-room.txt` |
| + | linked | `runtime_package verify` on the K-UI, the new reader and `be05b52800ec`; `--verify-gui` of the K-UI against the staged software (1,556 checks); the CD music route test with synthetic modules (142 cases); `check_gui_lines.py` PASS at `e3690f642191`; the reader-inputs record equals `--print-reader-inputs` | `outputs/gui/` |
| + | linked | The switches' reach in K-UI's compiles: `KUI_NATIVE_ZERO_TAIL=1` on three K-UI objects (`vmu_native_heap.c`, `vmu_native_program.c`, `games_retail.c`), `KUI_NATIVE_ZERO_TAIL_ALLOWED=1` on `games_retail.c` only; the new log line once in the K-UI image | `outputs/gui/switch-reach.log`, `outputs/gui/new-line.log` |

The package's extract-and-verify is `outputs/package-verify.txt`.

## The independent read

Not part of this build record: the coordinator runs it separately.

## Where the spec was read

- **The `whole` field** of a start-up row exists only under
  `KUI_NATIVE_ZERO_TAIL` (a `START_ROW_WHOLE` macro), so the switch-off
  preprocessed source equals the base (check 2). The extent function is
  a public loop over a static per-row helper,
  `start_row_extent(row, image, n, load)`.
- **The exit-rules runner's `zerotail` state** links `hash.c`,
  `vmu_native_program.c` and `data.c` (and, where `vmu_native_heap.c` is
  built, `exit.c`, `patch.c`) beside the heap code, since the extent
  function reads the SHA-256 and the zero-tail check.
- **The cache test's fixture** passes a real file through to the real
  extent function (it replaced it before, for every file), and the
  withdraw value starts from the command line's
  `-DKUI_NATIVE_ZERO_TAIL_ALLOWED`, so the test's withdraw-0 case and
  check 4 read the same code.
- **The witness's program-extent pin** covers `arena_tail()` to the end
  of the file; commit 1 had put the new check inside it. Commit 4 moves
  the function, unchanged, above `arena_tail()`; it uses only the
  file's top helpers.
- No departure in behaviour or scope.

## Known failures seen

- `tests/test_games_native_witness.py` at its old statement (line 200
  at the base; 218 at the head), as in earlier rounds.

## Not run here

Any console test; mutation testing beyond the named cases; the other
known base failures (`test_native_stage_discovery_scope.py`,
`toy-wire-linked-check`, `route-rebind`, `make test-toy-test-switches`)
were not re-run at each commit; `tests/test_native_top_stack.py --build`
(the linked form) was not run; the stage-end and route re-bind linked
tests at the new stage end `8CED6728` were not run (the spec's checks do
not name them). Repeat-launch time for the four unstored records is not
measured.

## Files

| File | What it does |
|---|---|
| `build.sh` | The reader: `new` (with `TOY_ZERO_TAIL=1`) or `off` (without, label `36dda6dc085a`) in a clean worktree |
| `check2.sh` | Check 2: the switch-off reader against `36dda6dc085a`'s bytes, and the two files preprocessed by the build's own compile lines against `fb41effd`'s |
| `stage_case.sh` | Check 3's stage case: a zero-tail record over the prefix with and without the switch, and with one tail byte changed |
| `check5.sh` | Check 5: round 3's `check8.sh` from `fb41effd` to a commit, and the CART lease reader rebuilt |
| `room.sh` | Check 9: stage, worker, low hook and K-UI against the base |
| `gui.sh` | The K-UI build and its linked checks in a clean worktree (round 3's, with this round's switch reach and log line) |
| `package.py`, `README.template.txt` | The manual-copy archive; `package-*` are its README, INVENTORY and SHA256SUMS |
