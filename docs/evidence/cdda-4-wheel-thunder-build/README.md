<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: 4 Wheel Thunder (Europe and US), the build (host only)

For [section 5 of the study](../../cdda-4-wheel-thunder-study.md), option A. Nothing here ran on a console. The
programs are private: read in place, with no program bytes, listings or disc data here.

- **K-UI commits:** `3ebf5c31` the short start; `15f16eb0` two start-up rows; `b26e5931` layout rule D16, number 12.
  Built on `6adfec95`.
- **Switches, on by default:** `KUI_NATIVE_SHORT_START` (set for `games_retail.o`) and `GUI_POOL_BUFFERS` in
  `Makefile.dc`.
- **Reader:** none built. Both discs use the everyday reader, build `1897440c59f4`, payload CRC-32 `A06FCA2A`.
- **K-UI:** none built. One K-UI is to come from the merge of this and other fixes.

## Checks

| Check (section 5) | Result file | Answer |
|---|---|---|
| 1, readers | - | Not run here: it belongs to the merged tree. No reader recipe sets a switch. The reader-inputs hash moves (`Makefile.dc`, `vmu_native_heap.c`, `vmu_native_layout.c`, `.h`) |
| 1, objects | `objects.txt` | With both switches out, the five K-UI objects are the bytes of the tree before the round |
| 2, the two programs | `real-programs.txt` | The study's answers, but for the rule's number (12, where the trial used 10). Records `89db0b04...` (Europe) and `ad2bbbce...` (US). Ready, then ready again with 0 proofs. The 15 programs beside the new rows answer as before in every field |
| 2, the rule bit | `rule-gate.txt` | Rule D16 finds the two calls, cells and buffers only with the bit of D1 and D2. Not with one changed bit in the program, and not on the whole file |
| 3, 426 programs | - | Not run here: it belongs to the merged tree |
| 4, short start in the launcher | `host-tests.txt` | Standing tests, on FAT32 and exFAT, with the packaged everyday reader |
| 5, the rows' own tests | `host-tests.txt` | `tests/run_native_exit_rules.sh` has a new state, `pool`. 54 changes to the start-up form and 42 to the rule, each alone, refuse |
| 6, launcher path | `host-tests.txt` | 156 cases with the packaged reader, and every target of `make test-shared-game-launch`: pass |

Not run: `stage_distribution.py --verify-gui`, `check_gui_lines.py` and the comparison of `boot.kui` with
`runtime.kui`. They need a built K-UI.

## Run it again

```
git worktree add BEFORE 6adfec95          # with its toolchain, .deps
B2_CORPUS=<start-up bundle> bash docs/evidence/cdda-4-wheel-thunder-build/checks.sh BEFORE WORK
make test-games-native-cdda-route CDDA_READER_MODULE=docs/evidence/cdda-run-fix/retail-native-cdda-1897440c59f4.kui
make test-shared-game-launch
make test-native-exit-rules
```

`checks.sh` takes about five minutes. `WORK` lies outside the repository and needs about 75 MB. `off_objects.sh` and
`rule_gate.c` are its last two steps. `SHA256SUMS` covers every other file in this folder.

## Differences from the page

- The rule's number is 12. The page left it open.
- The start-up form has one more check than the page's trial: the inner load must read the slot itself, not only a word
  with the same value.
- `GUI_POOL_BUFFERS=1` is refused when `GUI_ENTRY_ROOT` is not 1, because the rule sits in that part of the source.
- The records commit (the reader-inputs hash) is not here. It is made once, on the merged tree.

## Limits

- The start-up model runs the games' own code in an emulator, without a drive. The reader's live check ran compiled for
  the PC on that memory. The linked reader did not run.
- In the launcher tests the short discs are authored ones, with rows of their own. The two real rows are checked by
  their table test and by the programs' sizes and hashes in the check above.
- Not established: anything on a console. The study lists what a run has to show.
