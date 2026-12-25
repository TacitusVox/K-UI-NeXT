<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music reader W for Marionette Handler (Japan) and Seventh Cross Evolution (US), the build (host only)

For [section 7 of the study](../../cdda-hidden-start-study.md). Nothing here ran on a console. The owner's programs are
private: read in place, with no program bytes, listings or disc data here.

- **Reader:** `retail-native-cdda-w-f82e93563063.kui`, on the card `KUI/apps/games/retail-native-cdda-w.kui`. 376,496
  bytes, payload 376,432, CRC-32 `9181B593`. SHA-256
  `4e539f954d0d4e158faacaa5d491411bfdc2dbfa2a2018ed2caf6ecb87ee659b`. Published word `FFA407FF`, the everyday reader's.
  Built by `build.sh w DIR`; the same bytes in two new folders, and once more after the K-UI commits.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Reader commits:** `b9617c16` Marionette Handler's restart row; `5f2abd5e` Seventh Cross Evolution's memory row;
  `f82e9356` the recipe, the reader's label.
- **K-UI commits:** `bdeb28fb` layout rule D17; `95683de1` layout rule D18; `b14069fa` the route.
- **Room:** 1,728 bytes free in the worker (the everyday reader has 1,856). The page expected about 1,750.
- **Reader inputs:** the hash in `config/distribution.json` is not updated here. That belongs to the merge.

| Check (study 7.6) | Result file | What ran | Answer |
|---|---|---|---|
| 2 | `room.txt` | `compare_builds.py`, W against the everyday recipe at W's label | The low parts and the helper are the same bytes. Of the entry's 8,192 bytes only two size fields differ. In the worker only `vmu_native_passive.o` (+92) and `native_passive_hooks.o` (+24) differ. Stage +1,088 bytes |
| 3 | `heap-tests.txt` | `heap_tests.sh` on W's own linked worker | Marionette Handler 5 of 5. Two-start (7), call (5) and start rows (4): all pass. Unreal Tournament (PAL): 10 of 10 |
| 4 | `memory-row.txt` | `tests/test_game_memory_fit.py`, `tests/test_stage_memory_fit.py` | The row applies to Seventh Cross Evolution and is refused elsewhere. The build holds 4 entries, 6 edits |
| 5 | `kui-host-tests.txt` | `tests/run_native_exit_rules.sh`, `tests/test_games_native_witness.py` | Each program is found by its own rule alone. A changed byte or size, or the switch at 0, refuses. Without the route: too old. Never stored |
| 6, four programs | `kui-host-tests.txt` | `tests/test_games_native_early_rows_route.py` with the packaged file | Records `09e40bd9bdfdb63a` and `1d99ab5846065f86`, as in the study. Marionette Handler 2 and Seventh Cross (Japan) answer the same with the route's flag and without it |
| 7 | `trial-route.jsonl` | `trial_routes.sh` with the packaged file | Both games take `f82e93563063`. A wrong or missing file is refused with its text and nothing is started |
| 8 | `vga.txt` | `make test-game-vga`, `tools/check_native_test_vga.py` | Pass |
| 8 | `stage-stack.txt` | `../cdda-cleopatra-build/stage_stack.py` against the everyday reader | The largest frame is the same, 2,468 bytes. Only the restart binding's frames changed |
| Other routes | `kui-host-tests.txt` | The pd 2.02 and B1 route tests, `make test-games-native-cdda-route` | Pass |

Also: the everyday reader, Yamazaki's, Cleopatra Fortune's and reader `g` were rebuilt after the reader commits and are
the same bytes; the everyday one again after the K-UI commits. The three K-UI objects that take `GUI_EARLY_ROWS`
compile for the console with 0 and 1, and 2 is refused.

To repeat: `B2_CORPUS` names the folder with `games/`. `run_native_exit_rules.sh` takes the two programs from
`KUI_MARIONETTE_STARTUP` and `KUI_SEVENTH_CROSS_STARTUP`. Each script's first lines have its usage. `SHA256SUMS` covers
every other file in this folder.

## Where the build differs from the page

- **The memory row's test line in `Makefile`** was not needed: `test-native-viva-stack` runs `--each`, which takes every
  option by itself.
- **`tests/test_native_heap_restart.py`** needs the US Unreal Tournament program for its second row. It is not at hand.
  `ut_pal.py` runs the same tests on the PAL program alone. The plain run skips 10 of 12.
- **`tests/test_native_heap_routine.py`** skips on this reader: Heisei's and Spec Ops' rows are not in it, as the page
  says.

## Limits

- **`tools/check_vmu_native_stage_stack.py`** refuses this reader with the same message as the everyday one. It proves
  nothing about either.
- **Check 7** uses authored programs of each row's size and CRC-32. The run that reaches staging replaces the row's two
  pins and the SDK's answer. The real programs' records are check 6's.
- **The restart tests** run the linked worker in a model, without interrupts, a drive or a graphics chip.

## Not checked here

Left to the merge: all accepted readers (check 1), the 24 Windows CE recipes, the other 422 programs of check 6,
`make test-shared-game-launch` as a whole, and check 9's K-UI build. The independent read has not been done. Nothing is
known from a console: the start, the replay after a screen change, the controller, the music.
