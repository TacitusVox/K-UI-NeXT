<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the CD music reader for the sound-memory games, the build (host only)

For [section 8 of the study](../../cdda-sound-memory-games-study.md). Hydro Thunder (Europe, US), Centipede and Roadsters
(Europe, US) read their sounds from the disc straight into sound memory. This reader changes each game's own read routine
to take one sector at a time. Nothing here ran on a console. The owner's programs are private: read in place, with no
program bytes, listings or disc data here.

- **Reader:** `retail-native-cdda-sm-1b8a1fb3dd39.kui`, on the card `KUI/apps/games/retail-native-cdda-sm.kui`.
  377,988 bytes, payload 377,924, CRC-32 `A3F7A91D`. SHA-256
  `74c449c0a39cd8618bfbe22c2dfea666efc09e2d5052b66b2801ec1d2ebfcd9a`. Built by `build.sh sm DIR`; the same bytes three
  times, in new folders.
- **Room:** worker 55,328 bytes (kit I 54,272), 1,024 left below its stack. Start-up part 369,732 bytes (+3,656), with
  1,079,192 left below its limit. Low part: its end and the 1,568 bytes below its stack are as in kit I. The auxiliary
  part keeps its size.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Reader commits:** `9b626b75` the rows (`TOY_SOUND_ROWS`); `73e66d65` a page where a game quits to the console's menu
  (`TOY_EXIT_PAGE`); `1b8a1fb3` the recipe, the reader's label. The own-size rule (the study's commit 1) was in the base.
- **K-UI commits:** `f069703f` Hydro Thunder (US); `44b5a066` the route of six pressings. Centipede moves from kit I's
  file to this one.

| Check (study 8.8) | Result file | What ran | Answer |
|---|---|---|---|
| 1 | `rows.txt` | `../cdda-sound-memory-games-study/read_rows.py`, also `--rows` | The study's rows and digests again; the 166 rows in the source are the ones it writes |
| 2 | `read-test.txt`, `apply-test.txt`, `hydro-us-replay.txt` | the study's `read_test.py`; `apply_test.py`, `replay.py` here | Pass. The answers of the first two are the study's. K-UI makes a record for Hydro Thunder (US) and the start-up part accepts it without the new switch |
| 3 | `tables.txt`, `exit-rules-hydro.txt` | `tests/test_game_memory_fit.py --sound-rows` with the owner's files, `tests/test_memory_fit_own_size.py`, the new state `hydro` of `tests/run_native_exit_rules.sh` | Pass |
| 4 | `packed-reader.txt` | `exit_page.py`, `linked_rows.py`, `page_offsets.py` of the study, `tests/test_stage_memory_fit.py`, `tests/test_stage_tv60.py`, on the built reader | "The wanted program" six times; the page has the game's own registers and caller; 33 offsets, 0 wrong |
| 5 | `accepted-readers.txt`, `room.txt` | kit I, kit J and the everyday reader by their recipes; `../cdda-cleopatra-build/stage_stack.py` | The three readers keep their bytes. The worker is not above 56,032 |
| 7, only this round's discs | `launch-check.txt` | `launch_check.sh`, before and after | The five are READY on this file, with the study's records, also from the stored record. On the everyday reader only Hydro Thunder (US) moves, from refused to READY |
| 7, refusals | `trial-route.jsonl` | `trial_routes.py` with the packaged files | The six pressings take `1b8a1fb3dd39`, Disney's two still kit I's file. A wrong or missing file is refused with its text and nothing is started |
| 8 | `vga.txt`, `kui-host-tests.txt`, `tables.txt` | `make test-game-vga`, `tools/check_native_test_vga.py`, `make test-shared-game-launch`, the witness and route tests | Pass |

Result files are in `results/`. `SHA256SUMS` covers every other file in this folder.

**To repeat checks 2 and 7:** `make -n -B -f Makefile.dc BUILD_ID=0` in each tree gives K-UI's make log.
`trial_routes.py` wants that log with `KUI_SMASH_LAUNCH_TIMING=1`, and a scratch tree with
`../cdda-run-readers/scripts/trial-override.patch`.

## What the study did not say

- **The study's `apply_test.py` and `replay.py`** put the change into a copy of the tree first, so on this tree they stop.
  The two scripts here use the tree's own source and are otherwise the same.
- **A new state in `tests/run_native_exit_rules.sh`:** `hydro`, the state of Cleopatra Fortune's round with
  `KUI_NATIVE_HYDRO_US`. The start-up row's test needs the switch, or it never sees the row.
- **A new test,** `tests/test_games_native_sm_route.py`: the six pressings in K-UI's table are those of the reader's rows.

## Limits

- **Check 1 and 3:** the later US pressing of Hydro Thunder (V1.020) is not among the owner's files here. Its row was
  tested with the European program, which the study says it shares, and a stand-in for its disc header.
- **Check 4:** `tests/test_stage_hook_putback.py` stops on this build with "FPU instruction in _kui_retail_bootstrap_enter".
  It stops the same way on kit I's accepted build, so it says nothing about this change.
- **Check 5:** `tools/check_vmu_native_stage_stack.py` refuses kit I and this reader with the same message, so it proves
  nothing about either.
- **Check 7, refusals:** the programs are authored ones of each row's size and CRC-32. The run that reaches staging
  replaces the row's two pins and the SDK's answer.
- **`GUI_HYDRO_US`,** like `GUI_AIRFORCE`, has no stamp file: changing it in a used build folder does not rebuild the two
  objects.

## Not done here, left to the merged tree

- Check 6: the reader-inputs pin in `config/distribution.json`, the rebuild of the other accepted readers, and the 24
  Windows CE recipes.
- Check 7 over all 426 programs: `routes_all.sh` here is Cleopatra Fortune's with this file added.
- Check 9 and the K-UI build, with `stage_distribution.py --verify-gui`. The independent read.

## Not established

Anything on a console: whether the games get past the place where they stopped, their sounds and music, the page when a
game quits to the console's menu, and why Roadsters restarted the console. The study's section 8.10 has the run.
